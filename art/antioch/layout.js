/* The grid: every line that anything stands on, named once. The rendered panel, what is printed on it and what the plugin draws
   all take their places from here. Panel pixels, 15 to an HP, 380 high. */
(function (root) {
  const HP = 15, H = 380, W = 30 * HP, G = 6, RAIL = 16;    // G: every margin, and the gap between two displays; RAIL: what the rack's rails need, with the screws
  const IN = 4, R = 11, BY = 5, CAP = 5.6;                  // the dark margin inside a display; the radius of a jack's ring; from a jack to what belongs to it; the height of a capital
  const KNOB = 11.2, RING = 15, OPEN = 140, LIGHTS = 11;    // a knob with its washer; the circle of lamps round it, how far they go to either side of the top in degrees, and how many there are
  const many = (n, f) => Array.from({ length: n }, (_, i) => f(i)), to = (x0, y0, x1, y1) => [x0, y0, x1 - x0, y1 - y0];
  // ---- the parts. A patch depends on the order of the controls and of the inputs: the module counts its parameters and jacks so
  const CONTROLS = ['TUNE', 'FINE', 'GLIDE', 'START', 'END', 'SLICES', 'SENS', 'ATTACK', 'DECAY', 'SUSTAIN', 'RELEASE', 'SHAPE', 'LEVEL', 'PAN'];
  const COLUMNS = [['TUNE', 'FINE', 'GLIDE', 'START', 'END'], ['ATTACK', 'DECAY', 'SUSTAIN', 'RELEASE', 'SHAPE'], ['SLICES', 'SENS', 'LEVEL', 'PAN']];
  const INPUTS = ['V/OCT', 'GATE', 'VEL', 'SLICE', 'ZHAMBA'], OUTPUTS = ['ENV', 'L', 'R'], KEYS = ['LOAD', 'PLAY', '>', '<', '<>', 'LOOP', 'SLICE', '1-SHOT', 'LEGATO'];
  // ---- upright lines: three columns, and in each a unit: jack, knob, display. A small input is half as wide and has no knob
  const M0 = G, M1 = W - G, CW = 140, CG = (M1 - M0 - 3 * CW) / 2, COLUMN = i => M0 + i * (CW + CG), HALF = (CW - 10) / 2;
  const JX = R, KX = 2 * R + BY + 16.5, DX = 65, IX = 2 * R + BY;       // in a unit: the middle of its jack and of its knob, and where its display begins, with a knob and without one
  // ---- level lines: the sound; the keys right under it; six rows of units, all as high as the keys' bed
  const LINE = 29, PITCH = LINE + G, FOOT = H - RAIL, ROW = r => FOOT - LINE - (5 - r) * PITCH, MID = r => ROW(r) + LINE / 2, TOP0 = RAIL, BED0 = ROW(0) - PITCH, TOP1 = BED0 - G;
  const WAVE = to(M0, TOP0, M1, TOP1), BED = [M0, BED0, M1 - M0, LINE], BAY = [COLUMN(2), ROW(5), CW, LINE];
  const inside = ([x, y, w, h]) => [x + IN, y + IN, w - 2 * IN, h - 2 * IN];
  const PLACES = CONTROLS.map(s => { const c = COLUMNS.findIndex(l => l.includes(s)), r = COLUMNS[c].indexOf(s) + 1, x = COLUMN(c); return { c, r, jack: [x + JX, MID(r)], dial: [x + KX, MID(r)], display: to(x + DX, ROW(r), x + CW, ROW(r) + LINE) }; });
  const ENTRY = INPUTS.map((s, i) => { const x = i < 4 ? COLUMN(i >> 1) + (i % 2) * (HALF + 10) : COLUMN(2); return { jack: [x + JX, MID(0)], display: to(x + IX, ROW(0), x + (i < 4 ? HALF : CW), ROW(0) + LINE) }; });
  const OUTX = [321, 375, 417], EXIT = OUTX.map(x => [x, MID(5)]);
  const N = KEYS.length, KG = 3, KH = 25, KW = (M1 - M0 - 4 - (N - 1) * KG) / N, KEY = i => [M0 + 2 + i * (KW + KG), BED0 + 2, KW, KH], KEYX = i => KEY(i)[0] + KW / 2, PLAIN = 2; // the first two have no lamp
  const LAMPY = BED0 + 8.6, KEYWORD = BED0 + 15.2, SCREWS = [[1.5 * HP, HP / 2], [W - 1.5 * HP, HP / 2], [1.5 * HP, H - HP / 2], [W - 1.5 * HP, H - HP / 2]]; // on the holes of the rails
  // ---- what is printed: the word, where, the top and the height of its capitals, its weight, width and spacing. The displays name the rest
  const PRINT = [['ANTIOCH', W / 2, HP / 2 - 2.7, 5.4, 600, 88, .32]].concat(OUTPUTS.map((s, i) => [s, OUTX[i] + R + BY, MID(5) - CAP / 2, CAP, 600, 80, .02, 'left']));
  const SALMON = ['>', '<', '<>', '1-SHOT', 'LEGATO']; // keys that belong together have one colour, and the next ones the other
  const ONKEYS = KEYS.map((s, i) => [s, KEYX(i), i < PLAIN ? BED0 + 2 + KH / 2 - 4.7 / 2 - .4 : KEYWORD, 4.7, 600, 88, .05]).filter(k => !/[<>]/.test(k[0]));
  const arrow = (x, d) => [[x + 3.2 * d, KEYWORD + 2.5], [x - 2.2 * d, KEYWORD - .8], [x - 2.2 * d, KEYWORD + 5.8]];
  const SIGNS = [arrow(KEYX(2), 1), arrow(KEYX(3), -1), arrow(KEYX(4) - 3.6, -1), arrow(KEYX(4) + 3.6, 1)];
  const DISPLAYS = [WAVE, ...ENTRY.map(e => e.display), ...PLACES.map(p => p.display)], JACKS = [...ENTRY.map(e => [...e.jack, 'in']), ...PLACES.map(p => [...p.jack, 'in']), ...EXIT.map(p => [...p, 'out'])];

  const o = { HP, H, W, G, RAIL, IN, R, BY, CAP, KNOB, RING, OPEN, LIGHTS, CONTROLS, COLUMNS, INPUTS, OUTPUTS, KEYS, M0, M1, CW, CG, COLUMN, HALF, LINE, PITCH, ROW, MID, TOP0, TOP1, BED0, FOOT, WAVE, BED, BAY, inside, PLACES, ENTRY, EXIT, N, KEY, KEYX, PLAIN, LAMPY, SCREWS, DISPLAYS, JACKS, PRINT, ONKEYS, SIGNS };
  o.BLENDER = { W, H, DISPLAYS, BAYS: [BAY], BEDS: [BED], KEYS: many(N, i => KEY(i).concat(SALMON.includes(KEYS[i]) ? 1 : 0)), JACKS, SCREWS, KNOBS: PLACES.map(p => p.dial), KNOB, RING, OPEN, LIGHTS, LAMPS: many(N - PLAIN, i => [KEYX(i + PLAIN), LAMPY]) };
  if (typeof module !== 'undefined') module.exports = o; else root.LAYOUT = o;
})(typeof window !== 'undefined' ? window : globalThis);
