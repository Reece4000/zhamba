// Writes src/antioch/ui/Layout.hpp and Font.hpp from layout.js and ../font.js: node art/antioch/code.js
// Both are kept in the repository, so that building the plugin needs no node.
const fs = require('fs'), path = require('path'), L = require('./layout.js'), { BIG_SRC, SMALL_SRC } = require('../font.js'), out = path.join(__dirname, '../../src/antioch/ui/');
const n = v => { const s = String(+(+v).toFixed(4)); return s; }, f = v => { const s = n(v); return (s.includes('.') ? s : s + '.') + 'f'; };
const rect = r => `{${r.map(f).join(', ')}}`, point = p => `{${p.slice(0, 2).map(f).join(', ')}}`, list = (t, name, l, g) => `const ${t} ${name}[${l.length}] = {${l.map(g).join(', ')}};`;
const ints = o => Object.entries(o).map(([k, v]) => { if (!Number.isInteger(v)) throw Error(k + ' is not a whole number: ' + v); return `${k} = ${v}`; }).join(', '), many = (k, g) => Array.from({ length: k }, (_, i) => g(i));
fs.writeFileSync(out + 'Layout.hpp', `// Written by art/antioch/code.js from art/antioch/layout.js. Don't change it here.
#pragma once

namespace antioch {
namespace layout {

struct Rect {
	float x, y, w, h;
};
struct Point {
	float x, y;
};

// Rack's pixels: 15 to an HP, 380 high.
enum { ${ints({ kWidth: L.W, kHeight: L.H })} };
const float kJack = ${f(L.R)}; // the radius of a jack's ring
const float kKnob = ${f(L.KNOB)}, kRing = ${f(L.RING)}, kOpen = ${f(L.OPEN / 180)}; // a knob; the circle of lamps round it; how far they go to either side from the top, in half turns
enum { kControls = ${L.CONTROLS.length}, kEntries = ${L.INPUTS.length}, kKeyCount = ${L.N}, kLights = ${L.LIGHTS} }; // kLights: the lamps round a knob
// in the order of the module's parameters
const char* const kNames[kControls] = {${L.CONTROLS.map(s => `"${s}"`).join(', ')}};
${list('Point', 'kDials', L.PLACES, p => point(p.dial))}
${list('Point', 'kControlJacks', L.PLACES, p => point(p.jack))}
${list('Point', 'kInputs', L.ENTRY, e => point(e.jack))} // ${L.INPUTS.join(', ')}
${list('Point', 'kOutputs', L.EXIT, point)} // ${L.OUTPUTS.join(', ')}
${list('Rect', 'kKeys', many(L.N, L.KEY), rect)} // LOAD, PLAY, forward, reverse, ping-pong, LOOP, SLICE, 1-SHOT, LEGATO
const Rect kBed = ${rect(L.BED)};
${list('Point', 'kLamps', L.BLENDER.LAMPS, point)} // on the keys from forward on

// The displays, and in them the pixels that the plugin draws, one to one of Rack's. They are all in one picture, SW to SH.
const float kInside = ${f(L.IN)};
const Rect kWave = ${rect(L.WAVE)};
${list('Rect', 'kInputDisplays', L.ENTRY, e => rect(e.display))}
${list('Rect', 'kControlDisplays', L.PLACES, p => rect(p.display))}
enum { ${ints({ SX: L.M0, SY: L.TOP0, SW: L.M1 - L.M0, SH: L.FOOT - L.TOP0 })} };
enum { ${ints({ WAVE_X: L.inside(L.WAVE)[0], WAVE_Y: L.inside(L.WAVE)[1], WAVE_W: L.inside(L.WAVE)[2], WAVE_H: L.inside(L.WAVE)[3] })} };

} // namespace layout
} // namespace antioch
`);

// a letter is its width and its rows from the top, the leftmost pixel in the highest of eight bits
const CODE = { '←': 1, '→': 2, '↑': 3, '↓': 4, '±': 5 }, code = c => CODE[c] || c.charCodeAt(0);
const table = (name, src, h, w8) => { const all = Array(128).fill(null); for (const c in src) { if (code(c) > 127) continue; const r = src[c].split('/').slice(0, h), w = Math.max(...r.map(s => s.length)); all[code(c)] = `{${w}, {${r.map(s => '0x' + [...s.padEnd(8, '.')].reduce((a, q) => a * 2 + (q === '#'), 0).toString(16).padStart(2, '0')).join(', ')}}}, // ${c === '\\' ? 'backslash' : c}`; }
  return `const Glyph ${name}[128] = {\n${all.map(g => '\t' + (g || '{0, {}},')).join('\n')}\n};\n`; };
fs.writeFileSync(out + 'Font.hpp', `// Written by art/antioch/code.js from art/font.js. Don't change it here.
// The two pixel typefaces of Zhamba. Characters 1 to 4 are the arrows, 5 is plus-minus.
#pragma once
#include <cstdint>

namespace antioch {

struct Glyph {
	uint8_t w;
	uint8_t rows[9]; // the leftmost pixel in the highest bit
};
${table('kBig', BIG_SRC, 9)}
${table('kSmall', SMALL_SRC, 7)}
} // namespace antioch
`);
console.log('src/antioch/ui/Layout.hpp, src/antioch/ui/Font.hpp');
