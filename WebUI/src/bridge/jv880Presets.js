import { PARAMETERS_SPEC } from '../contracts/registry.gen.js';
/**
 * ABDRJV880 — 64 factory patch names & 25 parameter index map (mirrors Jv880PluginAdapter.cpp).
 */
export const JV880_FACTORY_PRESETS = [
  'A.Piano 1', 'A.Piano 2', 'Mellow Piano', 'Pop Piano 1', 'Pop Piano 2', 'Pop Piano 3', 'MIDIed Grand', 'Country Bar',
  'Glist EPiano', 'MIDI EPiano', 'SA Rhodes', 'Dig Rhodes 1', 'Dig Rhodes 2', 'Stiky Rhodes', 'Guitr Rhodes', 'Nylon Rhodes',
  'Clav 1', 'Clav 2', 'Marimba', 'Marimba SW', 'Warm Vibe', 'Vibe', 'Wave Bells', 'Vibrobell',
  'Pipe Organ 1', 'Pipe Organ 2', 'Pipe Organ 3', 'E.Organ 1', 'E.Organ 2', 'Jazz Organ 1', 'Jazz Organ 2', 'Metal Organ',
  'Nylon Gtr 1', 'Flanged Nyln', 'Steel Guitar', 'PickedGuitar', '12 strings', 'Velo Harmnix', 'Nylon+Steel', 'SwitchOnMute',
  'JC Strat', 'Stratus', 'Syn Strat', 'Pop Strat', 'Clean Strat', 'Funk Gtr', 'Syn Guitar', 'Overdrive',
  'Fretless', 'St Fretless', 'Woody Bass 1', 'Woody Bass 2', 'Analog Bs 1', 'House Bass', 'Hip Bass', 'RockOut Bass',
  'Slap Bass', 'Thumpin Bass', 'Pick Bass', 'Wonder Bass', 'Yowza Bass', 'Rubber Bs 1', 'Rubber Bs 2', 'Stereoww Bs',
];

export const JV880_PARAM_INDEX = Object.freeze(Object.fromEntries(PARAMETERS_SPEC.parameters.map((p) => [p.id, p.index])));
