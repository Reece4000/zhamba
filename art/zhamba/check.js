/* Checks the grid. node art/zhamba/check.js [-v]
   1. Every edge of a display, a bay, the recess, the keys' bed, and every line of jacks, must lie exactly on an edge or a centre line of something in the
      row above or below it (upright lines) or in the column beside it (level lines). What has no partner is printed.
   2. Two lines in neighbouring rows or columns that are more than 0 and up to 6 pixels apart are printed: nearly level is worse than not level.
      Not meant: two things on the same centre line; and G, the gap, and IN, the margin in a display, between lines that both have their place.
   3. What stays must be named in ALONE or NEAR below, with the reason. A name there that is no longer needed is a fault too.
   4. Gaps, pairs, whole pixels, and what is printed. */
const L = require('./layout.js'), { G, R, IN, BY, CAP, PAST, NAMES, NINST, L0, L1 } = L, V = process.argv.includes('-v'); let n = 0, bad = 0;
const fault = (...a) => { bad++; console.log('OFF ', ...a); }, r2 = v => Math.round(v * 100) / 100, eq = (a, b) => Math.abs(a - b) < 1e-6, same = (what, a, b) => { n++; if (!eq(a, b)) fault(what, r2(a), r2(b)); }, ok = (what, v) => { n++; if (!v) fault(what); }, end = ([x, y, w, h]) => [x + w, y + h], ring = (x, y) => [x - R, y - R, 2 * R, 2 * R], many = (k, f) => Array.from({ length: k }, (_, i) => f(i));

// ---- the reasons
const ALONE = {
  'clock jack|centre': 'three equal steps in their recess, with the same margin at both ends',
  'recess|right': 'the gap G from the tempo display',
  'tempo display|left': 'the margin IN before what it says, which starts with the instruments\' numbers',
  'jack bay|left': 'the gap G from the instruments; the bay\'s centre line carries the jacks',
  'jack bay|centre': 'the middle between its two edges, which both have a line',
  'jack|centre': 'the middle of their bay',
  'instruments display|right': 'the gap G from the jack bay',
  'splitter jack|centre': 'level lines: eight at equal distances, three to four rows, so that every third is level with a row; upright: it stands in its bay as the outputs stand in theirs',
  'pattern display|bottom': 'the keys\' jacks need the room: more than twice as far from the display as from their keys',
  'input jack|centre': 'at the left edge of its column',
  'key bed|top': 'BY under its jacks; it is as high as the bar at the top, less one pixel',
  'splitter bay|bottom': 'as far under its last jack as its top is over the first',
};
const NEAR = {
  'row|splitter jack': 'the line between two rows, faint and within the display, with the jacks between: from those the splitter\'s are level or 9 away',
  'pattern display|row': 'an edge and the middle of a row, where there is no line to see; the lines between the rows are 9 and 18 away',
  'jack|pattern display': 'the same: the middle of a jack, whose ring is 11 away from it',
  'row|splitter bay': 'an edge and the middle of a row, where there is no line to see',
  'jack|splitter bay': 'an edge and the middle of a jack, whose ring is 11 away from it',
};

// ---- upright lines. rows from top to bottom; each thing: its name, and its lines
const X = (name, [x, , w], centre) => ({ name, l: centre === 'only' ? [['centre', x + w / 2]] : [['left', x], ['right', x + w]].concat(centre ? [['centre', x + w / 2]] : []) }), Y = (name, [, y, , h], centre) => ({ name, l: centre === 'only' ? [['centre', y + h / 2]] : [['top', y], ['bottom', y + h]].concat(centre ? [['centre', y + h / 2]] : []) });
const text = (name, xs, k = 'left') => ({ name, text: true, l: xs.map(x => [k, x]) }), P0 = L.inside(L.PATTERN)[0], O0 = L.inside(L.ROWS)[0], OE = end(L.inside(L.ROWS))[0];
const out = i => ring(L.OUTX, L.OUTY(i)), rows = [
  [...many(4, i => X('input with its display', [L.COL(i), 0, L.CW, 0])), ...many(4, i => X('input jack', ring(L.INX(i), L.MID), 'only')), X('recess', L.GROUP), ...many(3, i => X('clock jack', ring(L.CX(i), L.MID), 'only')), X('tempo display', L.TEMPO), text('what the tempo display says', [L.TEMPO[0] + IN]), text('what the tempo display says', [end(L.TEMPO)[0] - IN], 'right'), text('the letters A to D', many(4, i => L.INPUT(i)[0] + IN)), X('splitter display', L.WINDOW, true)],
  [X('pattern display', L.PATTERN), text('the columns of the pattern', L.C.map(c => P0 + c)), X('instruments display', L.ROWS), text('the end of what has been played', [O0 + PAST]), text('the names', [O0 + NAMES]), text('the numbers', [OE], 'right'), text('the numbers', [OE - L.NUMBER]), X('jack bay', L.BAY, true), X('jack', out(0), 'only'), X('splitter bay', L.BAY2, true), X('splitter jack', ring(L.X2, L.SPY(0)), 'only')],
  [...many(8, i => X('key jack', ring(L.KX(i), L.KJ), 'only')), X('IN', ring(L.X2, L.INY), 'only')],
  [...L.BEDS.map(b => X('key bed', b)), ...many(8, i => X('key', L.KEY(i), 'only'))]];
// ---- level lines. columns from left to right
const bar = (name, b) => Y(name, b, true), cols = [
  [bar('input display', L.INPUT(0)), Y('input jack', ring(0, L.MID), 'only'), Y('pattern display', L.PATTERN), Y('key jack', ring(0, L.KJ), 'only'), Y('key bed', L.BEDS[0])],
  [bar('recess', L.GROUP), bar('tempo display', L.TEMPO), Y('clock jack', ring(0, L.MID), 'only'), Y('instruments display', L.ROWS), ...many(NINST, i => ({ name: 'row', l: [['line', L.LINE(i)], ['centre', L.LINE(i) + 1 + (L.ROW - 1) / 2]] }))],
  [bar('tempo display', L.TEMPO), Y('jack bay', L.BAY), ...many(NINST, i => Y('jack', out(i), 'only'))],
  [bar('splitter display', L.WINDOW), Y('splitter bay', L.BAY2), ...many(8, i => Y('splitter jack', ring(0, L.SPY(i)), 'only')), Y('IN', ring(0, L.INY), 'only')]];

const used = new Set();
function walk(bands, neighbours, what) {
  const all = bands.map(b => b.flatMap(t => t.l.map(([k, v]) => ({ t: t.name, text: t.text, k, v, mid: (t.l.find(q => q[0] === 'centre') || [])[1] })))), own = l => l.partner || l.k === 'line' || ALONE[l.t + '|' + l.k];
  all.forEach((b, i) => { const near = neighbours(i).flatMap(j => all[j] || []); for (const a of b) { a.near = near; a.partner = near.find(c => eq(a.v, c.v) && (!a.text || c.text || !c.text)); } });
  for (const b of all) for (const a of b) { if (a.text || a.k === 'line') continue; n++; if (a.partner) { if (V) console.log('ok  ', what, a.t, a.k, r2(a.v), '=', a.partner.t, a.partner.k); continue; } const key = a.t + '|' + a.k; if (ALONE[key]) used.add(key); else fault('no partner:', what, a.t, a.k, r2(a.v)); }
  all.forEach((b, i) => { for (const a of b) for (const c of a.near) { const d = Math.abs(a.v - c.v); if (d < 1e-6 || d > 6 + 1e-6 || all.findIndex(q => q.includes(c)) < i) continue;
    if (a.mid !== undefined && c.mid !== undefined && eq(a.mid, c.mid)) continue;
    if ((a.text || c.text) && (a.k !== c.k || !(a.text && c.text))) continue; // what is written in a display is compared with what is written in the next, on the same side
    n++; if ((eq(d, G) || eq(d, IN)) && own(a) && own(c) && a.k !== 'centre' && c.k !== 'centre') continue; const key = [a.t, c.t].sort().join('|'); if (NEAR[key]) { used.add(key); continue; } fault('nearly:', what, a.t, a.k, r2(a.v), '/', c.t, c.k, r2(c.v), 'are', r2(d), 'apart'); } });
}
walk(rows, i => [[1, 3], [0, 2, 3], [1, 3], [2, 1, 0]][i], 'upright'); walk(cols, i => [[1, 2], [0, 2, 3], [1, 3, 0], [2, 1]][i], 'level');
for (const k of [...Object.keys(ALONE), ...Object.keys(NEAR)]) { n++; if (!used.has(k)) fault('a reason that nothing needs:', k); }

// ---- gaps
same('left margin', L.PATTERN[0], G); same('right margin', L.W1 - end(L.BAY)[0], G); same('the two halves are as wide', L.M1 - L.M0, L.B1 - L0); same('the groove is the middle', L.BLENDER.GROOVE[0] + L.GROOVE / 2, L.W1 / 2); same('and the name stands over it', L.TITLE[1], L.W1 / 2); same('head', L.TOP0, L.RAIL); for (const [w, b] of [['pattern', L.PATTERN], ['rows', L.ROWS], ['jacks', L.BAY], ['splitter', L.BAY2]]) same('starts on the line, ' + w, b[1], L.MAIN0); for (const [w, b] of [['keys', L.BEDS[0]], ['rows', L.ROWS], ['jacks', L.BAY]]) same('foot, ' + w, L.H - end(b)[1], L.RAIL);
same('logic to rows', L.ROWS[0] - L1, G); same('rows to jacks', L.BAY[0] - end(L.ROWS)[0], G); same('recess to tempo', L.TEMPO[0] - end(L.GROUP)[0], G); same('bar to displays', L.MAIN0 - L.TOP1, G); same('the splitter\'s margins', L.S0 - L.W1, L.W1 + L.W2 - L.S1);
// ---- four columns from top to bottom: the input's jack and display, a part of the pattern, two keys
same('they fill the pattern, left', L.COL(0), L.PATTERN[0]); same('and right', L.COL(3) + L.CW, end(L.PATTERN)[0]); const HEADS = [1, 4, 5, 6];
for (let i = 0; i < 4; i++) { const c = L.COL(i), b = L.BEDS[i]; if (i > 1) same('equal steps ' + i, c - L.COL(i - 1), L.COL(1) - L.COL(0)); same('the jack starts it ' + i, L.INX(i) - R, c); same('the display ends it ' + i, end(L.INPUT(i))[0], c + L.CW); same('the keys start with it ' + i, b[0], c); same('the keys end with it ' + i, end(b)[0], c + L.CW); same('its letter leads the pattern\'s column ' + i, L.INPUT(i)[0] + IN, P0 + L.C[HEADS[i]]); }
same('the recess starts with the instruments', L.GROUP[0], L.ROWS[0]); same('the tempo ends with the jacks', end(L.TEMPO)[0], end(L.BAY)[0]); for (const b of [L.GROUP, L.TEMPO, L.WINDOW]) { same('as high as A', b[1], L.INPUT(0)[1]); same('as high as A', b[3], L.INPUT(0)[3]); } ok('the keys at the foot are as high as the bar, within a pixel', Math.abs(L.BEDS[0][3] - L.INPUT(0)[3]) <= 1);
// ---- the screws: on the holes of the rails, in strips with nothing else in them
for (const [x, y] of L.SCREWS) { ok('a screw is beside its hole', (x - L.HP / 2) % L.HP === 0 && (y === L.HP / 2 || y === L.H - L.HP / 2)); ok('a screw is clear of the displays', L.RAIL - L.HP / 2 - 5.4 >= 3); } same('four screws on each panel', L.SCREWS.length, 8);
// ---- from a jack to what belongs to it: BY, everywhere; and at least twice that to the next
for (let i = 0; i < 4; i++) { same('jack to its display ' + i, L.INPUT(i)[0] - L.INX(i) - R, BY); if (i) ok('they read as pairs ' + i, L.INX(i) - R - end(L.INPUT(i - 1))[0] >= 2 * BY); }
for (const [s, x, y0, , , , , how] of L.PRINT) { if (how !== 'left') continue; n++; const y = y0 + CAP / 2, j = L.JACKS.filter(([a]) => a < x).sort((a, b) => Math.hypot(a[0] - x, a[1] - y) - Math.hypot(b[0] - x, b[1] - y))[0]; if (how !== 'left' || !eq(x - j[0] - R, BY) || !eq(y, j[1])) fault('word beside its jack', s, r2(x - j[0] - R), r2(y - j[1])); }
for (const [s, w, i] of [['CLK', L.WORD.CLK, 0], ['RUN', L.WORD.RUN, 1]]) ok(s + ' is nearer to its own jack than to the next', L.CX(i + 1) - R - (L.CX(i) + R + BY + w) >= 2 * BY); same('recess, left and right', L.CX(0) - R - L.GROUP[0], end(L.GROUP)[0] - (L.CX(2) + R + BY + L.WORD.RST)); same('recess, above and below', L.MID - R - L.GROUP[1], end(L.GROUP)[1] - L.MID - R); same('steps in the recess', L.CX(2) - L.CX(1), L.CX(1) - L.CX(0));
// ---- the logic centre: one block from the bar to the foot, with the groove in the middle of the gap before it
same('the groove has the same room on both sides', L.BLENDER.GROOVE[0] - L.M1, L0 - L.BLENDER.GROOVE[0] - L.BLENDER.GROOVE[2]); same('the groove starts with the displays', L.BLENDER.GROOVE[1], L.TOP0); same('and ends with them', end(L.BLENDER.GROOVE)[1], L.FOOT); ok('the groove leaves the panel whole', L.BLENDER.GROOVE[1] >= G && L.H - end(L.BLENDER.GROOVE)[1] >= G);
for (const [w, b] of [['its display', L.LOGIC], ['its jacks', L.LBAY]]) { same(w + ', left', b[0], L0); same(w + ', right', end(b)[0], L1); } for (let i = 0; i < 2; i++) { const s = L.SOURCE(i), a = L.INPUT(0); same('X and Y are as high as A ' + i, s[1], a[1]); same('X and Y are as high as A ' + i, s[3], a[3]); same('the jack starts its half ' + i, L.SOURCEX(i) - R, L.SIDE(i)); same('the display ends it ' + i, end(s)[0], L.SIDE(i) + L.HALF); same('jack to its display ' + i, s[0] - L.SOURCEX(i) - R, BY); same('the knob stands in the middle of its half ' + i, L.LX(i), L.SIDE(i) + L.HALF / 2); } same('two halves', L.SIDE(0), L0); same('two halves', L.SIDE(1) + L.HALF, L1); same('Y\'s input stands over the gates', L.SOURCEX(1), L.LJ(1)); ok('they read as pairs', L.SOURCEX(1) - R - end(L.SOURCE(0))[0] >= G); same('its jacks end at the foot', end(L.LBAY)[1], L.FOOT); same('its display to its jacks', L.LBAY[1] - end(L.LOGIC)[1], G);
same('its jacks stand in their bay as the outputs do', L.OUTY(8) - R - L.LBAY[1], L.OUTY(0) - R - L.BAY[1]); same('and from its left edge as the inputs from the panel\'s', L.LJ(0) - R - L0, G); for (let i = 0; i < 8; i++) { const [x, y] = L.LAMP(i >> 2, i % 4); same('a lamp level with its jack ' + i, y, L.OUTY(8 + i % 4)); same('as far from it ' + i, x - L.LJ(i >> 2), L.LAMP(0, 0)[0] - L.LJ(0)); ok('nearer to its own word than to the next jack ' + i, i > 3 || L.LJ(1) - R - x > BY); }
same('the dials stand in the middle, above and below', L.LY - L.TOP1, L.LOGIC[1] - L.LY); same('left and right', L.LX(0) - L0, L1 - L.LX(1)); ok('they don\'t touch', L.LX(1) - L.LX(0) >= 2 * L.NUM + CAP); for (const [s, x, y] of L.PRINT.filter(p => p[7] !== 'left' && p !== L.TITLE)) { const d = [0, 1].map(i => Math.hypot(x - L.LX(i), y + CAP / 2 - L.LY)); ok('a number on its dial ' + s, d.some(q => eq(q, L.NUM))); }
// ---- keys and their jacks, rows and jacks, the splitter
same('jacks to their keys', L.BEDS[0][1] - L.KJ - R, BY); ok('and well away from the display', L.KJ - R - end(L.PATTERN)[1] >= 2 * BY); same('the keys\' jacks are level with an output', L.KJ, L.OUTY(10));
for (let i = 0; i < 8; i++) { const k = L.KEY(i), b = L.BEDS[i >> 1]; same('jack over its key ' + i, L.KX(i), k[0] + k[2] / 2); same('keys, above and below ' + i, k[1] - b[1], end(b)[1] - end(k)[1]); if (i & 1) { same('keys, left and right ' + i, L.KEY(i - 1)[0] - b[0], end(b)[0] - end(k)[0]); same('as wide ' + i, k[2], L.KEY(i - 1)[2]); } }
for (let i = 0; i < NINST; i++) same('jack level with its row ' + i, L.OUTY(i), L.ROWS[1] + IN + L.PAD + 1 + i * L.ROW + (L.ROW - 1) / 2); same('jacks, above and below', L.OUTY(0) - R - L.BAY[1], end(L.BAY)[1] - L.OUTY(NINST - 1) - R);
same('the splitter starts with jack 0', L.SPY(0), L.OUTY(0)); same('and ends with B', L.INY, L.OUTY(11)); for (let i = 2; i < 8; i++) same('its steps ' + i, L.SPY(i) - L.SPY(i - 1), L.SPY(1) - L.SPY(0)); for (let i = 0; i < 8; i++) { const d = Math.min(...many(NINST, k => Math.abs(L.SPY(i) - L.OUTY(k)))); ok('level with a jack, or clearly not ' + i, d < 1e-6 || d > 6); } same('the splitter\'s bay, above and below', L.SPY(0) - R - L.BAY2[1], end(L.BAY2)[1] - L.SPY(7) - R);
// ---- the sixteen steps fill the main screen in whole pixels: over them the map and the heads, under them the line at the foot and nothing more
same('whole steps', L.STEP, Math.round(L.STEP)); same('sixteen of them', L.LAST - L.FIRST, 16 * L.STEP); ok('no strip left over at the foot', L.VIEWS[5].h - (L.SAYS + 7) <= IN); for (const c of L.C) same('whole columns', c, Math.round(c)); same('pattern, left and right', L.C[0], L.VIEWS[5].w - L.END);
L.VIEWS.forEach((v, i) => ['x', 'y', 'w', 'h'].forEach(k => same('whole pixels ' + i + k, v[k], Math.round(v[k])))); same('rows fill their display', L.VIEWS[6].h, 2 * L.PAD + 1 + NINST * L.ROW); ok('the picture covers every display', L.VIEWS.every(v => v.x >= 0 && v.y >= 0 && v.x + v.w <= L.SW && v.y + v.h <= L.SH));
for (const [x, y] of L.JACKS) ok('inside the panel', x - R >= 0 && y - R >= 0 && y + R <= L.H && x + R <= L.W1 + L.W2); L.JACKS.forEach((a, i) => L.JACKS.forEach((b, j) => { if (j > i) ok('jacks apart ' + i + ' ' + j, Math.hypot(a[0] - b[0], a[1] - b[1]) >= 2 * R + 3); }));
for (const [k, w] of [...Object.entries(ALONE), ...Object.entries(NEAR)]) console.log('why ', k + ':', w);
console.log(bad ? bad + ' of ' + n + ' off' : 'all ' + n + ' agree; ' + used.size + ' with a reason'); process.exit(bad ? 1 : 0);
