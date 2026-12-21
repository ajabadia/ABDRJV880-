#include "Jv880PluginAdapter.h"

#if defined(ABDRJV880_HAS_WORKSPACE_SEEDER)
#include "PluginWrapper/BanksWorkspaceSeeder.h"
#endif

#include <cstdlib>
#include <filesystem>
#include <vector>

namespace abd::jv880::plugin
{

bool Abdrjv880PluginEngine::mountBankFromFile(const std::string& filePath, const std::string& bankId, bool append)
{
    if (filePath.empty() || !std::filesystem::exists(filePath)) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromFilePath(filePath, bankId)) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    if (!append)
    {
        wavePool_.clear();
        mountedWaveCount_.store(0u, std::memory_order_relaxed);
    }
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    if (!append) bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store((append ? mountedWaveCount_.load(std::memory_order_relaxed) : 0u) + loaded, std::memory_order_relaxed);
    return true;
}

bool Abdrjv880PluginEngine::mountBankFromMemory(const void* data, std::size_t sizeBytes, const std::string& bankId, bool append)
{
    if (!data || sizeBytes < 22u) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromMemory(data, sizeBytes, bankId)) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    if (!append)
    {
        wavePool_.clear();
        mountedWaveCount_.store(0u, std::memory_order_relaxed);
    }
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    if (!append) bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store((append ? mountedWaveCount_.load(std::memory_order_relaxed) : 0u) + loaded, std::memory_order_relaxed);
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
        if (!p.empty() && mountBankFromFile(p.string(), "roland_jv880", false))
        {
            std::error_code ec;
            for (const auto& entry : std::filesystem::directory_iterator(p.parent_path(), ec))
            {
                if (!entry.is_regular_file()) continue;
                const auto fname = entry.path().filename().string();
                if (entry.path().extension() == ".abdbank" && fname != "Roland_JV880.abdbank")
                    (void)mountBankFromFile(entry.path().string(), "", true);
            }
            return true;
        }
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
