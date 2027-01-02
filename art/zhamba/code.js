// Writes src/zhamba/ui/Layout.hpp and Font.hpp from layout.js and ../font.js: node art/zhamba/code.js
// Both are kept in the repository, so that building the plugin needs no node.
const fs = require('fs'), path = require('path'), L = require('./layout.js'), { BIG_SRC, SMALL_SRC } = require('../font.js'), out = path.join(__dirname, '../../src/zhamba/ui/');
const n = v => { const s = String(+(+v).toFixed(4)); return s; }, f = v => { const s = n(v); return (s.includes('.') ? s : s + '.') + 'f'; };
const rect = r => `{${r.map(f).join(', ')}}`, point = p => `{${p.slice(0, 2).map(f).join(', ')}}`, list = (t, name, l, g) => `const ${t} ${name}[${l.length}] = {${l.map(g).join(', ')}};`;
const ints = o => Object.entries(o).map(([k, v]) => { if (!Number.isInteger(v)) throw Error(k + ' is not a whole number: ' + v); return `${k} = ${v}`; }).join(', '), many = (k, g) => Array.from({ length: k }, (_, i) => g(i));
const ENGINE = { L: 'KEY_LEFT', D: 'KEY_DOWN', U: 'KEY_UP', R: 'KEY_RIGHT', S: 'KEY_SHIFT', O: 'KEY_OPTION', E: 'KEY_EDIT', P: 'KEY_PLAY' }, split = p => [p[0] - L.W1, p[1]];
fs.writeFileSync(out + 'Layout.hpp', `// Written by art/zhamba/code.js from art/zhamba/layout.js. Don't change it here.
#pragma once
#include "../engine/Editor.hpp"

namespace zhamba {
namespace layout {

struct Rect {
	float x, y, w, h;
};
struct Point {
	float x, y;
};
struct Area { // a display's part of the picture that covers them all
	int x, y, w, h;
};

// ---- The panels, in Rack's pixels: 15 to an HP, 380 high. The splitter's places count from its own left edge.
enum { ${ints({ kWidth: L.W1, kSplitWidth: L.W2, kHeight: L.H })} };
const float kJack = ${f(L.R)}; // the radius of a jack's ring
${list('Point', 'kInputs', many(4, i => [L.INX(i), L.MID]), point)}
${list('Point', 'kSourceJacks', many(2, i => [L.SOURCEX(i), L.MID]), point)} // X and Y
${list('Point', 'kTransport', many(3, i => [L.CX(i), L.MID]), point)} // clock, run, reset
${list('Key', 'kKeyOrder', L.KEYS, ([k]) => ENGINE[k])} // from left to right
${list('Rect', 'kKeyCaps', many(8, L.KEY), rect)}
${list('Point', 'kKeyJacks', many(8, i => [L.KX(i), L.KJ]), point)}
const Rect kKeysArea = ${rect([L.M0, L.BED0, L.M1 - L.M0, L.FOOT - L.BED0])};
${list('Point', 'kOutputs', many(L.NINST, i => [L.OUTX, L.OUTY(i)]), point)}
const Point kSplitIn = ${point(split([L.X2, L.INY]))};
${list('Point', 'kSplitOut', many(8, i => split([L.X2, L.SPY(i)])), point)}
constexpr Rect kSplitWindow = ${rect([...split(L.WINDOW), L.WINDOW[2], L.WINDOW[3]])};
// ---- The logic centre: the two knobs, a lamp for each place on their dials and one beside each jack, and the jacks: the voltages, then the gates.
${list('Point', 'kKnobs', many(2, i => [L.LX(i), L.LY]), point)}
const float kKnob = 16.2f, kLampRing = ${f(L.LED)}, kDial = ${f(L.NUM + 4)}; // the radius of a knob, of the lamps around it, and of all of a dial
${list('Point', 'kLamps', L.BLENDER.LAMPS, point)}
${list('Point', 'kResultJacks', many(8, i => [L.LJ(i >> 2), L.OUTY(8 + i % 4)]), point)}
constexpr float kInside = ${f(L.IN)}; // the dark margin inside a display

// ---- The displays: A to D, the tempo, the pattern, the instruments, and those of the logic centre: what X is, what Y is, and what comes of them.
enum { DISPLAY_TEMPO = 4, DISPLAY_PATTERN, DISPLAY_ROWS, DISPLAY_X, DISPLAY_Y, DISPLAY_LOGIC, kDisplays };
${list('Rect', 'kDisplay', L.DISPLAYS, rect)}
enum { ${ints({ SX: L.SX, SY: L.SY, SW: L.SW, SH: L.SH })} }; // the picture that covers them all
${list('Area', 'kViews', L.VIEWS, v => `{${[v.x, v.y, v.w, v.h].map(n).join(', ')}}`)}

// ---- Inside the pattern and the instruments' rows.
enum { ${ints({ BAND: L.BAND, HEAD: L.HEAD, STEP: L.STEP, UP: L.UP, FIRST: L.FIRST, LAST: L.LAST, SAYS: L.SAYS, END: L.END, PLAYS: L.PLAYS, HOLDS: L.HOLDS })} };
enum { ${ints(Object.fromEntries(['CX', 'C1', 'C2', 'C3', 'K1', 'K2', 'K3'].map((k, i) => [k, L.C[i]])))} };
enum { ${ints({ ROW: L.ROW, PAD: L.PAD, PAST: L.PAST, NAMES: L.NAMES })} };

} // namespace layout
} // namespace zhamba
`);

// a letter is its width and its rows from the top, the leftmost pixel in the highest of eight bits
const CODE = { '←': 1, '→': 2, '↑': 3, '↓': 4, '±': 5 }, code = c => CODE[c] || c.charCodeAt(0);
const table = (name, src, h, w8) => { const all = Array(128).fill(null); for (const c in src) { if (code(c) > 127) continue; const r = src[c].split('/').slice(0, h), w = Math.max(...r.map(s => s.length)); all[code(c)] = `{${w}, {${r.map(s => '0x' + [...s.padEnd(8, '.')].reduce((a, q) => a * 2 + (q === '#'), 0).toString(16).padStart(2, '0')).join(', ')}}}, // ${c === '\\' ? 'backslash' : c}`; }
  return `const Glyph ${name}[128] = {\n${all.map(g => '\t' + (g || '{0, {}},')).join('\n')}\n};\n`; };
fs.writeFileSync(out + 'Font.hpp', `// Written by art/zhamba/code.js from art/font.js. Don't change it here.
// Two pixel typefaces drawn for Zhamba. Characters 1 to 5 are the arrows and plus-minus of Editor.hpp.
#pragma once
#include <cstdint>

namespace zhamba {

struct Glyph {
	uint8_t w;
	uint8_t rows[9]; // the leftmost pixel in the highest bit
};
${table('kBig', BIG_SRC, 9)}
${table('kSmall', SMALL_SRC, 7)}
} // namespace zhamba
`);
console.log('src/zhamba/ui/Layout.hpp, src/zhamba/ui/Font.hpp');
