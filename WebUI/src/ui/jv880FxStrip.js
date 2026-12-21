/**
 * ABDRJV880 — Roland JV Stereo Chorus & Digital Reverb strip (9 DSP FX/DAC params, LCD-wired).
 * Strictly < 80 lines. 0 #hex color literals.
 */
import { UnitBindingScope, createKitCard, mountKitKnob, mountKitSegmented, mountKitToggle } from '@abdsynths/shared/components/unit-kit';

const CHORUS_MODES = ['T1', 'T2', 'T3', 'FB', 'FLG', 'SH', 'DIM', 'ST'];
const REVERB_PROGS = ['RM1', 'RM2', 'ST1', 'ST2', 'HL1', 'HL2', 'DLY', 'PAN'];

export function mountJv880FxStrip(hostEl, bridge, options = {}) {
  const scope = new UnitBindingScope();
  const wrap = document.createElement('div');
  wrap.className = 'abd-kit-grid-2 jv880-fx-strip';
  hostEl.appendChild(wrap);
  const opts = { locale: options.locale || 'es', onParamInput: options.onParamInput };

  const cCh = createKitCard(wrap, { id: 'jv880-chorus', title: 'Roland JV Stereo Chorus' });
  const chTop = document.createElement('div'); chTop.className = 'abd-kit-row';
  const chKnobs = document.createElement('div'); chKnobs.className = 'abd-kit-controls';
  cCh.bodyEl.append(chTop, chKnobs);
  mountKitToggle(chTop, scope, bridge, { key: 'chorus.enabled', label: 'Activo', default: 1 }, opts);
  mountKitSegmented(chTop, scope, bridge, { key: 'chorus.mode', label: 'Tipo', choices: CHORUS_MODES, default: 0 }, opts);
  for (const [key, label, def] of [['chorus.rate', 'Vel.', 0.35], ['chorus.depth', 'Prof.', 0.40], ['chorus.mix', 'Nivel', 0.28]]) {
    mountKitKnob(chKnobs, scope, bridge, { key, label, min: 0, max: 1, defaultValue: def }, { ...opts, size: 'sm' });
  }

  const cRv = createKitCard(wrap, { id: 'jv880-reverb', title: 'Roland JV Digital Reverb' });
  const rvTop = document.createElement('div'); rvTop.className = 'abd-kit-row';
  const rvKnobs = document.createElement('div'); rvKnobs.className = 'abd-kit-controls';
  cRv.bodyEl.append(rvTop, rvKnobs);
  mountKitToggle(rvTop, scope, bridge, { key: 'reverb.enabled', label: 'Activo', default: 1 }, opts);
  mountKitSegmented(rvTop, scope, bridge, { key: 'reverb.program', label: 'Tipo', choices: REVERB_PROGS, default: 4 }, opts);
  mountKitToggle(rvTop, scope, bridge, { key: 'dac32k.enabled', label: 'DAC 32 kHz', default: 1 }, opts);
  mountKitKnob(rvKnobs, scope, bridge, { key: 'reverb.mix', label: 'Nivel', min: 0, max: 1, defaultValue: 0.30 }, { ...opts, size: 'sm' });

  const sync = (st) => scope.syncAll(st || bridge.getState?.() || {});
  const unsub = bridge.onStateChange?.(sync);
  sync();
  return { el: wrap, sync, destroy: () => { unsub?.(); scope.destroy(); wrap.remove(); } };
}
