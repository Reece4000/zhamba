/* The grid: every line that anything stands on, named once. The rendered panel, what is printed on it, the page and what is drawn on
   the displays all take their places from here. Panel pixels, 15 to an HP, 380 high. */
(function (root) {
  const HP = 15, H = 380, W1 = 43 * HP, W2 = 5 * HP, G = 6; // G: every margin and every gap
  const IN = 4, R = 11, NINST = 12, BY = 5;                 // the dark margin inside a display; the radius of a jack's ring; the instruments; BY: from a jack to what belongs to it, everywhere
  const to = (x0, y0, x1, y1) => [x0, y0, x1 - x0, y1 - y0], many = (n, f) => Array.from({ length: n }, (_, i) => f(i));
  // ---- upright lines. The left side is four equal columns from top to bottom: an input with its display, a part of the main screen, two keys
  const M0 = G, CW = 82, CG = 10, COL = i => M0 + i * (CW + CG), M1 = COL(3) + CW, R0 = M1 + G, PAST = 176, NAMES = PAST + IN, R1 = R0 + 229, B0 = R1 + G, B1 = B0 + 34;
  // ---- level lines: the bar at the top and, as high, the keys at the foot. An instrument is a row that ends at its jack; the keys' jacks are level with one of them
  const TOP0 = G, TOP1 = TOP0 + 29, MID = (TOP0 + TOP1) / 2, MAIN0 = TOP1 + G, FOOT = H - G, ROW = 27, LINE = i => MAIN0 + IN + i * ROW, OUTY = i => LINE(i) + 14, KJ = OUTY(10), BED0 = KJ + R + BY;
  // ---- the bar: a jack and its display in each of the four columns; clock, run and reset in a recess of their own and the tempo, over the instruments
  const DW = CW - 2 * R - BY, INX = i => COL(i) + R, INPUT = i => [COL(i) + 2 * R + BY, TOP0, DW, TOP1 - TOP0];
  const TEMPO = to(R0 + IN + PAST, TOP0, R1, TOP1), GROUP = to(R0, TOP0, TEMPO[0] - G, TOP1), WORD = { CLK: 15.9, RUN: 16.1, RST: 15.6 }, CP = (GROUP[2] - 3 * BY - 2 * R - WORD.RST) / 2, CX = i => R0 + BY + R + i * CP; // the recess keeps the same distance BY at both ends
  // ---- the big displays, and the jacks. PAST: how much of the time that has gone by is shown; then the names
  const MAIN1 = MAIN0 + 265, PATTERN = to(M0, MAIN0, M1, MAIN1), ROWS = to(R0, MAIN0, R1, FOOT), BAY = to(B0, MAIN0, B1, FOOT), OUTX = (B0 + B1) / 2;
  // ---- keys: two to a column, each under its jack
  const KG = 3, KW = (CW - 4 - KG) / 2, KH = FOOT - BED0 - 4, BEDS = many(4, i => to(COL(i), BED0, COL(i) + CW, FOOT)), KEY = i => [COL(i >> 1) + 2 + (i & 1) * (KW + KG), BED0 + 2, KW, KH], KX = i => KEY(i)[0] + KW / 2;
  // ---- the splitter, as high as the tracker's jacks: the first output is level with the first of them and the input with the last; three to four rows between
  const S0 = W1 + G, S1 = W1 + W2 - G, X2 = S0 + OUTX - B0, WINDOW = to(S0, TOP0, S1, TOP1), CAP = 5.6, SPY = i => OUTY(0) + i * ROW * 4 / 3, BAY2 = to(S0, MAIN0, S1, SPY(7) + OUTY(0) - MAIN0), INY = OUTY(11);

  // ---- the displays' pixels: one picture that covers them all, with a view into it for each; and the lines inside the pattern
  const DISPLAYS = many(4, INPUT).concat([TEMPO, PATTERN, ROWS]), inside = ([x, y, w, h]) => [x + IN, y + IN, w - 2 * IN, h - 2 * IN], P0 = inside(PATTERN), O0 = inside(ROWS), SX = P0[0], SY = TOP0 + IN, SW = O0[0] + O0[2] - SX, SH = O0[1] + O0[3] - SY;
  const VIEWS = DISPLAYS.map(d => { const [x, y, w, h] = inside(d); return { x: x - SX, y: y - SY, w, h }; });
  // the sixteen steps get what the map, the heads and the line at the foot leave, in whole pixels; what is written in a step stands in its middle
  const BAND = 27, HEAD = BAND + 2, FIRST = 37, SAY = 12, STEP = Math.floor((P0[3] - FIRST - SAY) / 16), UP = (STEP - 9) / 2, LAST = FIRST + 16 * STEP, SAYS = LAST + 3, EDGE = 4, LET = i => INPUT(i)[0] - M0, C = [EDGE, LET(0), LET(0) + 33, LET(0) + 59, LET(1), LET(2), LET(3)], END = C[6] + 43, PLAYS = EDGE + 9, HOLDS = PLAYS + 7; // the notes stand under the letter A, the three commands under B, C and D; between the row's number and the note: the triangle on the row that plays, and how long the note is held

  // ---- the jacks, and what is printed: the word, where, the top and the height of its capitals
  const JACKS = many(4, i => [INX(i), MID, 'in']).concat(many(3, i => [CX(i), MID, 'group']), many(8, i => [KX(i), KJ, 'in']), many(NINST, i => [OUTX, OUTY(i), 'out' + i]), many(8, i => [X2, SPY(i), 'bay']), [[X2, INY, 'in']]);
  const beside = (s, x, y) => [s, x + R + BY, y - CAP / 2, CAP, 600, 80, .02, 'left'], PRINT = ['CLK', 'RUN', 'RST'].map((s, i) => beside(s, CX(i), MID)).concat(['V/OCT', 'GATE', 'VEL', 'MOD', 'CC1', 'CC2', 'CC3', 'CC4'].map((s, i) => beside(s, X2, SPY(i))), [beside('IN', X2, INY)]);
  // on the keys: a word and under it the computer's key; on the other four an arrow
  const A = BED0 + 7.4, Z = A + 9.6, ONKEYS = ['SHIFT', 'OPTION', 'EDIT', 'PLAY'].map((s, i) => [s, KX(i), A, 4.7, 600, 88, .05]).concat([['Z', KX(1), Z, 4.4, 500], ['X', KX(2), Z, 4.4, 500]]);
  const at = (x, y, l) => l.map(([a, b]) => [x + a, y + b]), SIGNS = [[[-4, 0], [2.6, -4.6], [2.6, 4.6]], [[4, 0], [-2.6, -4.6], [-2.6, 4.6]], [[0, -3.6], [5, 2.8], [-5, 2.8]], [[0, 3.6], [5, -2.8], [-5, -2.8]]].map((l, i) => at(KX(4 + i), BED0 + 2 + KH / 2 - .4, l))
    .concat([at(KX(0), Z + 2.4, [[0, -2.6], [3, .4], [1.2, .4], [1.2, 2], [-1.2, 2], [-1.2, .4], [-3, .4]]), at(KX(3), Z + 1.4, [[-4.5, .3], [-3.8, .3], [-3.8, 1.9], [3.8, 1.9], [3.8, .3], [4.5, .3], [4.5, 2.6], [-4.5, 2.6]])]);

  const o = { HP, H, W1, W2, G, IN, R, BY, NINST, M0, M1, CW, CG, COL, R0, R1, B0, B1, TOP0, TOP1, MID, MAIN0, MAIN1, FOOT, BED0, BEDS, INX, INPUT, GROUP, WORD, CX, CP, TEMPO, PAST, NAMES, PATTERN, ROWS, BAY, ROW, LINE, OUTX, OUTY, KEY, KJ, KW, KH, KX, S0, S1, X2, CAP, WINDOW, SPY, BAY2, INY, DISPLAYS, inside, SX, SY, SW, SH, VIEWS, BAND, HEAD, STEP, UP, FIRST, LAST, SAYS, EDGE, END, PLAYS, HOLDS, C, LET, JACKS, PRINT, ONKEYS, SIGNS,
    KEYS: [['S'], ['O'], ['E'], ['P'], ['L'], ['R'], ['U'], ['D']] };
  o.BLENDER = { W1, W2, H, SX, SY, SW, SH, DISPLAYS: DISPLAYS.concat([WINDOW]), BAYS: [BAY, BAY2], GROUP, BEDS, KEYS: many(8, KEY), JACKS, Z: [OUTX, MID] };
  if (typeof module !== 'undefined') module.exports = o; else root.LAYOUT = o;
})(typeof window !== 'undefined' ? window : globalThis);
