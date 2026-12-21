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

export const JV880_PARAM_INDEX = {
  level: 0, pan: 1, 'p1.level': 2, 'p1.cutoffHz': 3, 'p1.resonance': 4, 'p1.coarse': 5, 'p1.fine': 6,
  'p1.ampAttackMs': 7, 'p1.ampDecayMs': 8, 'p1.ampSustain': 9, 'p1.ampReleaseMs': 10,
  'p2.enabled': 11, 'p2.level': 12, 'p2.cutoffHz': 13, 'lfo1.rate': 14, 'lfo1.depth': 15,
  'chorus.enabled': 16, 'chorus.mode': 17, 'chorus.rate': 18, 'chorus.depth': 19, 'chorus.mix': 20,
  'reverb.enabled': 21, 'reverb.program': 22, 'reverb.mix': 23, 'dac32k.enabled': 24,
};
