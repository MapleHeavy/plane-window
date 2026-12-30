// The phone app itself, run without a phone: node tests/live.test.js
// A pretend page, a pretend clock and pretend flight data. The drawing engine is the real one from public/live.
const fs = require('fs'), vm = require('vm'), A = require('assert'), at = (f) => `${__dirname}/../${f}`;
let T = Date.UTC(2026, 5, 10, 16), reply = [], down = false, asks = [];
const el = (id) => {
  const fn = () => {}, e = { id, dataset: {}, elements: [], width: 0, height: 0, textContent: '' };
  e.style = { setProperty: fn };
  e.classList = { add: fn, remove: fn, toggle: fn };
  e.getContext = () => ({ putImageData: fn });
  e.getBoundingClientRect = () => ({ left: 0, top: 0, width: 272, height: 528 });
  for (const k of ['append', 'addEventListener', 'showModal', 'close', 'querySelector']) e[k] = fn;
  return e;
};
const els = {}, $ = (i) => (els[i] ||= el(i));
class Clock extends Date { constructor(...a) { a.length ? super(...a) : super(T); } static now() { return T; } }
const json = (j, status = 200) => ({ ok: status === 200, status, json: async () => j });
const box = {
  console, Date: Clock, WebAssembly, URL, AbortSignal, Uint8Array, Uint8ClampedArray, DataView,
  performance: { now: () => T }, innerWidth: 390, innerHeight: 800, location: { search: '?test' }, localStorage: {}, navigator: { userAgent: '' },
  ImageData: class {}, matchMedia: () => ({ matches: false }), visualViewport: null, addEventListener() {}, requestAnimationFrame: (f) => { box.frame = f; }, setInterval() {}, clearTimeout() {},
  getComputedStyle: () => ({}), setTimeout: (f, ms) => { if (ms === 400) box.tick = f; else if (ms === 1500) setImmediate(f); }, LogEdit: () => ({}),
  document: { hidden: false, body: $('body'), getElementById: $, addEventListener() {}, querySelector: () => null },
  fetch: async (u) => {
    if (u.includes('.wasm')) return { ok: true, arrayBuffer: async () => fs.readFileSync(at('public' + u)) };
    asks.push(u);
    if (u.startsWith('/api/lol/')) return down ? json(null, 502) : json({ ac: u.includes('/point/') ? reply : [] });
    return json({}, 404);
  },
};
box.window = box;
box.localStorage['pwl.cfg'] = JSON.stringify({ place: '43.6426, -79.3871', refresh: 15, fav: 'HP-9921CMP', sleepOn: true, sleepFrom: '12:00', sleepTo: '12:00' });
box.localStorage['pwl.log'] = JSON.stringify([[20260101, 'HP-9921CMP', 'YYZ', 'PTY', 'B39M', 320, 'CM473']]);
const idle = async () => { for (let i = 0; i < 40; i++) await new Promise((r) => setImmediate(r)); };
const run = async (s) => { for (let i = 0; i < s; i += 5) { T += 5000; const f = box.tick; box.tick = null; f?.(); box.frame?.(T); await idle(); } };
const plane = (hex, cs, r, t, lat) => ({ hex, flight: cs, r, t, alt_baro: 9000, gs: 300, track: 90, lat, lon: -79.3871 });
(async () => {
  vm.createContext(box);
  vm.runInContext(fs.readFileSync(at('web/book.js'), 'utf8') + ';globalThis.Book = Book', box);
  vm.runInContext(fs.readFileSync(at('web/live.js'), 'utf8'), box);
  for (let i = 0; !box.__pw; i++) { A.ok(i < 500, 'the app starts'); await new Promise((r) => setTimeout(r, 20)); }
  const P = box.__pw;
  reply = [plane('a1', 'WJA100', 'C-SAMP', 'B738', 43.7), plane('a2', 'ACA100', 'C-SAMQ', 'B738', 43.66)];
  $('a').onpointerdown({ currentTarget: $('a'), clientX: 9, clientY: 200, pointerId: 1 });
  $('a').onpointerup({ currentTarget: $('a'), pointerId: 1 });
  await run(20);
  A.equal(P.sky.cur?.hex, 'a2', 'the closest plane gets the window');
  asks = []; await run(3600);
  const n = asks.filter((u) => u.includes('/point/')).length;
  A.ok(n > 95 && n <= 120, `looks about every 30 seconds, even if 15 was saved before: ${n} an hour`);
  reply = [...reply, plane('a3', 'CMP472', 'HP-9921CMP', 'B39M', 43.75)]; await run(40);
  A.equal(P.sky.cur.hex, 'a3', 'your favourite jumps the queue, long tail and all');
  A.equal(P.sky.cur.times, 1, 'and it knows you flew on it');
  A.equal(P.fav.reg, 'HP-9921CMP'); A.ok(P.fav.seen && P.fav.air && P.fav.type === 'B39M', 'and where it is');
  down = true; await run(60);
  A.ok(P.sky.cur, 'a missed answer or two changes nothing');
  await run(150);
  A.ok(!P.sky.cur && !P.sky.p.length, 'after two and a half minutes those planes are gone');
  down = false; await run(400);
  A.equal(P.sky.cur?.hex, 'a3', 'and they come back');
  A.ok(!P.dark && P.sh === 'up', 'the same sleep time twice means it never sleeps');
  console.log('live ok'); process.exit(0);
})().catch((e) => { console.error(e); process.exit(1); });
