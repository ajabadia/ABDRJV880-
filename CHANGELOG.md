# Changelog — ABDRJV880

## [0.1.0] - 2026-12-21
### Added
- **DSP Engine (`jv880_synth`)**: C++20 `Abdrjv880PluginEngine` (`0% JUCE`, `PluginWrapper`) wrapping `ABDShared::StructuredRomplerEngine::configureAsJv880()` with 64 factory presets, 25 parameters, `DspRolandJvChorus`, `DspRolandBossReverb`, and `Dac32kStage` (`dac32k.enabled`).
- **Native Targets (`0% JUCE`)**: Built `ABDRJV880.clap`, `ABDRJV880.vst3`, `ABDRJV880.dll` (VST2), and `ABDRJV880.exe` (Standalone `1024x768`).
- **WASM / WebUI**: Built standalone `abdrjv880_dsp.wasm` via `WasmWrapper.cmake`, `jv880Worklet.js`, `jv880Bridge.js` (Dual-Host RPC + WASM), `jv880FxStrip.js`, `.abd-boot-splash` (`roland-jv880.webp`), `MidiMonitorModal`, `createJv880EnginePanel`, and themes `jv880` / `jv880-light`.
- **Aseptic Contracts**: Added `ABDShared/Contracts/roland_jv880.json` hardware identity profile (`familyIdHex: "46 00"`, `modelIdHex: "00 02"`, `sysexHeaderHex: "41 10 46 12"`) and registered `abdrjv880` alias in `parameterSpecCatalog.js`.
- **Disk-First Factory Banks**: Seeded `WORKING FOLDER/ABDSynths/ABDRJV880/Banks/Factory/` with `Roland_JV880.abdbank` + 19 `SR-JV80-01..19` expansion banks (20 banks total) and 20 WebP covers in `_covers/`.
- **QA & Smoke Tests**: `ABDRJV880_DrySmoke.exe` (`14/14 PASS`, 577 PCM waves mounted, 5/5 presets finite non-silent stereo audio, state JSON round-trip) and `Tests/suiteCompliance.test.js` (`4/4 PASS`).
