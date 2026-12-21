import '@abdsynths/midi-keyb/keyboard.css';
import '@abdsynths/shared/styles';
import './styles/jv880-standalone.css';

import {
  createStandaloneSynthShell, createThemeManager, ensureWorkspaceGate,
  MidiMonitorModal, MultiBusFxRackModal,
} from '@abdsynths/shared/components';
import { openHardwareMidiModal } from '@abdsynths/shared/components/BankManager/index.js';
import rolandJv880Contract from '@abdsynths/shared/contracts/roland_jv880.json';
import { createWorkspaceStorageDriver } from '@abdsynths/shared/utils/BanksStorage/index.js';
import { createJv880EnginePanel } from '@abdsynths/shared/components/synth-engines';
import { createKeyboard } from '@abdsynths/midi-keyb';
import { createJv880Bridge } from './bridge/jv880Bridge.js';
import { mountJv880FxStrip } from './ui/jv880FxStrip.js';
import { buildJv880NavMenus } from './ui/jv880NavSetup.js';

export async function mountStandaloneJv880(rootEl, options = {}) {
  const bridge = options.bridge || createJv880Bridge();
  const locale = options.locale || 'es';
  if (bridge.isNative) {
    const storageDriver = createWorkspaceStorageDriver({});
    const gate = await ensureWorkspaceGate({
      synthName: 'ABDRJV880',
      locale,
      storageDriver,
      onProvision: () => bridge.rpc('bootstrapWorkspace', {}),
    });
    if (gate?.configured !== true) return null;
  }

  const themeMgr = createThemeManager({ defaultFamily: 'jv880', familyStorageKey: 'abdrjv880.themeFamily', schemeStorageKey: 'abdrjv880.polarity' });
  const polarity = options.initialPolarity || themeMgr.getRenderedScheme();
  const midiMon = new MidiMonitorModal();
  const fxRack = new MultiBusFxRackModal({ bridge, locale });
  const aboutDialog = {
    appName: 'ABDRJV880',
    subtitle: 'Roland JV-880 / SR-JV80 Super JV Synthesizer Module',
    version: '0.1.0',
    repo: 'ajabadia/ABDRJV880',
    imageSrc: './assets/models/roland-jv880.webp',
  };

  let shell = null;
  let kbd = null;
  let kbdVisible = true;
  shell = createStandaloneSynthShell(rootEl, {
    unitId: 'abdrjv880',
    themeFamily: 'jv880',
    initialTheme: polarity,
    navBar: {
      brand: 'ABDRJV880',
      locale,
      menus: buildJv880NavMenus(),
      aboutDialog,
      onAction: (action) => {
        if (action === 'initPatch') bridge.loadFactoryPreset(0);
        else if (action === 'panic') bridge.allNotesOff();
        else if (action === 'openMidiMonitor') midiMon.open();
        else if (action === 'openFxRack') fxRack.open();
        else if (action === 'scanHardware') void openHardwareMidiModal({ contracts: [rolandJv880Contract], locale });
        else if (action === 'toggleKeyboard') { kbdVisible = !kbdVisible; if (shell.keyboardEl) shell.keyboardEl.hidden = !kbdVisible; }
      },
    },
  });

  const panel = createJv880EnginePanel(shell.bodyEl, bridge, { engineTypeId: 'jv880_synth', locale, showHeaderBar: true });
  const fxStrip = mountJv880FxStrip(shell.bodyEl, bridge, { locale, onParamInput: panel?.lcdApi?.onParamInput });
  kbd = createKeyboard(shell.keyboardEl, {
    octaves: 5,
    startOctave: 2,
    onNoteOn: (n, v) => { midiMon.log?.({ dir: 'INT', bytes: [0x90, n, Math.round(v * 127)] }); bridge.noteOn(n, v); },
    onNoteOff: (n) => { midiMon.log?.({ dir: 'INT', bytes: [0x80, n, 0] }); bridge.noteOff(n); },
    onPitchBend: (v) => bridge.setPitchBend?.(v),
    onModWheel: (v) => bridge.setModWheel?.(v),
    onSustain: (down) => bridge.setSustainPedal?.(down),
  });

  shell.registerCleanup(() => { fxRack.destroy?.(); midiMon.destroy?.(); fxStrip?.destroy?.(); panel?.destroy?.(); kbd?.destroy?.(); themeMgr.destroy(); bridge.destroy?.(); });
  document.body?.classList.add('is-ready');
  return { shell, panel, bridge, kbd, destroy: () => shell.destroy() };
}

if (typeof document !== 'undefined' && document.getElementById('app')) void mountStandaloneJv880(document.getElementById('app'));
