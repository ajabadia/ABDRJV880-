#include "Jv880PluginAdapter.h"

#include <algorithm>
#include <cstring>

namespace abd::jv880::plugin
{

void Abdrjv880PluginEngine::applyFxAudio(const std::array<float, 9>& fx) noexcept
{
    audioFx_ = fx;
    chorus_.setParameters(static_cast<int>(std::clamp(fx[1], 0.0f, 7.0f)), fx[2], fx[3], 0.25f, fx[0] >= 0.5f ? fx[4] : 0.0f);
    reverb_.setParameters(static_cast<int>(std::clamp(fx[6], 0.0f, 7.0f)), 0.72f, fx[5] >= 0.5f ? std::clamp(fx[7], 0.0f, 1.0f) : 0.0f);
    dac32k_.setEnabled(fx[8] >= 0.5f);
}

void Abdrjv880PluginEngine::processMidiChunkAudio(const abd::plugin::SynthRawMidiChunk& chunk) noexcept
{
    if (chunk.size == 0u) return;
    const std::uint8_t status = chunk.bytes[0] & 0xF0u;
    if (status == 0x90u && chunk.size >= 3u)
    {
        const int n = chunk.bytes[1] & 0x7Fu, v = chunk.bytes[2] & 0x7Fu;
        if (v > 0) audioEngine_.noteOn(n, static_cast<float>(v) / 127.0f, 0.0f);
        else audioEngine_.noteOff(n);
    }
    else if (status == 0x80u && chunk.size >= 2u) audioEngine_.noteOff(chunk.bytes[1] & 0x7Fu);
    else if (status == 0xB0u && chunk.size >= 3u)
    {
        const int cc = chunk.bytes[1] & 0x7Fu, val = chunk.bytes[2] & 0x7Fu;
        const float norm = static_cast<float>(val) / 127.0f;
        if (cc == 64) audioEngine_.setSustainPedal(val >= 64);
        else if (cc == 120 || cc == 123) audioEngine_.allNotesOff();
        else if (cc == 1) { audioTransport_.modWheel01 = norm; audioEngine_.setTransportContext(audioTransport_); }
        else if (cc == 7) (void)audioEngine_.setParamByKey("level", norm * 1.5f);
        else if (cc == 10) (void)audioEngine_.setParamByKey("pan", static_cast<float>(val - 64) / 63.0f);
        else if (cc == 74) (void)audioEngine_.setParamByKey("p1.cutoffHz", 40.0f + norm * 17960.0f);
        else if (cc == 91) { audioFx_[7] = norm; applyFxAudio(audioFx_); }
        else if (cc == 93) { audioFx_[4] = norm; applyFxAudio(audioFx_); }
    }
    else if (status == 0xE0u && chunk.size >= 3u)
    {
        const int raw14 = (chunk.bytes[1] & 0x7Fu) | ((chunk.bytes[2] & 0x7Fu) << 7);
        audioTransport_.pitchBendSemitones = (static_cast<float>(raw14 - 8192) / 8192.0f) * 2.0f;
        audioEngine_.setTransportContext(audioTransport_);
    }
    else if (status == 0xC0u && chunk.size >= 2u)
    {
        const int prog = chunk.bytes[1] & 0x7Fu;
        if (prog >= 0 && prog < factoryPresetCacheCount_)
        {
            audioEngine_.patch() = factoryPatchCache_[static_cast<std::size_t>(prog)];
            audioEngine_.setCurrentPresetName(factoryPresetNames_[static_cast<std::size_t>(prog)].data());
        }
    }
}

void Abdrjv880PluginEngine::drainAudioQueues() noexcept
{
    if (auto* nextPool = bankSlot_.tryAcquireForAudio())
        audioEngine_.attachWavePool(nextPool);

    Jv880PatchSnapshot snap {};
    if (patchMailbox_.tryConsumeForAudio(snap))
    {
        audioEngine_.patch() = snap.patch;
        audioEngine_.setCurrentPresetName(snap.presetName.data());
        applyFxAudio(snap.fx);
    }

    audioTransport_.pitchBendSemitones = pitchBendAtomic_.load(std::memory_order_relaxed);
    audioTransport_.modWheel01 = modWheelAtomic_.load(std::memory_order_relaxed);
    audioEngine_.setTransportContext(audioTransport_);

    abd::plugin::SynthUiCommand cmd {};
    while (uiQueue_.pop(cmd))
    {
        switch (cmd.type)
        {
            case abd::plugin::SynthUiCommand::Type::NoteOn: audioEngine_.noteOn(cmd.a, cmd.b, cmd.c); break;
            case abd::plugin::SynthUiCommand::Type::NoteOff: audioEngine_.noteOff(cmd.a); break;
            case abd::plugin::SynthUiCommand::Type::AllNotesOff: audioEngine_.allNotesOff(); break;
            case abd::plugin::SynthUiCommand::Type::Sustain: audioEngine_.setSustainPedal(cmd.a != 0); break;
            case abd::plugin::SynthUiCommand::Type::PitchBend:
                audioTransport_.pitchBendSemitones = cmd.b; audioEngine_.setTransportContext(audioTransport_); break;
            case abd::plugin::SynthUiCommand::Type::ModWheel:
                audioTransport_.modWheel01 = std::clamp(cmd.b, 0.0f, 1.0f); audioEngine_.setTransportContext(audioTransport_); break;
            default: break;
        }
    }

    abd::plugin::SynthRawMidiChunk chunk {};
    while (rawMidiQueue_.pop(chunk)) processMidiChunkAudio(chunk);
}

void Abdrjv880PluginEngine::noteOn(int midiNote, float velocity01, float accent01) noexcept
{ (void)uiQueue_.push({ abd::plugin::SynthUiCommand::Type::NoteOn, std::clamp(midiNote, 0, 127), std::clamp(velocity01, 0.0f, 1.0f), accent01 }); }

void Abdrjv880PluginEngine::noteOff(int midiNote) noexcept
{ (void)uiQueue_.push({ abd::plugin::SynthUiCommand::Type::NoteOff, std::clamp(midiNote, 0, 127), 0.0f, 0.0f }); }

void Abdrjv880PluginEngine::allNotesOff() noexcept
{ (void)uiQueue_.push({ abd::plugin::SynthUiCommand::Type::AllNotesOff, 0, 0.0f, 0.0f }); }

void Abdrjv880PluginEngine::setSustainPedal(bool down) noexcept
{ (void)uiQueue_.push({ abd::plugin::SynthUiCommand::Type::Sustain, down ? 1 : 0, 0.0f, 0.0f }); }

void Abdrjv880PluginEngine::handleRawMidi(const std::uint8_t* data, std::size_t size) noexcept
{
    if (!data || size == 0u) return;
    abd::plugin::SynthRawMidiChunk chunk {};
    const std::size_t copyLen = std::min(size, sizeof(chunk.bytes));
    std::memcpy(chunk.bytes, data, copyLen);
    chunk.size = static_cast<std::uint16_t>(copyLen);
    (void)rawMidiQueue_.push(chunk);
}

bool Abdrjv880PluginEngine::renderBlock(float* outL, float* outR, int numSamples) noexcept
{
    if (!outL || !outR || numSamples <= 0) return false;
    std::memset(outL, 0, sizeof(float) * static_cast<std::size_t>(numSamples));
    std::memset(outR, 0, sizeof(float) * static_cast<std::size_t>(numSamples));
    drainAudioQueues();

    const bool active = audioEngine_.renderBlock(outL, outR, numSamples);
    dac32k_.processStereo(outL, outR, numSamples);
    if (audioFx_[0] >= 0.5f && audioFx_[4] > 0.001f)
    {
        float cL[64], cR[64];
        for (int off = 0; off < numSamples; off += 64)
        {
            const int n = std::min(64, numSamples - off);
            chorus_.process(outL + off, outR + off, cL, cR, n);
            for (int i = 0; i < n; ++i) { outL[off + i] += cL[i]; outR[off + i] += cR[i]; }
        }
    }
    if (audioFx_[5] >= 0.5f && audioFx_[7] > 0.001f)
    {
        float rL[64], rR[64];
        for (int off = 0; off < numSamples; off += 64)
        {
            const int n = std::min(64, numSamples - off);
            reverb_.process(outL + off, outR + off, rL, rR, n);
            for (int i = 0; i < n; ++i) { outL[off + i] += rL[i]; outR[off + i] += rR[i]; }
        }
    }
    return telemetry_.processOutputAndCapture(outL, outR, numSamples, probe_, audioVoicePool_.getActiveVoiceCount(), active);
}

void Abdrjv880PluginEngine::processBlockBypassed(float* outL, float* outR, int numSamples) noexcept
{
    if (!outL || numSamples <= 0) return;
    float* right = outR ? outR : outL;
    drainAudioQueues();
    audioEngine_.allNotesOff();
    (void)audioEngine_.renderBlock(outL, right, numSamples);
    telemetry_.clearOnBypass(outL, right, numSamples);
}

} // namespace abd::jv880::plugin
