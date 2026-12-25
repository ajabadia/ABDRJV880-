#include "Jv880PluginAdapter.h"

#include <array>
#include <filesystem>
#include <memory>

namespace abd::jv880::plugin
{

bool Abdrjv880PluginEngine::commitLoadedWavePool(abd::rompler::RomplerBankIndex&& nextIdx, bool append)
{
    auto nextPool = std::make_unique<abd::rompler::RomplerWavePool>();
    const std::size_t loaded = nextIdx.preloadAllWaves(*nextPool);
    if (loaded == 0u) return false;

    std::lock_guard<std::mutex> lk(controlMutex_);
    if (!append) bankIndex_ = std::move(nextIdx);
    const std::size_t total = (append ? mountedWaveCount_.load(std::memory_order_relaxed) : 0u) + loaded;
    mountedWaveCount_.store(total, std::memory_order_relaxed);
    bankMounted_.store(true, std::memory_order_relaxed);
    controlEngine_.attachWavePool(nextPool.get());
    bankSlot_.publishFromControl(std::move(nextPool), total);
    return true;
}

bool Abdrjv880PluginEngine::mountBankFromFile(const std::string& filePath, const std::string& bankId, bool append)
{
    if (filePath.empty() || !std::filesystem::exists(filePath)) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromFilePath(filePath, bankId)) return false;
    return commitLoadedWavePool(std::move(nextIdx), append);
}

bool Abdrjv880PluginEngine::mountBankFromMemory(const void* data, std::size_t sizeBytes, const std::string& bankId, bool append)
{
    if (!data || sizeBytes < 22u) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromMemory(data, sizeBytes, bankId)) return false;
    return commitLoadedWavePool(std::move(nextIdx), append);
}

bool Abdrjv880PluginEngine::bootstrapWorkspaceAndMountBank()
{
    static constexpr std::array<const char*, 3> kFallbacks = {
        "FactoryBanks/ABDRJV880/Roland_JV880.abdbank",
        "Roland_JV880.abdbank",
        "../Roland_JV880.abdbank",
    };
    return abd::plugin::bootstrapSynthWorkspaceBank(
        "ABDRJV880", "Roland_JV880.abdbank", "roland_jv880", "ABDRJV880_BANK_PATH", kFallbacks,
        [this](const std::string& p, const std::string& id, bool append) { return mountBankFromFile(p, id, append); });
}

} // namespace abd::jv880::plugin
