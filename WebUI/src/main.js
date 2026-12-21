import '@abdsynths/midi-keyb/keyboard.css';
import '@abdsynths/shared/styles';
import './styles/jv880-standalone.css';

import { createStandaloneSynthShell, createThemeManager, MidiMonitorModal } from '@abdsynths/shared/components';
import { createJv880EnginePanel } from '@abdsynths/shared/components/synth-engines';
import { createKeyboard } from '@abdsynths/midi-keyb';
import { createJv880Bridge } from './bridge/jv880Bridge.js';
import { mountJv880FxStrip } from './ui/jv880FxStrip.js';

export async function mountStandaloneJv880(rootEl, options = {}) {
  const bridge = options.bridge || createJv880Bridge();
  const themeMgr = createThemeManager({ defaultFamily: 'jv880', familyStorageKey: 'abdrjv880.themeFamily', schemeStorageKey: 'abdrjv880.polarity' });
  const midiMon = new MidiMonitorModal();

  const shell = createStandaloneSynthShell(rootEl, {
    appName: 'ABDRJV880',
    subtitle: 'Roland JV-880 / SR-JV80 Super JV Synthesizer',
    themeManager: themeMgr,
    aboutDialog: {
      appName: 'ABDRJV880',
      subtitle: 'Roland JV-880 / SR-JV80 Super JV Synthesizer Module',
      version: '0.1.0',
      repo: 'ajabadia/ABDRJV880',
      imageSrc: './assets/models/roland-jv880.webp',
    },
    menus: [
      { id: 'tools', label: 'Herramientas', items: [{ id: 'midi-monitor', label: 'MIDI Monitor...', onSelect: () => midiMon.open() }] },
    ],
  });

  const panel = createJv880EnginePanel(shell.bodyEl, bridge, { engineTypeId: 'jv880_synth', locale: 'es', showHeaderBar: true });
  const fxStrip = mountJv880FxStrip(shell.bodyEl, bridge, { locale: 'es', onParamInput: panel?.lcdApi?.onParamInput });
  const kbd = createKeyboard(shell.keyboardEl, {
    octaves: 5,
    startOctave: 2,
    onNoteOn: (n, v) => { midiMon.log?.({ dir: 'INT', bytes: [0x90, n, Math.round(v * 127)] }); bridge.noteOn(n, v); },
    onNoteOff: (n) => { midiMon.log?.({ dir: 'INT', bytes: [0x80, n, 0] }); bridge.noteOff(n); },
    onPitchBend: (v) => bridge.setPitchBend?.(v),
    onModWheel: (v) => bridge.setModWheel?.(v),
    onSustain: (down) => bridge.setSustainPedal?.(down),
  });

  shell.registerCleanup(() => { midiMon.destroy?.(); fxStrip?.destroy?.(); panel?.destroy?.(); kbd?.destroy?.(); themeMgr.destroy(); bridge.destroy?.(); });
  document.body?.classList.add('is-ready');
  return { shell, panel, bridge, kbd, destroy: () => shell.destroy() };
}

if (typeof document !== 'undefined' && document.getElementById('app')) void mountStandaloneJv880(document.getElementById('app'));
