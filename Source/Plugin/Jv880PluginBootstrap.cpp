#include "Jv880PluginAdapter.h"

#if defined(ABDRJV880_HAS_WORKSPACE_SEEDER)
#include "PluginWrapper/BanksWorkspaceSeeder.h"
#endif

#include <cstdlib>
#include <filesystem>
#include <vector>

namespace abd::jv880::plugin
{

bool Abdrjv880PluginEngine::mountBankFromFile(const std::string& filePath)
{
    if (filePath.empty() || !std::filesystem::exists(filePath)) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromFilePath(filePath, "roland_jv880")) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    wavePool_.clear();
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store(loaded, std::memory_order_relaxed);
    return true;
}

bool Abdrjv880PluginEngine::mountBankFromMemory(const void* data, std::size_t sizeBytes)
{
    if (!data || sizeBytes < 22u) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromMemory(data, sizeBytes, "roland_jv880")) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    wavePool_.clear();
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store(loaded, std::memory_order_relaxed);
    return true;
}

bool Abdrjv880PluginEngine::bootstrapWorkspaceAndMountBank()
{
#if defined(ABDRJV880_HAS_WORKSPACE_SEEDER)
    std::vector<abd::plugin::FactoryBankSeed> seeds;
    abd::plugin::FactoryBankSeed romSeed;
    romSeed.filename = "Roland_JV880.abdbank";
    seeds.push_back(std::move(romSeed));
    const auto boot = abd::plugin::ensureModelWorkspace("ABDRJV880", seeds);
    if (boot.configured)
    {
        const auto p = abd::plugin::findFactoryBankInWorkspace("ABDRJV880", "Roland_JV880.abdbank");
        if (!p.empty() && mountBankFromFile(p.string())) return true;
    }
#endif
    if (const char* envPath = std::getenv("ABDRJV880_BANK_PATH"))
        if (*envPath && std::filesystem::exists(envPath) && mountBankFromFile(envPath)) return true;
    static constexpr const char* kFallbacks[] = {
        "FactoryBanks/ABDRJV880/Roland_JV880.abdbank",
        "Roland_JV880.abdbank",
        "../Roland_JV880.abdbank",
    };
    for (const char* p : kFallbacks)
        if (std::filesystem::exists(p) && mountBankFromFile(p)) return true;
    return false;
}

} // namespace abd::jv880::plugin
