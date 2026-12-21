# Roadmap — ABDRJV880 (Roland JV-880 / SR-JV80)

## Phase 0 — Core PluginWrapper & DSP (v0.1.0)
- [x] `Jv880PluginAdapter` (`0% JUCE`, `CLAP` / `VST3` / `VST2` / `Standalone`, `DspRolandJvChorus`, `DspRolandBossReverb`, `Dac32kStage`)
- [x] `ABDRJV880_DrySmoke.exe` verifying `jv880_synth`, ROM mount (577 waves), finite stereo audio (5/5 presets), and state round-trip (`14/14 PASS`)
- [x] Aseptic `roland_jv880.json` hardware identity profile in `ABDShared/Contracts/`

## Phase 1 — WebUI, WASM, Banks & Themes (v0.1.0)
- [x] Standalone `abdrjv880_dsp.wasm` (`WasmWrapper.cmake`), `jv880Worklet.js`, `jv880Bridge.js`
- [x] UnitKit v2 UI (`createJv880EnginePanel` + Roland JV FX strip + LCD wiring + `MidiMonitorModal` + `.abd-boot-splash`)
- [x] `jv880` / `jv880-light` themes in `ABDShared`
- [x] Disk-First seeding of `Roland_JV880.abdbank` + 19 `SR-JV80-01..19` expansion banks into `WORKING FOLDER/ABDSynths/ABDRJV880/Banks/Factory/` (20 banks + 20 WebP covers)
- [x] `Tests/suiteCompliance.test.js` passing (`4/4 PASS`: `0% JUCE`, line limits, `0` CSS color literals)

## Phase 2 — A/B Calibration vs `jv880_juce` (v0.2.0)
- [ ] Spectral & envelope A/B benchmark with `ABDAudioLab` CLI against `jv880_juce` reference
- [ ] Full Roland `41 dev 46` DT1 SysEx bulk dump import/export
