# ABDRJV880 — Roland JV-880 / SR-JV80 Synthesizer Module

Virtual synthesizer plugin (`CLAP`, `VST3`, `VST2`, `Standalone`, `WASM`) implementing the **Roland JV-880** 4-Tone PCM synthesizer architecture with full support for the **19 `SR-JV80` expansion boards** (`SR-JV80-01 Pop` through `SR-JV80-19 House`).

## Architecture
- **0% JUCE** (`ABDShared::PluginWrapper`, C++20, CHOC WebView2, `miniaudio`, `libremidi`).
- **DSP Core**: `ABDShared::StructuredRomplerEngine` (`jv880_synth`, 4-Tone TVF/TVA, Roland JV Stereo Chorus + Digital Reverb, 32 kHz DAC option).
- **Aseptic Contracts**: `ABDShared/Contracts/roland_jv880_parameter_spec.json` + `roland_jv880_fx_microprogram.json` + `roland_jv880.json`.
- **Disk-First Factory Banks**: `WORKING FOLDER/ABDSynths/ABDRJV880/Banks/Factory/` (JV-880 ROM + 19 `SR-JV80` expansion banks with WebP covers).
- **WebUI**: UnitKit v2 (`createJv880EnginePanel`), `.abd-boot-splash`, `MidiMonitorModal`, `@abdsynths/midi-keyb`, `jv880` / `jv880-light` themes.

## Build & Run
```bat
build.bat
start.bat
```
