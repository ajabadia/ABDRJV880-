import { createUniversalSynthBridge } from '@abdsynths/shared/standalone-host';
import {
  buildDefaultRomplerFlatState, extractRomplerPatchMeta, flattenRomplerStateJson,
} from '@abdsynths/shared/components/SynthEngines/StructuredRompler/romplerStateFlatten.js';
import { JV880_FACTORY_PRESETS, JV880_PARAM_INDEX } from './jv880Presets.js';
import { ensureNativeBank } from './rpcResult.js';

const FX_DEFAULTS = {
  'chorus.enabled': 1, 'chorus.mode': 0, 'chorus.rate': 0.35, 'chorus.depth': 0.40, 'chorus.mix': 0.28,
  'reverb.enabled': 1, 'reverb.program': 4, 'reverb.mix': 0.30, 'dac32k.enabled': 1,
};
const FX_KEYS = Object.keys(FX_DEFAULTS);

export function createJv880Bridge() {
  return createUniversalSynthBridge({
    descriptor: {
      typeId: 'jv880_synth',
      displayName: 'ABDRJV880 (Roland JV-880 / SR-JV80)',
      supportsDrumMode: false,
      supportsBankArchives: true,
    },
    defaultState: { ...buildDefaultRomplerFlatState({ filterModel: 5, filterCutoffHz: 16000 }), ...FX_DEFAULTS },
    paramIndexMap: JV880_PARAM_INDEX,
    factoryPresets: JV880_FACTORY_PRESETS,
    processorName: 'abd-universal-wasm-processor',
    workletUrls: ['/wasm/universalSynthWorklet.js', './wasm/universalSynthWorklet.js'],
    wasmUrls: ['/wasm/abdrjv880_dsp.wasm', './wasm/abdrjv880_dsp.wasm'],
    bankFetchUrls: ['./banks/Roland_JV880.abdbank', '/banks/Roland_JV880.abdbank'],
    parseStateJson: (str, parsed) => {
      const flat = flattenRomplerStateJson(str, 'jv880_synth');
      if (Array.isArray(parsed.fx)) {
        FX_KEYS.forEach((k, i) => {
          const v = Number(parsed.fx[i]);
          if (Number.isFinite(v)) flat[k] = v;
        });
      }
      const meta = extractRomplerPatchMeta(str);
      return { flat, patchMeta: meta?.partials?.length ? meta : null };
    },
    customMethods: ({ rpc, isNative }) => ({
      ensureWaveBankLoaded: async () => (isNative ? ensureNativeBank(rpc) : true),
    }),
  });
}
