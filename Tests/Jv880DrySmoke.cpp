#include "Plugin/Jv880PluginAdapter.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

int main()
{
    int passed = 0, failed = 0;
    auto check = [&](bool cond, const char* msg) {
        if (cond) { ++passed; std::printf("[PASS] %s\n", msg); }
        else      { ++failed; std::printf("[FAIL] %s\n", msg); }
    };

    abd::jv880::plugin::Abdrjv880PluginEngine plugin;
    check(std::string(plugin.getEngineTypeId()) == "jv880_synth", "typeId == jv880_synth");
    check(std::string(plugin.getEngineDisplayName()) == "ABDRJV880", "displayName == ABDRJV880");
    check(plugin.getParamCount() == 25u, "paramCount == 25");
    check(plugin.getFactoryPresetCount() == 64, "factoryPresetCount == 64");
    check(std::string(plugin.getFactoryPresetName(0)) == "A.Piano 1", "preset 0 == A.Piano 1");

    plugin.prepare(48000.0, 256);
    const std::string bankPath = ABDRJV880_TEST_BANK_PATH;
    check(std::filesystem::exists(bankPath), "Roland_JV880.abdbank exists");
    check(plugin.mountBankFromFile(bankPath) && plugin.isBankMounted(), "Mounts Roland_JV880.abdbank");
    check(plugin.mountedWaveCount() >= 100u, "Mounted >= 100 JV-880 PCM waves");
    std::printf("[INFO] Mounted wave count: %zu\n", plugin.mountedWaveCount());

    std::vector<float> bufL(256, 0.0f), bufR(256, 0.0f);
    for (int idx : { 0, 8, 24, 40, 56 })
    {
        plugin.allNotesOff(); plugin.reset();
        const bool ok = plugin.loadFactoryPreset(idx);
        plugin.noteOn(60, 0.9f);
        float maxPk = 0.0f; bool allFinite = true;
        for (int b = 0; b < 12; ++b)
        {
            plugin.renderBlock(bufL.data(), bufR.data(), 256);
            for (int i = 0; i < 256; ++i)
            {
                if (!std::isfinite(bufL[i]) || !std::isfinite(bufR[i])) allFinite = false;
                maxPk = std::max(maxPk, std::max(std::abs(bufL[i]), std::abs(bufR[i])));
            }
        }
        char label[128];
        std::snprintf(label, sizeof(label), "Preset #%d (%s) renders finite non-silent stereo audio", idx, plugin.getFactoryPresetName(idx));
        check(ok && allFinite && maxPk > 1e-4f, label);
    }

    const std::string st = plugin.serializeStateJson();
    check(!st.empty() && plugin.deserializeStateJson(st), "State JSON round-trip succeeds");

    float cutoff = 0.0f, reverbMix = 0.0f;
    check(plugin.setParamByKey("p1.cutoffHz", 2400.0f) && plugin.getParamByKey("p1.cutoffHz", cutoff) && std::abs(cutoff - 2400.0f) < 0.5f,
          "setParamByKey/getParamByKey round-trip");
    check(plugin.setParamByKey("reverb.mix", 0.64f) && plugin.getParamByKey("reverb.mix", reverbMix) && std::abs(reverbMix - 0.64f) < 0.01f,
          "setParamByKey/getParamByKey reverb.mix round-trip");

    // Canonical *Json RPC contract
    {
        const std::string presets = plugin.handleCustomBridgeCall("getFactoryPresets", "");
        check(presets.find("\"presets\":[{\"index\":0,") != std::string::npos
              && presets.find("\"name\":\"A.Piano 1\"") != std::string::npos, "RPC getFactoryPresets returns canonical preset list");
        const std::string bank = plugin.handleCustomBridgeCall("getBankStatus", "");
        const std::string tel = plugin.handleCustomBridgeCall("getTelemetryJson", "");
        const std::string rpcState = plugin.handleCustomBridgeCall("getStateJson", "");
        const std::string rpcSetState = plugin.handleCustomBridgeCall("setStateJson", R"({"stateJson":"{\"reverb.mix\":0.42}"})");
        float rpcMix = 0.0f;
        check(rpcSetState == "{\"ok\":true}" && plugin.getParamByKey("reverb.mix", rpcMix)
              && std::abs(rpcMix - 0.42f) < 0.01f, "RPC setStateJson applies state JSON");
        const std::string rpcGetParam = plugin.handleCustomBridgeCall("getParamByKey", R"({"key":"reverb.mix"})");
        check(rpcGetParam.find("\"ok\":true") != std::string::npos && rpcGetParam.find("\"value\":0.42") != std::string::npos,
              "RPC getParamByKey returns reverb.mix 0.42");
        const std::string unk = plugin.handleCustomBridgeCall("noSuchMethod", "");
        check(bank.find("\"presetCount\":64") != std::string::npos, "RPC getBankStatus reports presetCount 64");
        check(tel.find("\"peakL\":") != std::string::npos && tel.find("\"peakR\":") != std::string::npos,
              "RPC getTelemetryJson returns peak telemetry");
        check(rpcState.find("\"formatId\":\"abd_structured_rompler_state\"") != std::string::npos && rpcState.find("\"engineTypeId\":\"jv880_synth\"") != std::string::npos, "RPC getStateJson returns canonical state");
        check(unk == "{\"ok\":false,\"error\":\"unknown_method\"}", "RPC unknown method returns canonical error");
    }

    std::printf("ABDRJV880_DrySmoke: %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
