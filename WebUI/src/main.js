import '@abdsynths/midi-keyb/keyboard.css';
import { createKeyboard } from '@abdsynths/midi-keyb';
import '@abdsynths/shared/styles';
import './styles/jv880-standalone.css';

import { mountStandaloneSynthApp } from '@abdsynths/shared/standalone-host';
import { createJv880EnginePanel } from '@abdsynths/shared/components/SynthEngines/StructuredRompler/structuredRomplerPanel.js';
import rolandJv880Contract from '@abdsynths/shared/contracts/roland_jv880.json';
import manifest from '../../synth.manifest.json';
import { PARAMETERS_SPEC } from './contracts/registry.gen.js';
import { createJv880Bridge } from './bridge/jv880Bridge.js';
import * as i18n from './i18n/index.js';
import { createJv880FxRackController } from './ui/jv880FxRack.js';

export function mountStandaloneJv880(rootEl, options = {}) {
  return mountStandaloneSynthApp(rootEl, {
    manifest,
    createBridge: createJv880Bridge,
    createPanel: createJv880EnginePanel,
    createFxRack: createJv880FxRackController,
    openBankModal: (opts) => import('./ui/jv880BankModal.js').then((m) => m.openJv880UnifiedBankModal(opts)),
    hardwareContract: rolandJv880Contract,
    parameters: PARAMETERS_SPEC.parameters,
    i18n,
    maxVoices: 16,
    aboutRepo: 'ajabadia/ABDRJV880',
    aboutVersion: '0.1.0',
    aboutImageSrc: './assets/models/roland-jv880.webp',
    keyboardSpecs: {
      createKeyboardFn: (opts) => createKeyboard(opts),
      tuneSpec: { key: 'p1.fine', label: 'Fine', labelEs: 'Afin.', min: -50, max: 50, defaultValue: 0, bipolar: true },
      panSpec: { key: 'pan', label: 'Pan', labelEs: 'Pan', min: -1, max: 1, defaultValue: 0, bipolar: true },
      volumeSpec: { key: 'level', label: 'Level', labelEs: 'Volumen', min: 0, max: 1.5, defaultValue: 0.88 },
    },
    randomizeParams: [
      { key: 'p1.cutoffHz', min: 400, max: 14400, step: 1 },
      { key: 'p1.resonance', min: 0, max: 0.75, step: 0.01 },
      { key: 'chorus.mix', min: 0, max: 0.65, step: 0.01 },
      { key: 'reverb.mix', min: 0, max: 0.65, step: 0.01 },
    ],
    extraActions: (action, _value, { panel }) => {
      if (action === 'tabPartials') { panel?.shell?.selectTab?.('partials', false); return true; }
      if (action === 'tabMod') { panel?.shell?.selectTab?.('mod', false); return true; }
      return false;
    },
    options,
  });
}

if (typeof document !== 'undefined' && document.getElementById('app')) void mountStandaloneJv880(document.getElementById('app'));
