#include "Plugin/Jv880PluginAdapter.h"
#include "Testing/RtAllocationGuard.h"

ABD_INSTALL_GLOBAL_RT_NEW_HOOKS()

#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <thread>

namespace
{
int gPassed = 0;
int gFailed = 0;
void check(bool cond, const char* msg)
{
    if (cond) { ++gPassed; std::printf("  [PASS] %s\n", msg); }
    else { ++gFailed; std::printf("  [FAIL] %s\n", msg); }
}
} // namespace

int main()
{
    std::printf("=== ABDRJV880 Audio Thread Safety & Lock-Free Hammer Tests ===\n");
    auto engineBase = abd::plugin::createPluginEngine();
    auto* adapter = dynamic_cast<abd::jv880::plugin::Abdrjv880PluginEngine*>(engineBase.get());
    check(adapter != nullptr, "createPluginEngine returns Abdrjv880PluginEngine");
    if (!adapter) return 1;

    adapter->prepare(48000.0, 128);
    std::array<float, 128> outL {}, outR {};

    {
        abd::testing::RtAllocationGuard guard;
        adapter->noteOn(60, 0.9f);
        adapter->setSustainPedal(true);
        const std::array<std::uint8_t, 3> cc {{ 0xB0u, 74u, 96u }};
        adapter->handleRawMidi(cc.data(), cc.size());
        (void)adapter->renderBlock(outL.data(), outR.data(), 128);
        adapter->setSustainPedal(false);
        adapter->noteOff(60);
        adapter->allNotesOff();
        check(guard.isZeroAlloc(), "0 heap allocations on RT note/MIDI/renderBlock path");
    }

    std::atomic<bool> stop { false };
    std::atomic<int> nonFinite { 0 };
    std::atomic<int> audioBlocks { 0 };
    std::thread controlHammer([&]() {
        for (int i = 0; i < 200; ++i)
        {
            (void)adapter->setParamByKey("p1.cutoffHz", 400.0f + static_cast<float>(i * 25));
            (void)adapter->setParamByKey("reverb.mix", (i % 10) * 0.08f);
            if ((i % 25) == 0) (void)adapter->loadFactoryPreset(i % 4);
            if ((i % 40) == 0)
            {
                const auto s = adapter->serializeStateJson();
                (void)adapter->deserializeStateJson(s);
            }
            (void)adapter->getTelemetryJson();
        }
        stop.store(true, std::memory_order_release);
    });

    while (!stop.load(std::memory_order_acquire))
    {
        adapter->noteOn(60, 0.8f);
        (void)adapter->renderBlock(outL.data(), outR.data(), 128);
        for (int i = 0; i < 128; ++i)
        {
            if (!std::isfinite(outL[i]) || !std::isfinite(outR[i])) nonFinite.fetch_add(1, std::memory_order_relaxed);
        }
        audioBlocks.fetch_add(1, std::memory_order_relaxed);
    }
    controlHammer.join();

    check(audioBlocks.load() > 0, "Audio thread rendered blocks continuously without deadlock");
    check(nonFinite.load() == 0, "0 NaN/Inf samples under concurrent control hammer");

    std::printf("Passed: %d, Failed: %d\n", gPassed, gFailed);
    return (gFailed == 0) ? 0 : 1;
}
