/**
 * ABDRJV880 Dual-Host Bridge (Native WebView2 RPC + Web AudioWorklet WASM fallback).
 * Strictly < 150 lines.
 */
import { BaseWasmAudioBridge, createWebViewBridgeClient, detectHostKind } from '@abdsynths/shared/utils';
import { JV880_FACTORY_PRESETS, JV880_PARAM_INDEX } from './jv880Presets.js';

const JV880_DEFAULT_STATE = {
  level: 0.88, pan: 0, 'p1.level': 0.92, 'p1.cutoffHz': 16000, 'p1.resonance': 0.10,
  'p1.coarse': 0, 'p1.fine': 0, 'p1.ampAttackMs': 2, 'p1.ampDecayMs': 140, 'p1.ampSustain': 0.72, 'p1.ampReleaseMs': 280,
  'p2.enabled': 0, 'p2.level': 0.7, 'p2.cutoffHz': 12000, 'lfo1.rate': 4.5, 'lfo1.depth': 0,
  'chorus.enabled': 1, 'chorus.mode': 0, 'chorus.rate': 0.35, 'chorus.depth': 0.40, 'chorus.mix': 0.28,
  'reverb.enabled': 1, 'reverb.program': 4, 'reverb.mix': 0.30, 'dac32k.enabled': 1,
};

export function createJv880Bridge() {
  const win = typeof window !== 'undefined' ? window : null;
  const isNative = detectHostKind(win) !== 'wasm';
  const state = { ...JV880_DEFAULT_STATE };
  const listeners = new Set();
  let presetIndex = 0;
  let presetName = JV880_FACTORY_PRESETS[0];

  const wasm = !isNative ? new BaseWasmAudioBridge({
    processorName: 'jv880-wasm-processor',
    workletUrls: ['/wasm/jv880Worklet.js', './wasm/jv880Worklet.js'],
    wasmUrls: ['/wasm/abdrjv880_dsp.wasm', './wasm/abdrjv880_dsp.wasm'],
  }) : null;
  const client = createWebViewBridgeClient({ wasmBridge: wasm });
  const rpc = (method, args = {}) => (isNative && win?.__ABD_BRIDGE__?.call ? win.__ABD_BRIDGE__.call(method, args) : client?.call?.(method, args));
  const emit = () => { const snap = { ...state, presetIndex, presetName }; listeners.forEach((fn) => fn(snap)); };

  const applyJson = (raw) => {
    try {
      const parsed = typeof raw === 'string' ? JSON.parse(raw) : raw;
      if (parsed && typeof parsed === 'object') {
        Object.entries(parsed.params || parsed).forEach(([k, v]) => { if (typeof v === 'number' && Number.isFinite(v)) state[k] = v; });
        emit();
      }
    } catch { /* ignore malformed state json */ }
  };

  if (wasm) {
    wasm.onMessage?.((msg) => {
      if (msg?.type === 'WASM_READY') {
        wasm.post({ type: 'GET_STATE_JSON' });
        if (typeof fetch === 'function') {
          void fetch('./banks/Roland_JV880.abdbank')
            .then((r) => (r?.ok ? r.arrayBuffer() : fetch('/banks/Roland_JV880.abdbank').then((r2) => (r2?.ok ? r2.arrayBuffer() : null))))
            .then((buf) => { if (buf?.byteLength) { wasm.post({ type: 'MOUNT_BANK', binary: buf }); wasm.post({ type: 'RAW_MIDI', bytes: [0xc0, presetIndex & 0x7f] }); } })
            .catch(() => {});
        }
      } else if (msg?.type === 'STATE_JSON' && msg.stateJson) applyJson(msg.stateJson);
    });
  } else if (isNative) {
    void Promise.resolve(rpc('getState', {})).then(applyJson).catch(() => {});
  }

  return {
    isNative,
    getDescriptor: () => ({ typeId: 'jv880_synth', displayName: 'ABDRJV880 (Roland JV-880 / SR-JV80)', supportsDrumMode: false, supportsBankArchives: true }),
    getState: () => ({ ...state, presetIndex, presetName }),
    getParam: (k) => state[k] ?? 0,
    setParam: (k, v) => {
      const num = Number(v);
      if (!Number.isFinite(num)) return;
      state[k] = num;
      if (isNative) void rpc('setParamByKey', { key: k, value: num });
      else if (wasm) {
        const idx = JV880_PARAM_INDEX[k];
        wasm.post(Number.isInteger(idx) ? { type: 'SET_PARAM_INDEX', index: idx, value: num } : { type: 'SET_STATE_JSON', stateJson: JSON.stringify({ [k]: num }) });
      }
      emit();
    },
    getPresetIndex: () => presetIndex,
    getPresetName: () => presetName,
    listFactoryPresets: () => JV880_FACTORY_PRESETS.slice(),
    loadFactoryPreset: (idx) => {
      const i = Math.max(0, Math.min(JV880_FACTORY_PRESETS.length - 1, Number(idx) | 0));
      presetIndex = i;
      presetName = JV880_FACTORY_PRESETS[i];
      if (isNative) void Promise.resolve(rpc('loadFactoryPreset', { index: i })).then(() => rpc('getState', {})).then(applyJson).catch(() => {});
      else if (wasm) { wasm.post({ type: 'RAW_MIDI', bytes: [0xc0, i & 0x7f] }); wasm.post({ type: 'GET_STATE_JSON' }); }
      emit();
      return true;
    },
    noteOn: (note, vel = 0.85) => {
      const n = Math.max(0, Math.min(127, Number(note) | 0)), v = Math.max(0.01, Math.min(1, Number(vel) || 0.85));
      if (isNative) void rpc('noteOn', { note: n, velocity: v });
      else if (wasm) { if (!wasm.isReady) void wasm.initAudio().then(() => wasm.post({ type: 'NOTE_ON', note: n, velocity: v })); else wasm.post({ type: 'NOTE_ON', note: n, velocity: v }); }
    },
    noteOff: (note) => {
      const n = Math.max(0, Math.min(127, Number(note) | 0));
      if (isNative) void rpc('noteOff', { note: n }); else wasm?.post({ type: 'NOTE_OFF', note: n });
    },
    allNotesOff: () => { if (isNative) void rpc('allNotesOff', {}); else wasm?.post({ type: 'ALL_NOTES_OFF' }); },
    setPitchBend: (v) => {
      const raw14 = Math.max(0, Math.min(16383, Math.round(8192 + Math.max(-1, Math.min(1, Number(v) || 0)) * 8191)));
      if (isNative) void rpc('handleRawMidi', { bytes: [0xe0, raw14 & 0x7f, (raw14 >> 7) & 0x7f] });
      else wasm?.post({ type: 'RAW_MIDI', bytes: [0xe0, raw14 & 0x7f, (raw14 >> 7) & 0x7f] });
    },
    setModWheel: (v) => {
      const cc = Math.max(0, Math.min(127, Math.round((Number(v) || 0) * 127)));
      if (isNative) void rpc('handleRawMidi', { bytes: [0xb0, 1, cc] }); else wasm?.post({ type: 'RAW_MIDI', bytes: [0xb0, 1, cc] });
    },
    setSustainPedal: (down) => {
      const cc = down ? 127 : 0;
      if (isNative) void rpc('handleRawMidi', { bytes: [0xb0, 64, cc] }); else wasm?.post({ type: 'RAW_MIDI', bytes: [0xb0, 64, cc] });
    },
    onStateChange: (fn) => { listeners.add(fn); return () => listeners.delete(fn); },
    rpc,
    setPresetName: (name) => {
      presetName = String(name || 'Patch');
      if (isNative) void rpc('setPresetName', { name: presetName });
      emit();
    },
    setEngineStateJson: (jsonText) => {
      const str = typeof jsonText === 'string' ? jsonText : JSON.stringify(jsonText);
      applyJson(str);
      if (isNative) void rpc('setEngineStateJson', str);
      else if (wasm) wasm.post({ type: 'SET_STATE_JSON', stateJson: str });
    },
    auditionNote: (note = 60, vel = 0.85, durationMs = 220) => {
      const n = Math.max(0, Math.min(127, Number(note) | 0));
      const v = Math.max(0.01, Math.min(1, Number(vel) || 0.85));
      if (isNative) void rpc('auditionNote', { note: n, velocity: v });
      else if (wasm) {
        const fire = () => { wasm.post({ type: 'NOTE_ON', note: n, velocity: v }); setTimeout(() => wasm.post({ type: 'NOTE_OFF', note: n }), Math.max(60, Number(durationMs) || 220)); };
        if (!wasm.isReady) void wasm.initAudio().then(fire); else fire();
      }
    },
    ensureWaveBankLoaded: async (bankId) => (isNative ? rpc('ensureWaveBankLoaded', { bankId }) : true),
    destroy: () => { listeners.clear(); wasm?.destroy?.(); },
  };
}
