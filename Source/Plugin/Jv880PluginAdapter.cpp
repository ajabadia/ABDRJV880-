#include "Jv880PluginAdapter.h"

#include <choc/text/choc_JSON.h>

#include <algorithm>
#include <cmath>
#include <locale>
#include <memory>
#include <sstream>

namespace abd::jv880::plugin
{

const std::array<ParamSpec, Abdrjv880PluginEngine::kParamCount> Abdrjv880PluginEngine::kSpecs {{
    {  0u, "level",            "Patch Level",     "Master",    0.0f,  1.5f,   0.88f, false, false },
    {  1u, "pan",              "Patch Pan",       "Master",   -1.0f,  1.0f,   0.0f,  false, false },
    {  2u, "p1.level",         "T1 Level",        "Tones",     0.0f,  1.5f,   0.92f, false, false },
    {  3u, "p1.cutoffHz",      "T1 TVF Cutoff",   "Filter",   40.0f, 18000.f, 16000.f, false, false },
    {  4u, "p1.resonance",     "T1 TVF Reso",     "Filter",    0.0f,  0.95f,  0.10f, false, false },
    {  5u, "p1.coarse",        "T1 Coarse",       "Tones",   -24.f,  24.0f,   0.0f,  true,  false },
    {  6u, "p1.fine",          "T1 Fine",         "Tones",   -50.f,  50.0f,   0.0f,  false, false },
    {  7u, "p1.ampAttackMs",   "T1 TVA Attack",   "Envelopes", 0.5f, 4000.f,  2.0f,  false, false },
    {  8u, "p1.ampDecayMs",    "T1 TVA Decay",    "Envelopes", 5.0f, 6000.f, 140.0f, false, false },
    {  9u, "p1.ampSustain",    "T1 TVA Sustain",  "Envelopes", 0.0f,  1.0f,   0.72f, false, false },
    { 10u, "p1.ampReleaseMs",  "T1 TVA Release",  "Envelopes", 5.0f, 8000.f, 280.0f, false, false },
    { 11u, "p2.enabled",       "T2 Active",       "Tones",     0.0f,  1.0f,   0.0f,  true,  true  },
    { 12u, "p2.level",         "T2 Level",        "Tones",     0.0f,  1.5f,   0.70f, false, false },
    { 13u, "p2.cutoffHz",      "T2 TVF Cutoff",   "Filter",   40.0f, 18000.f, 12000.f, false, false },
    { 14u, "lfo1.rate",        "LFO 1 Rate",      "LFO",       0.1f,  20.0f,  4.5f,  false, false },
    { 15u, "lfo1.depth",       "LFO 1 Depth",     "LFO",       0.0f,  1.0f,   0.0f,  false, false },
    { 16u, "chorus.enabled",   "Chorus Power",    "Effects",   0.0f,  1.0f,   1.0f,  true,  true  },
    { 17u, "chorus.mode",      "Chorus Type",     "Effects",   0.0f,  7.0f,   0.0f,  true,  false },
    { 18u, "chorus.rate",      "Chorus Rate",     "Effects",   0.0f,  1.0f,   0.35f, false, false },
    { 19u, "chorus.depth",     "Chorus Depth",    "Effects",   0.0f,  1.0f,   0.40f, false, false },
    { 20u, "chorus.mix",       "Chorus Level",    "Effects",   0.0f,  1.0f,   0.28f, false, false },
    { 21u, "reverb.enabled",   "Reverb Power",    "Effects",   0.0f,  1.0f,   1.0f,  true,  true  },
    { 22u, "reverb.program",   "Reverb Type",     "Effects",   0.0f,  7.0f,   4.0f,  true,  false },
    { 23u, "reverb.mix",       "Reverb Level",    "Effects",   0.0f,  1.0f,   0.30f, false, false },
    { 24u, "dac32k.enabled",   "DAC 32 kHz Mode", "Master",    0.0f,  1.0f,   1.0f,  true,  true  },
}};

Abdrjv880PluginEngine::Abdrjv880PluginEngine()
{
    for (std::size_t i = 0; i < kParamCount; ++i)
    {
        const auto& s = kSpecs[i];
        std::uint32_t f = abd::plugin::kParamAutomatable;
        if (s.flag) f |= abd::plugin::kParamBoolean; else if (s.step) f |= abd::plugin::kParamStepped;
        descriptors_[i] = { s.idx, s.id, s.name, s.grp, s.lo, s.hi, s.def, f };
    }
    engine_.attachVoicePool(&voicePool_, 0);
    engine_.attachWavePool(&wavePool_);
    engine_.configureAsJv880();
    prepare(48000.0, 512);
    (void)bootstrapWorkspaceAndMountBank();
    (void)loadFactoryPresetLocked(0);
}

void Abdrjv880PluginEngine::prepare(double sampleRate, int maxBlockSize) noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    sampleRate_ = (sampleRate > 1000.0) ? sampleRate : 48000.0;
    voicePool_.prepare(sampleRate_);
    engine_.prepare(sampleRate_, maxBlockSize);
    dac32k_.prepare(sampleRate_, 32000.0, 14500.0);
    chorus_.prepare(sampleRate_);
    reverb_.prepare(sampleRate_);
    probe_.prepare(sampleRate_);
    applyFxParamsLocked();
}

void Abdrjv880PluginEngine::reset() noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    engine_.reset(); dac32k_.reset(); chorus_.reset(); reverb_.reset(); probe_.reset();
    liveTransport_ = {}; activeVoices_.store(0, std::memory_order_relaxed);
    peakL_.store(0.0f, std::memory_order_relaxed); peakR_.store(0.0f, std::memory_order_relaxed);
}

void Abdrjv880PluginEngine::applyFxParamsLocked() noexcept
{
    chorus_.setParameters(static_cast<int>(std::clamp(fxChorusMode_, 0.0f, 7.0f)), fxChorusRate_, fxChorusDepth_, 0.25f, fxChorusOn_ >= 0.5f ? fxChorusMix_ : 0.0f);
    reverb_.setParameters(static_cast<int>(std::clamp(fxRevProg_, 0.0f, 7.0f)), 0.72f, fxRevOn_ >= 0.5f ? std::clamp(fxRevMix_, 0.0f, 1.0f) : 0.0f);
    dac32k_.setEnabled(dac32kOn_ >= 0.5f);
}

std::uint32_t Abdrjv880PluginEngine::getTailSamples() const noexcept
{
    const double sec = (fxRevOn_ >= 0.5f && fxRevMix_ > 0.001f) ? 4.5 : 0.5;
    return static_cast<std::uint32_t>(std::lround(sampleRate_ * sec));
}

bool Abdrjv880PluginEngine::loadFactoryPresetLocked(int index) noexcept
{
    if (index < 0 || index >= engine_.getFactoryPresetCount()) return false;
    currentPreset_ = index;
    return engine_.loadFactoryPreset(index);
}

bool Abdrjv880PluginEngine::loadFactoryPreset(int index) noexcept
{ std::lock_guard<std::mutex> lk(engineMutex_); return loadFactoryPresetLocked(index); }

bool Abdrjv880PluginEngine::setParamByKey(std::string_view key, float value) noexcept
{
    if (!std::isfinite(value)) return false;
    std::lock_guard<std::mutex> lk(engineMutex_);
    if (key == "chorus.enabled") { fxChorusOn_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.mode")    { fxChorusMode_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.rate")    { fxChorusRate_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.depth")   { fxChorusDepth_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.mix")     { fxChorusMix_ = value; applyFxParamsLocked(); return true; }
    if (key == "reverb.enabled") { fxRevOn_ = value; applyFxParamsLocked(); return true; }
    if (key == "reverb.program") { fxRevProg_ = value; applyFxParamsLocked(); return true; }
    if (key == "reverb.mix")     { fxRevMix_ = value; applyFxParamsLocked(); return true; }
    if (key == "dac32k.enabled") { dac32kOn_ = value; applyFxParamsLocked(); return true; }
    return engine_.setParamByKey(key, value);
}

bool Abdrjv880PluginEngine::getParamByKey(std::string_view key, float& outValue) const noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    if (key == "chorus.enabled") { outValue = fxChorusOn_; return true; }
    if (key == "chorus.mode")    { outValue = fxChorusMode_; return true; }
    if (key == "chorus.rate")    { outValue = fxChorusRate_; return true; }
    if (key == "chorus.depth")   { outValue = fxChorusDepth_; return true; }
    if (key == "chorus.mix")     { outValue = fxChorusMix_; return true; }
    if (key == "reverb.enabled") { outValue = fxRevOn_; return true; }
    if (key == "reverb.program") { outValue = fxRevProg_; return true; }
    if (key == "reverb.mix")     { outValue = fxRevMix_; return true; }
    if (key == "dac32k.enabled") { outValue = dac32kOn_; return true; }
    return engine_.getParamByKey(key, outValue);
}

std::string Abdrjv880PluginEngine::serializeStateJson() const
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    std::string base = engine_.serializeStateJson();
    std::ostringstream fx;
    fx.imbue(std::locale::classic());
    fx << ",\"fx\":[" << fxChorusOn_ << ',' << fxChorusMode_ << ',' << fxChorusRate_ << ','
       << fxChorusDepth_ << ',' << fxChorusMix_ << ',' << fxRevOn_ << ',' << fxRevProg_ << ','
       << fxRevMix_ << ',' << dac32kOn_ << "]}";
    const auto pos = base.rfind('}');
    if (pos != std::string::npos) return base.substr(0, pos) + fx.str();
    return base;
}

bool Abdrjv880PluginEngine::deserializeStateJson(std::string_view j)
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    try
    {
        const auto v = choc::json::parse(j);
        if (v.isObject() && v.hasObjectMember("fx") && v["fx"].isArray() && v["fx"].size() >= 9u)
        {
            const auto& fx = v["fx"];
            auto numAt = [&](std::uint32_t i, float fb) {
                const float x = static_cast<float>(fx[i].getWithDefault<double>(fb));
                return std::isfinite(x) ? x : fb;
            };
            fxChorusOn_ = numAt(0, fxChorusOn_); fxChorusMode_ = numAt(1, fxChorusMode_);
            fxChorusRate_ = numAt(2, fxChorusRate_); fxChorusDepth_ = numAt(3, fxChorusDepth_);
            fxChorusMix_ = numAt(4, fxChorusMix_); fxRevOn_ = numAt(5, fxRevOn_);
            fxRevProg_ = numAt(6, fxRevProg_); fxRevMix_ = numAt(7, fxRevMix_);
            dac32kOn_ = numAt(8, dac32kOn_);
            applyFxParamsLocked();
        }
    }
    catch (...) {}
    return engine_.deserializeStateJson(j);
}
const abd::engines::EngineControlInputDescriptor* Abdrjv880PluginEngine::getControlInputDescriptors(std::size_t& n) const noexcept { return engine_.getControlInputDescriptors(n); }
void Abdrjv880PluginEngine::setControlInputs(const float* v, std::size_t n) noexcept { std::lock_guard<std::mutex> lk(engineMutex_); engine_.setControlInputs(v, n); }
void Abdrjv880PluginEngine::clearControlInputs() noexcept { std::lock_guard<std::mutex> lk(engineMutex_); engine_.clearControlInputs(); }
void Abdrjv880PluginEngine::setTransportContext(const abd::engines::EngineTransportContext& ctx) noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    auto eff = ctx;
    if (std::abs(ctx.pitchBendSemitones) < 1e-4f && std::abs(liveTransport_.pitchBendSemitones) > 1e-4f) eff.pitchBendSemitones = liveTransport_.pitchBendSemitones;
    engine_.setTransportContext(eff);
}

void Abdrjv880PluginEngine::setParamByIndex(std::uint32_t i, float v) noexcept { if (i < kParamCount) (void)setParamByKey(kSpecs[i].id, v); }
float Abdrjv880PluginEngine::getParamByIndex(std::uint32_t i) const noexcept { float v = 0.0f; return (i < kParamCount && getParamByKey(kSpecs[i].id, v)) ? v : 0.0f; }

} // namespace abd::jv880::plugin

namespace abd::plugin
{
const PluginDescriptor& getPluginDescriptor()
{
    static const PluginDescriptor kDesc {
        "com.abdsynths.abdrjv880", "ABDRJV880", "ABD Synths", "https://github.com/ajabadia/ABDRJV880", "0.1.0",
        "Roland JV-880 / SR-JV80 Super JV Synthesizer Module", 0x4A563838u, 1024, 768, true, true, 0u
    };
    return kDesc;
}
std::unique_ptr<IPluginEngine> createPluginEngine() { return std::make_unique<abd::jv880::plugin::Abdrjv880PluginEngine>(); }
} // namespace abd::plugin
