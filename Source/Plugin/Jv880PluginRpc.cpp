#include "Jv880PluginAdapter.h"

#include <cstdlib>
#include <locale>
#include <sstream>

namespace abd::jv880::plugin
{

namespace
{
int parsePresetIndexArg(std::string_view argsJson) noexcept
{
    const auto pos = argsJson.find("index");
    if (pos != std::string_view::npos)
    {
        const auto colon = argsJson.find(':', pos);
        if (colon != std::string_view::npos)
            return std::atoi(std::string(argsJson.substr(colon + 1)).c_str());
    }
    return std::atoi(std::string(argsJson).c_str());
}
} // namespace

std::string Abdrjv880PluginEngine::getTelemetryJson() const
{
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << "{\"peakL\":" << peakL_.load(std::memory_order_relaxed)
       << ",\"peakR\":" << peakR_.load(std::memory_order_relaxed)
       << ",\"bankMounted\":" << (isBankMounted() ? "true" : "false")
       << ",\"waveCount\":" << mountedWaveCount() << "}";
    return os.str();
}

std::string Abdrjv880PluginEngine::handleCustomBridgeCall(std::string_view method, std::string_view argsJson)
{
    if (method == "getState") return serializeStateJson();
    if (method == "getTelemetry") return getTelemetryJson();
    if (method == "listFactoryPresets")
    {
        std::ostringstream os;
        os << "[";
        const int n = getFactoryPresetCount();
        for (int i = 0; i < n; ++i)
        {
            if (i > 0) os << ',';
            os << '"' << getFactoryPresetName(i) << '"';
        }
        os << "]";
        return os.str();
    }
    if (method == "loadFactoryPreset")
    {
        const int idx = parsePresetIndexArg(argsJson);
        return loadFactoryPreset(idx) ? "{\"ok\":true}" : "{\"ok\":false}";
    }
    if (method == "mountBankFromFile")
        return mountBankFromFile(std::string(argsJson)) ? "{\"ok\":true}" : "{\"ok\":false}";
    if (method == "bootstrapWorkspace")
        return bootstrapWorkspaceAndMountBank() ? "{\"ok\":true}" : "{\"ok\":false}";
    if (method == "setEngineStateJson")
        return deserializeStateJson(argsJson) ? "{\"ok\":true}" : "{\"ok\":false}";
    if (method == "setPresetName")
        return "{\"ok\":true}";
    if (method == "ensureWaveBankLoaded")
        return isBankMounted() ? "{\"ok\":true}" : (bootstrapWorkspaceAndMountBank() ? "{\"ok\":true}" : "{\"ok\":false}");
    if (method == "auditionNote")
    {
        const int n = parsePresetIndexArg(argsJson);
        noteOn(n > 0 ? n : 60, 0.85f, 0.0f);
        return "{\"ok\":true}";
    }
    if (method == "allNotesOff") { allNotesOff(); return "{\"ok\":true}"; }
    return "{\"ok\":false}";
}

} // namespace abd::jv880::plugin
