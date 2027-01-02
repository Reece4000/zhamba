// Does everything stand on its line? node art/check.js
const L = require('./layout.js'), bad = [], near = (a, b) => Math.abs(a - b) < 1e-6, same = (what, l) => { if (!l.every(v => near(v, l[0]))) bad.push(`${what}: ${l.map(v => +v.toFixed(3)).join(', ')}`); };
const { R, BY, G, W, H, N, PLACES, ENTRY } = L, end = r => r[1] + r[3], right = r => r[0] + r[2], mid = r => r[1] + r[3] / 2;
same('the sections', [L.TOP0, H - L.FOOT, L.RAIL]);
same('the margins', [G, L.WAVE[0], W - right(L.WAVE), L.BED[0], W - right(L.BED), L.COLUMN(0), W - L.COLUMN(2) - L.CW, W - right(L.BAY)]);
same('the gaps between the rows', [G, L.BED[1] - end(L.WAVE), L.ROW(0) - end(L.BED), ...[1, 2, 3, 4, 5].map(r => L.ROW(r) - L.ROW(r - 1) - L.LINE)]);
same('the last row ends at the rail', [L.FOOT, end(L.BAY), ...PLACES.filter(p => p.r === 5).map(p => end(p.display))]);
same('the keys fill their bed', [L.KEY(0)[0] - L.BED[0], right(L.BED) - right(L.KEY(N - 1)), 2]);
for (const [x, y] of L.SCREWS) if (x % L.HP !== 7.5 || (y !== 7.5 && y !== H - 7.5)) bad.push(`a screw is beside its hole: ${x}, ${y}`);
for (const c of [0, 1, 2]) {
  const x = L.COLUMN(c), l = PLACES.filter(p => p.c === c), e = ENTRY.filter(q => q.jack[0] >= x && right(q.display) <= x + L.CW + 1e-6);
  same(`column ${c + 1}, left`, [x, e[0].jack[0] - R, ...l.map(p => p.jack[0] - R)]);
  same(`column ${c + 1}, knobs`, l.map(p => p.dial[0]));
  same(`column ${c + 1}, displays`, l.map(p => p.display[0]));
  same(`column ${c + 1}, right`, [x + L.CW, right(e[e.length - 1].display), ...l.map(p => right(p.display))]);
}
same('the small inputs', ENTRY.slice(0, 4).map(e => e.display[2]));
same('from a jack to its display', [BY, ...ENTRY.map(e => e.display[0] - e.jack[0] - R)]);
for (const u of [...ENTRY, ...PLACES]) same('a unit is level', [u.jack[1], mid(u.display), (u.dial || u.jack)[1]]);
for (const p of PLACES) { // the lamps are as far from the jack as from the display, and a unit is nearer to itself than to the next one
  const wide = L.RING + 1.75, a = p.dial[0] - wide - p.jack[0] - R, b = p.display[0] - p.dial[0] - wide;
  if (Math.abs(a - b) > .6 || a < 4) bad.push(`a knob isn't between its jack and its display: ${a}, ${b}`);
}
if (L.CG < 1.5 * BY || L.ENTRY[1].jack[0] - R - right(ENTRY[0].display) < 1.5 * BY) bad.push('a unit is as near to the next one as its own parts are');
if (L.CONTROLS.length !== 14 || new Set(L.COLUMNS.flat()).size !== 14 || L.COLUMNS.flat().some(s => !L.CONTROLS.includes(s))) bad.push('there are not fourteen controls');
for (const d of L.DISPLAYS) if (L.inside(d).some(v => v % 1)) bad.push(`a display is not in whole pixels: ${d}`);
if (bad.length) { console.error(bad.join('\n')); process.exit(1); }
console.log(`everything stands on its line; ${L.DISPLAYS.length} displays, ${L.JACKS.length} jacks`);
