#pragma once

#include "DiagnosticProbe/DiagnosticSignalProbe.h"
#include "DspCore/Dac32kStage.h"
#include "DspEffects/DspRolandJvChorus.h"
#include "DspEffects/DspRolandJvReverb.h"
#include "PluginWrapper/AudioPatchMailbox.h"
#include "PluginWrapper/IPluginEngine.h"
#include "PluginWrapper/PluginEngineBase.h"
#include "PluginWrapper/SpscQueue.h"
#include "PluginWrapper/StandaloneSynthCommands.h"
#include "PluginWrapper/StandaloneSynthTelemetry.h"
#include "../Generated/ParameterRegistry.gen.h"
#include "SynthEngines/StructuredRompler/RomplerBankIndex.h"
#include "SynthEngines/StructuredRompler/RomplerVoicePool.h"
#include "SynthEngines/StructuredRompler/RomplerWavePool.h"
#include "SynthEngines/StructuredRompler/StructuredRomplerEngine.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

namespace abd::jv880::plugin
{

struct Jv880PatchSnapshot
{
    abd::rompler::RomplerPatch patch {};
    std::array<float, 9> fx { 1.0f, 0.0f, 0.35f, 0.40f, 0.28f, 1.0f, 4.0f, 0.30f, 1.0f };
    int presetIndex { 0 };
    std::array<char, 64> presetName {};
};

class Abdrjv880PluginEngine final : public abd::plugin::PluginEngineBase
{
public:
    static constexpr std::size_t kParamCount = ABDRJV880::Registry::kParameterCount;

    Abdrjv880PluginEngine();
    ~Abdrjv880PluginEngine() override = default;

    void prepare(double sampleRate, int maxBlockSize) noexcept override;
    void reset() noexcept override;

    [[nodiscard]] const char* getEngineTypeId() const noexcept override { return "jv880_synth"; }
    [[nodiscard]] const char* getEngineDisplayName() const noexcept override { return "ABDRJV880"; }
    [[nodiscard]] bool supportsDrumMode() const noexcept override { return false; }
    [[nodiscard]] abd::engines::EngineDescriptor getDescriptor() const noexcept override
    { return { "jv880_synth", "ABDRJV880 (Roland JV-880 / SR-JV80)", false, true, 16 }; }

    [[nodiscard]] int getFactoryPresetCount() const noexcept override { return controlEngine_.getFactoryPresetCount(); }
    [[nodiscard]] const char* getFactoryPresetName(int i) const noexcept override { return controlEngine_.getFactoryPresetName(i); }
    [[nodiscard]] int getFactoryPresetCategory(int i) const noexcept override { return controlEngine_.getFactoryPresetCategory(i); }
    [[nodiscard]] bool isFactoryPresetDrumMode(int i) const noexcept override { return controlEngine_.isFactoryPresetDrumMode(i); }
    [[nodiscard]] bool isActiveStateDrumMode() const noexcept override { return false; }
    bool loadFactoryPreset(int index) noexcept override;
    [[nodiscard]] const char* getCurrentPresetName() const noexcept override;

    bool setParamByKey(std::string_view key, float value) noexcept override;
    bool getParamByKey(std::string_view key, float& outValue) const noexcept override;
    [[nodiscard]] std::string serializeStateJson() const override;
    bool deserializeStateJson(std::string_view jsonText) override;

    [[nodiscard]] const abd::engines::EngineControlInputDescriptor* getControlInputDescriptors(std::size_t& n) const noexcept override;
    void setControlInputs(const float* v, std::size_t n) noexcept override;
    void clearControlInputs() noexcept override;
    void setTransportContext(const abd::engines::EngineTransportContext& ctx) noexcept override;

    void noteOn(int midiNote, float velocity01, float accent01 = 0.0f) noexcept override;
    void noteOff(int midiNote) noexcept override;
    void allNotesOff() noexcept override;
    void setSustainPedal(bool down) noexcept override;
    bool renderBlock(float* outL, float* outR, int numSamples) noexcept override;
    void processBlockBypassed(float* outL, float* outR, int numSamples) noexcept;

    [[nodiscard]] std::size_t getParamCount() const noexcept override { return kParamCount; }
    [[nodiscard]] const abd::plugin::ParamDescriptor* getParamDescriptors() const noexcept override { return descriptors_.data(); }
    void setParamByIndex(std::uint32_t i, float plainValue) noexcept override;
    [[nodiscard]] float getParamByIndex(std::uint32_t i) const noexcept override;
    void handleRawMidi(const std::uint8_t* data, std::size_t size) noexcept override;
    [[nodiscard]] std::uint32_t getTailSamples() const noexcept override;
    bool mountBankMemory(const void* data, std::size_t sizeBytes) override { return mountBankFromMemory(data, sizeBytes); }
    [[nodiscard]] std::string getTelemetryJson() const override;
    std::string handleCustomBridgeCall(std::string_view method, std::string_view argsJson) override;

    bool mountBankFromFile(const std::string& filePath, const std::string& bankId = "roland_jv880", bool append = false);
    bool mountBankFromMemory(const void* data, std::size_t sizeBytes, const std::string& bankId = "roland_jv880", bool append = false);
    bool bootstrapWorkspaceAndMountBank();
    [[nodiscard]] bool isBankMounted() const noexcept { return bankMounted_.load(std::memory_order_relaxed); }
    [[nodiscard]] std::size_t mountedWaveCount() const noexcept { return mountedWaveCount_.load(std::memory_order_relaxed); }

private:
    void publishSnapshotLocked() noexcept;
    void applyFxAudio(const std::array<float, 9>& fx) noexcept;
    void drainAudioQueues() noexcept;
    void processMidiChunkAudio(const abd::plugin::SynthRawMidiChunk& chunk) noexcept;
    bool commitLoadedWavePool(abd::rompler::RomplerBankIndex&& nextIdx, bool append);

    mutable std::mutex controlMutex_;
    abd::rompler::StructuredRomplerEngine controlEngine_ {};
    abd::rompler::RomplerBankIndex bankIndex_ {};
    std::array<float, 9> controlFx_ { 1.0f, 0.0f, 0.35f, 0.40f, 0.28f, 1.0f, 4.0f, 0.30f, 1.0f };
    int controlPreset_ { 0 };
    std::array<char, 64> currentPresetName_ {};

    abd::plugin::AudioPatchMailbox<Jv880PatchSnapshot> patchMailbox_ {};
    abd::plugin::LockFreeBankSlot<abd::rompler::RomplerWavePool> bankSlot_ {};
    abd::plugin::SpscQueue<abd::plugin::SynthUiCommand, 256> uiQueue_ {};
    abd::plugin::SpscQueue<abd::plugin::SynthRawMidiChunk, 32> rawMidiQueue_ {};

    abd::rompler::RomplerVoicePool audioVoicePool_ {};
    abd::rompler::RomplerWavePool audioFallbackWavePool_ {};
    abd::rompler::StructuredRomplerEngine audioEngine_ {};
    abd::dsp::Dac32kStage dac32k_ {};
    abd::dsp::DspRolandJvChorus chorus_ {};
    abd::dsp::DspRolandJvReverb reverb_ {};
    abd::synth::DiagnosticSignalProbe probe_ {};
    abd::plugin::StandaloneSynthTelemetry<128> telemetry_ {};
    std::array<float, 9> audioFx_ { 1.0f, 0.0f, 0.35f, 0.40f, 0.28f, 1.0f, 4.0f, 0.30f, 1.0f };
    abd::engines::EngineTransportContext audioTransport_ {};
    std::array<abd::rompler::RomplerPatch, 64> factoryPatchCache_ {};
    std::array<std::array<char, 64>, 64> factoryPresetNames_ {};
    int factoryPresetCacheCount_ { 0 };

    std::array<abd::plugin::ParamDescriptor, kParamCount> descriptors_ {};
    double sampleRate_ { 48000.0 };
    std::atomic<bool> bankMounted_ { false };
    std::atomic<std::size_t> mountedWaveCount_ { 0u };
    std::atomic<float> revOnAtomic_ { 1.0f };
    std::atomic<float> revMixAtomic_ { 0.30f };
    std::atomic<float> pitchBendAtomic_ { 0.0f };
    std::atomic<float> modWheelAtomic_ { 0.0f };
};

} // namespace abd::jv880::plugin
