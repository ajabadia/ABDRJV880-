// AUTO-GENERATED FILE — DO NOT EDIT MANUALLY.
// Source schema: ABDRJV880
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ABDRJV880 { namespace Registry {

struct ParamSpec {
    std::uint32_t index;
    const char* id;
    const char* name;
    const char* group;
    float minValue;
    float maxValue;
    float defaultValue;
    int cc;
    int sysexOffset;
    std::uint8_t valueType;
    bool isDiscrete;
};

struct ParamLawEntry {
    float wireMin;
    float wireMax;
    float wireZeroCenter;
    float hostMin;
    float hostMax;
    float hostDefault;
    float domainMin;
    float domainMax;
    float curveP0;
    float curveP1;
    std::int32_t byteOffset;
    std::uint8_t bitShift;
    std::uint8_t bitMask;
    std::uint8_t curveType;
    bool hasWireZeroCenter;
};

inline constexpr std::size_t kParameterCount = 25;

inline constexpr std::array<ParamSpec, kParameterCount> kParameters {{
    { 0u, "level", "Patch Level", "Master", 0.0f, 1.5f, 0.88f, -1, 0, 0u, false },
    { 1u, "pan", "Patch Pan", "Master", -1.0f, 1.0f, 0.0f, -1, 1, 0u, false },
    { 2u, "p1.level", "T1 Level", "Tones", 0.0f, 1.5f, 0.92f, -1, 2, 0u, false },
    { 3u, "p1.cutoffHz", "T1 TVF Cutoff", "Filter", 40.0f, 18000.0f, 16000.0f, -1, 3, 0u, false },
    { 4u, "p1.resonance", "T1 TVF Reso", "Filter", 0.0f, 0.95f, 0.1f, -1, 4, 0u, false },
    { 5u, "p1.coarse", "T1 Coarse", "Tones", -24.0f, 24.0f, 0.0f, -1, 5, 1u, true },
    { 6u, "p1.fine", "T1 Fine", "Tones", -50.0f, 50.0f, 0.0f, -1, 6, 0u, false },
    { 7u, "p1.ampAttackMs", "T1 TVA Attack", "Envelopes", 0.5f, 4000.0f, 2.0f, -1, 7, 0u, false },
    { 8u, "p1.ampDecayMs", "T1 TVA Decay", "Envelopes", 5.0f, 6000.0f, 140.0f, -1, 8, 0u, false },
    { 9u, "p1.ampSustain", "T1 TVA Sustain", "Envelopes", 0.0f, 1.0f, 0.72f, -1, 9, 0u, false },
    { 10u, "p1.ampReleaseMs", "T1 TVA Release", "Envelopes", 5.0f, 8000.0f, 280.0f, -1, 10, 0u, false },
    { 11u, "p2.enabled", "T2 Active", "Tones", 0.0f, 1.0f, 0.0f, -1, 11, 2u, true },
    { 12u, "p2.level", "T2 Level", "Tones", 0.0f, 1.5f, 0.7f, -1, 12, 0u, false },
    { 13u, "p2.cutoffHz", "T2 TVF Cutoff", "Filter", 40.0f, 18000.0f, 12000.0f, -1, 13, 0u, false },
    { 14u, "lfo1.rate", "LFO 1 Rate", "LFO", 0.1f, 20.0f, 4.5f, -1, 14, 0u, false },
    { 15u, "lfo1.depth", "LFO 1 Depth", "LFO", 0.0f, 1.0f, 0.0f, -1, 15, 0u, false },
    { 16u, "chorus.enabled", "Chorus Power", "Effects", 0.0f, 1.0f, 1.0f, -1, 16, 3u, true },
    { 17u, "chorus.mode", "Chorus Type", "Effects", 0.0f, 7.0f, 0.0f, -1, 17, 2u, true },
    { 18u, "chorus.rate", "Chorus Rate", "Effects", 0.0f, 1.0f, 0.35f, -1, 18, 0u, false },
    { 19u, "chorus.depth", "Chorus Depth", "Effects", 0.0f, 1.0f, 0.4f, -1, 19, 0u, false },
    { 20u, "chorus.mix", "Chorus Level", "Effects", 0.0f, 1.0f, 0.28f, -1, 20, 0u, false },
    { 21u, "reverb.enabled", "Reverb Power", "Effects", 0.0f, 1.0f, 1.0f, -1, 21, 3u, true },
    { 22u, "reverb.program", "Reverb Type", "Effects", 0.0f, 7.0f, 4.0f, -1, 22, 2u, true },
    { 23u, "reverb.mix", "Reverb Level", "Effects", 0.0f, 1.0f, 0.3f, -1, 23, 0u, false },
    { 24u, "dac32k.enabled", "DAC 32 kHz Mode", "Master", 0.0f, 1.0f, 1.0f, -1, -1, 3u, true }
}};

inline constexpr std::array<ParamLawEntry, kParameterCount> kParamLaws {{
    { 0.0f, 1.5f, 0.0f, 0.0f, 1.5f, 0.88f, 0.0f, 1.5f, 1.0f, 1.0f, 24, 0u, 0u, 0u, false },
    { -1.0f, 1.0f, 64.0f, -1.0f, 1.0f, 0.0f, -64.0f, 63.0f, 1.0f, 1.0f, 25, 0u, 0u, 0u, true },
    { 0.0f, 1.5f, 0.0f, 0.0f, 1.5f, 0.92f, 0.0f, 1.0f, 1.0f, 1.0f, 92, 0u, 0u, 0u, false },
    { 40.0f, 18000.0f, 0.0f, 40.0f, 18000.0f, 16000.0f, 20.0f, 18000.0f, 20.0f, 6.7958f, 74, 0u, 0u, 1u, false },
    { 0.0f, 0.95f, 0.0f, 0.0f, 0.95f, 0.1f, 0.0f, 1.0f, 1.0f, 1.0f, 75, 0u, 0u, 0u, false },
    { -24.0f, 24.0f, 64.0f, -24.0f, 24.0f, 0.0f, -48.0f, 48.0f, 1.0f, 1.0f, 56, 0u, 0u, 0u, true },
    { -50.0f, 50.0f, 64.0f, -50.0f, 50.0f, 0.0f, -50.0f, 50.0f, 1.0f, 1.0f, 57, 0u, 0u, 0u, true },
    { 0.5f, 4000.0f, 0.0f, 0.5f, 4000.0f, 2.0f, 0.5f, 4000.0f, 1.0f, 1.0f, 105, 0u, 0u, 1u, false },
    { 5.0f, 6000.0f, 0.0f, 5.0f, 6000.0f, 140.0f, 5.0f, 6000.0f, 1.0f, 1.0f, 107, 0u, 0u, 1u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.72f, 0.0f, 1.0f, 1.0f, 1.0f, 110, 0u, 0u, 0u, false },
    { 5.0f, 8000.0f, 0.0f, 5.0f, 8000.0f, 280.0f, 5.0f, 8000.0f, 1.0f, 1.0f, 111, 0u, 0u, 1u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 3, 0u, 0u, 0u, false },
    { 0.0f, 1.5f, 0.0f, 0.0f, 1.5f, 0.7f, 0.0f, 1.0f, 1.0f, 1.0f, 92, 0u, 0u, 0u, false },
    { 40.0f, 18000.0f, 0.0f, 40.0f, 18000.0f, 12000.0f, 20.0f, 18000.0f, 20.0f, 6.7958f, 74, 0u, 0u, 1u, false },
    { 0.1f, 20.0f, 0.0f, 0.1f, 20.0f, 4.5f, 0.1f, 20.0f, 1.0f, 1.0f, 37, 0u, 0u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 43, 0u, 0u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 2, 1u, 2u, 0u, false },
    { 0.0f, 7.0f, 0.0f, 0.0f, 7.0f, 0.0f, 0.0f, 7.0f, 1.0f, 1.0f, 17, 0u, 3u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.35f, 0.0f, 20.0f, 1.0f, 1.0f, 20, 0u, 0u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.4f, 0.0f, 100.0f, 1.0f, 1.0f, 19, 0u, 0u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.28f, 0.0f, 100.0f, 1.0f, 1.0f, 18, 0u, 127u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 2, 0u, 1u, 0u, false },
    { 0.0f, 7.0f, 0.0f, 0.0f, 7.0f, 4.0f, 0.0f, 7.0f, 1.0f, 1.0f, 13, 0u, 7u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.3f, 0.0f, 100.0f, 1.0f, 1.0f, 14, 0u, 0u, 0u, false },
    { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, -1, 0u, 0u, 0u, false }
}};

[[nodiscard]] inline const ParamSpec* findParameterById(std::string_view id) noexcept {
    for (const auto& entry : kParameters) {
        if (entry.id != nullptr && id == entry.id) return &entry;
    }
    return nullptr;
}

} } // namespace ABDRJV880::Registry
