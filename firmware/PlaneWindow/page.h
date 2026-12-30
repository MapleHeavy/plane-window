// The settings page the screen serves at http://planewindow.local. Made by mkpage.py from page.html, book.js, fun.js and logedit.js.
#pragma once
static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Plane window</title><style>
:root{color-scheme:light dark;--w:light-dark(#d3d5d6,#23272e);--i:light-dark(#1b1f25,#eceef0);--k:light-dark(#e9eaea,#323841);--e:light-dark(#b3b7ba,#454c57);--m:light-dark(#4b525b,#a9b0b9)}
*{box-sizing:border-box;min-width:0}body{margin:0;background:var(--w);color:var(--i);font:16px/1.5 system-ui,sans-serif}main{max-width:560px;margin:auto;padding:16px 16px 60px}
h1{font-size:28px;line-height:1.1;margin:8px 0 4px}h2{font-size:19px;margin:0 0 10px}p{margin:0 0 10px}.m{color:var(--m);font-size:14px}
section{background:var(--k);border-radius:10px;padding:16px;margin:14px 0}label{display:block;margin:0 0 12px}label span{display:block;font-size:14px;color:var(--m)}
input,select,button,textarea{font:inherit;color:inherit;min-height:44px;border:1px solid var(--e);border-radius:6px;background:var(--w);padding:0 10px;width:100%}textarea{padding:10px;height:90px}
input[type=date],input[type=time]{-webkit-appearance:none;appearance:none;display:block;max-width:100%;line-height:42px}input[type=checkbox]{width:22px;min-height:22px;margin-right:10px;vertical-align:-5px}.r{display:flex;gap:10px;flex-wrap:wrap}.r>*{flex:1 1 120px}button{background:#f2c230;border-color:#f2c230;color:#1b1f25;font-weight:600;cursor:pointer}
button.q{background:var(--w);border-color:var(--e);color:var(--i);font-weight:400}#t{position:fixed;left:16px;right:16px;bottom:16px;max-width:528px;margin:auto;background:var(--i);color:var(--w);padding:12px 16px;border-radius:8px;opacity:0;transition:opacity .2s;pointer-events:none}#t.on{opacity:1}
[hidden]{display:none!important}h3{font-size:17px}#ask{font-weight:600}#askb{margin-bottom:14px}:focus-visible{outline:3px solid #f2c230;outline-offset:2px}</style></head><body><main>
<h1>Plane window</h1><p class="m" id="now">Loading...</p>
<section><h2>Show now</h2><div class="r" id="md"></div><div class="r" style="margin-top:10px"><button class="q" data-c="sleep">Sleep</button><button class="q" data-c="wake">Wake</button></div></section>
<form id="f">
<section><h2>Where you are</h2><label><span>City, or exact spot pasted from Google Maps (43.6426, -79.3871)</span><input name="place" maxlength="39" placeholder="Toronto"></label><p class="m" id="loc"></p>
<div class="r"><label><span>Counts as overhead within</span><select name="radiusKm"><option value="5">5 km</option><option value="10">10 km</option><option value="15">15 km</option><option value="25">25 km</option><option value="40">40 km</option></select></label><label><span>Look for planes every</span><select name="refresh"><option value="8">8 seconds</option><option value="12">12 seconds</option><option value="20">20 seconds</option><option value="60">1 minute</option></select></label></div></section>
<section><h2>Your next flight</h2><div class="r"><label><span>Flight number</span><input name="tripFlight" maxlength="8" placeholder="AC880"></label><label><span>Date</span><input id="td" type="date"></label><label><span>Time, if you know it</span><input id="tt" type="time"></label></div><p class="m">Without a time it counts days. The rest fills itself in from the flight number.</p>
<div class="r"><label><span>From</span><input name="tripFrom" maxlength="3" placeholder="YYZ"></label><label><span>To</span><input name="tripTo" maxlength="3" placeholder="CDG"></label><label><span>City</span><input name="tripCity" maxlength="14" placeholder="Paris"></label></div><label><input type="checkbox" name="tripTrack">On the day, follow it live, and write it in your logbook when it lands</label><p class="m" id="tr"></p></section>
<section><h2>Track someone's flight</h2><div class="r"><label><span>Who's on it</span><input name="trackWho" maxlength="14" placeholder="Mom"></label><label><span>Flight or tail number</span><input name="trackFlight" maxlength="9" placeholder="AC849"></label></div><div class="r"><label><span>Date, if it isn't today</span><input id="kd" type="date"></label><label><span>Leaves at, if you know it</span><input id="kt" type="time"></label></div><p class="m">Shows how far is left and about when it lands. Over the ocean it goes by the last place anyone saw it. Clears itself after landing.</p><p class="m" id="tk"></p></section>
<section><h2>Your favourite plane</h2><label><span>Tail number</span><input name="fav" maxlength="10" placeholder="C-FIVS"></label><p class="m">One plane, found wherever it is in the world. The board speaks up when it takes off, when it lands and when it flies over you. The rest of the time it's a swipe past tracking.</p><p class="m" id="fv"></p></section>
<section><h2>Airport weather</h2><label><span>Airport code, or leave it empty for the closest one</span><input name="wxAirport" maxlength="4" placeholder="CYYZ"></label><p class="m" id="ap"></p><label><input type="checkbox" name="pilot">Talk like a pilot</label><p class="m">Raw airport reports, flight levels, Mach numbers, nautical miles, and what controllers call each airline.</p></section>
<section><h2>Your sign</h2><div class="r"><label><span>Big letters, 7</span><input name="big" maxlength="7"></label><label><span>Small letters, 14</span><input name="line" maxlength="14"></label></div><label><span>When there's nothing overhead, show</span><select name="quiet"><option value="0">The clock</option><option value="1">Your sign</option></select></label></section>
<section><h2>Sleep and brightness</h2><label><input type="checkbox" name="sleepOn">Turn off overnight</label><div class="r"><label><span>Off at</span><input type="time" name="sleepFrom"></label><label><span>On at</span><input type="time" name="sleepTo"></label></div><label><span>A tap wakes it for</span><select name="wakeMin"><option value="1">1 minute</option><option value="2">2 minutes</option><option value="5">5 minutes</option><option value="15">15 minutes</option></select></label>
<label><span>Shade colour, to match your case</span><select name="shade"><option value="0">Light grey</option><option value="1">Ivory white</option><option value="2">Ash grey</option><option value="3">Charcoal</option></select></label>
<label><span>Brightness by day</span><input type="range" min="20" max="255" name="bright"></label><label><span>Brightness after dark</span><input type="range" min="5" max="255" name="nightBright"></label></section>
<section><h2>Special planes</h2><label><input type="checkbox" name="alerts">Emergencies, rare and famous planes, new types and ones you've flown on jump the queue, and the screen blinks when one is close enough to see</label></section>
<section><h2>If it's sideways</h2><label><input type="checkbox" name="flip">Picture is upside down</label><label><input type="checkbox" name="touchFlip">Taps land on the wrong end</label><label><span>Picture sits off to one side: <b id="nv">0</b></span><input type="range" min="-16" max="16" step="1" name="nudge" oninput="nv.textContent=this.value"></label><p class="m">Slide it, press Save and look at the screen. Stop when the window has the same gap on both sides.</p></section>
<button>Save</button></form>
<section><h2>Your logbook</h2><p id="ask" hidden></p><div class="r" id="askb" hidden><button id="ay" type="button">Add it</button><button class="q" id="an" type="button">No</button></div><div id="ed"></div><button class="q" id="clr" type="button">Erase my flights</button></section>
<section><h2>Lock this page</h2><label><span>Password</span><input id="pw" type="password" maxlength="23" autocomplete="new-password"></label><p class="m" id="lk"></p><div class="r"><button id="pwy" type="button">Lock it</button><button class="q" id="pwn" type="button" hidden>Take the lock off</button></div></section>
<section><h2>Wi-Fi</h2><p class="m" id="wf"></p><button class="q" data-c="wifi">Change Wi-Fi network</button></section>
<p class="m">Flight data: adsb.fi and adsb.lol. Routes: adsbdb.com. Weather: open-meteo.com. Airport reports: aviationweather.gov. All free for personal use.</p></main><div id="t" role="status"></div>
<script>const Book = (() => {
const up = (s) => String(s ?? '').toUpperCase(),
code = (s, n) =>
up(s)
.replace(/[^A-Z0-9-]/g, '')
.replace(/^-+/, '')
.slice(0, n),
int = (v, lo, hi) => {
v = Math.round(+v);
return v >= lo && v <= hi ? v : 0;
};
const number = (s) => {
const m = /^([A-Z]{3}|[A-Z0-9]{2})0*(\d{1,4}[A-Z]?)$/.exec(up(s).replace(/[^A-Z0-9]/g, ''));
return m ? (m[1] + m[2]).slice(0, 7) : code(s, 7).replace(/-/g, '');
}; // "ac 0615" is AC615
const day = (d) => {
d = Math.round(+d);
const m = ((d / 100) | 0) % 100,
t = d % 100,
x = new Date(Date.UTC((d / 1e4) | 0, m - 1, t));
return d >= 19300101 && d <= 21001231 && x.getUTCMonth() === m - 1 && x.getUTCDate() === t ? d : 0;
};
const port = (s) => {
s = up(s).replace(/[^A-Z]/g, '');
return s.length === 3 ? s : '';
},
kind = (s) => code(s, 4).replace(/-/g, '');
const flight = (r) => {
const d = Array.isArray(r) ? day(r[0]) : 0;
return d
? [d, code(r[1], 10), port(r[2]), port(r[3]), kind(r[4]), int(r[5], 0, 1500), number(r[6])]
: null;
};
const plane = (p) => {
if (!Array.isArray(p)) return null;
const r = code(p[0], 10),
n = int(p[2], 1, 65535),
a = int(p[3], 1, 4e9),
b = int(p[4], 1, 4e9);
return r && n && a && b ? [r, kind(p[1]), n, Math.min(a, b), Math.max(a, b), p[5] ? 1 : 0] : null;
};
const type = (k) => {
if (!Array.isArray(k)) return null;
const t = kind(k[0]),
a = int(k[3], 1, 4e9);
return t && a ? [t, code(k[1], 10), int(k[2], 1, 65535) || 1, a, k[4] ? 1 : 0] : null;
};
const tidy = (L) =>
(L || [])
.map(flight)
.filter(Boolean)
.map((r, i) => [r, i])
.sort((a, b) => a[0][0] - b[0][0] || a[1] - b[1])
.map((x) => x[0]);
const same = (a, b) => {
if (a[0] !== b[0]) return false;
const off = (i) => a[i] && b[i] && a[i] !== b[i],
on = (i) => a[i] && a[i] === b[i];
if (off(2) || off(3)) return false;
const dig = (s) => (/\d+/.exec((s || '').slice(2)) || [''])[0];
if (a[6] && b[6]) return (dig(a[6]) === dig(b[6]) && a[6][0] === b[6][0]) || !!(on(1) && on(2) && on(3));
return !!(on(2) && on(3)) && !off(1);
};
const merge = (mine, more) => {
const L = mine.map((r) => [...r]),
took = new Set();
let added = 0,
filled = 0,
had = 0;
for (const n of more) {
const i = L.findIndex((r, i) => i < mine.length && !took.has(i) && same(r, n));
if (i < 0) {
L.push(n);
added++;
continue;
}
took.add(i);
let f = 0;
for (let k = 1; k < 7; k++)
if (!L[i][k] && n[k]) {
L[i][k] = n[k];
f = 1;
}
f ? filled++ : had++;
}
return { log: tidy(L), added, filled, had };
};
const mergePlanes = (a, b) => {
const M = new Map(a.map((p) => [p[0], [...p]]));
for (const p of b) {
const q = M.get(p[0]);
if (!q) M.set(p[0], [...p]);
else {
q[1] ||= p[1];
q[2] = Math.max(q[2], p[2]);
q[3] = Math.min(q[3], p[3]);
q[4] = Math.max(q[4], p[4]);
q[5] ||= p[5];
}
}
return [...M.values()];
};
const mergeKinds = (a, b, planes) => {
const M = new Map(a.map((k) => [k[0], [...k]]));
for (const k of b) {
const q = M.get(k[0]);
if (!q) M.set(k[0], [...k]);
else {
if (k[3] < q[3]) {
q[3] = k[3];
q[1] = k[1];
}
q[2] = Math.max(q[2], k[2]);
q[4] ||= k[4];
}
}
const n = {};
for (const p of planes || []) if (p[1]) n[p[1]] = (n[p[1]] || 0) + 1;
for (const q of M.values()) q[2] = Math.max(q[2], n[q[0]] || 0);
return [...M.values()].sort((x, y) => x[3] - y[3]);
};
const retype = (planes, kinds, real) => {
const P = planes.map((p) => [...p]),
K = kinds.map((k) => [...k]),
moved = [];
for (const p of P) {
const t = p[1] && real(p[0], p[1]);
if (t && t !== p[1]) {
moved.push([p, p[1]]);
p[1] = t;
}
}
for (const [p, was] of moved) {
const i = K.findIndex((k) => k[0] === was),
q = K.find((k) => k[0] === p[1]);
if (i >= 0) {
const k = K[i],
next = P.filter((x) => x[1] === was).sort((a, b) => a[3] - b[3])[0];
k[2]--;
if (k[2] < 1 || (k[1] === p[0] && !next)) K.splice(i, 1);
else if (k[1] === p[0]) {
k[1] = next[0];
k[3] = next[3];
}
}
if (!q) K.push([p[1], p[0], 1, p[3], p[5]]);
else {
q[2]++;
if (p[3] < q[3]) {
q[1] = p[0];
q[3] = p[3];
}
}
}
return { planes: P, kinds: moved.length ? K.sort((a, b) => a[3] - b[3]) : K, changed: moved.length };
};
const order = (A, key, down) =>
A.map((v, i) => [key(v, i), i, v])
.sort((a, b) => {
const x = a[0],
y = b[0],
e = (v) => v === '' || v == null || v === 0;
if (e(x) !== e(y)) return e(x) ? 1 : -1;
const c = typeof x === 'number' && typeof y === 'number' ? x - y : x < y ? -1 : x > y ? 1 : 0;
return (down ? -c : c) || b[1] - a[1];
})
.map((x) => x[2]);
const cells = (t) => {
const o = [];
let r = [],
c = '',
q = 0;
t = t.replace(/^\uFEFF/, '');
const sep =
(t.split('\n')[0].match(/;/g) || []).length > (t.split('\n')[0].match(/,/g) || []).length ? ';' : ',';
for (let i = 0; i < t.length; i++) {
const h = t[i];
if (q) {
if (h === '"') {
if (t[i + 1] === '"') {
c += '"';
i++;
} else q = 0;
} else c += h;
} else if (h === '"') q = 1;
else if (h === sep) {
r.push(c);
c = '';
} else if (h === '\n') {
r.push(c);
o.push(r);
r = [];
c = '';
} else if (h !== '\r') c += h;
}
if (c || r.length) {
r.push(c);
o.push(r);
}
return o;
};
const fromCsv = (text) => {
const T = cells(text),
H = (T[0] || []).map((x) => x.trim().toLowerCase()),
I = (...n) => {
for (const k of n) {
const i = H.findIndex((h) => h.startsWith(k));
if (i >= 0) return i;
}
return -1;
},
d = I('date'),
a = I('from', 'origin'),
b = I('to', 'dest');
if (d < 0 || a < 0 || b < 0) return null;
const t = I('dep'),
g = I('registration', 'tail'),
u = I('duration', 'hours', 'time'),
k = H.indexOf('aircraft') >= 0 ? H.indexOf('aircraft') : I('type'),
n = I('flight'),
ap = (s) => (/\(([A-Z]{3})\b/.exec(s || '') || /\b([A-Z]{3})\b/.exec(up(s)) || [, ''])[1];
const end = +new Date(Date.now() + 864e5).toISOString().slice(0, 10).replace(/-/g, ''),
long = (s) => {
s = (s || '').trim();
const m = /^(\d+):(\d\d)/.exec(s);
return m
? m[1] * 60 + +m[2]
: /^\d+([.,]\d+)?$/.test(s)
? Math.round(parseFloat(s.replace(',', '.')) * 60)
: 0;
};
return T.slice(1)
.filter((r) => /^\s*\d{4}-\d\d-\d\d/.test(r[d] || ''))
.map((r) => [
r[d].trim().slice(0, 10) + (r[t] || ''),
flight([
r[d].trim().slice(0, 10).replace(/-/g, ''),
r[g],
ap(r[a]),
ap(r[b]),
(/\(([A-Z0-9]{2,4})\)/.exec(r[k] || '') ||
/^([A-Z][A-Z0-9]{2,3})$/.exec((r[k] || '').trim()) || [, ''])[1],
long(r[u]),
r[n],
]),
])
.filter((x) => x[1] && x[1][0] <= end)
.sort((x, y) => (x[0] < y[0] ? -1 : x[0] > y[0] ? 1 : 0))
.map((x) => x[1]);
};
const p2 = (n) => String(n).padStart(2, '0'),
dash = (d) => `${(d / 1e4) | 0}-${p2(((d / 100) | 0) % 100)}-${p2(d % 100)}`,
at = (s) => {
const d = new Date(s * 1000);
return `${d.getFullYear()}-${p2(d.getMonth() + 1)}-${p2(d.getDate())}`;
},
hm = (m) => (m ? `${(m / 60) | 0}:${p2(m % 60)}` : ''),
csv = (R) => R.map((r) => r.join(',')).join('\r\n') + '\r\n';
const toCsv = (B) => ({
'my-flights.csv': csv([
['Date', 'Flight number', 'From', 'To', 'Duration', 'Aircraft', 'Registration'],
...B.flights.map((r) => [dash(r[0]), r[6], r[2], r[3], hm(r[5]), r[4], r[1]]),
]),
'spotted.csv': csv([
['Tail', 'Type', 'Times seen', 'First seen', 'Last seen', 'Special'],
...B.planes.map((p) => [p[0], p[1], p[2], at(p[3]), at(p[4]), p[5] ? 'yes' : '']),
]),
'life-list.csv': csv([
['Number', 'Type', 'First tail', 'Planes', 'First seen', 'Special'],
...B.kinds.map((k, i) => [i + 1, k[0], k[1], k[2], at(k[3]), k[4] ? 'yes' : '']),
]),
});
const backup = (B) => {
const L = (n, A, f) => ` "${n}": [\n${A.map((x) => '  ' + JSON.stringify(f(x))).join(',\n')}\n ]`;
return `{\n "app": "Plane Window", "version": 1, "saved": ${JSON.stringify(new Date().toISOString())},\n${B.fav ? ` "favourite": ${JSON.stringify(code(B.fav, 10))},\n` : ''}${L('flights', B.flights, (r) => ({ date: dash(r[0]), flight: r[6], from: r[2], to: r[3], tail: r[1], type: r[4], minutes: r[5] }))},\n "planes_are": "tail, type, times seen, first, last, special",\n${L('planes', B.planes, (x) => x)},\n "types_are": "type, first tail, planes, first, special",\n${L('types', B.kinds, (x) => x)}\n}\n`;
};
const restore = (text) => {
let j;
try {
j = JSON.parse(text);
} catch {
return null;
}
if (!j || j.app !== 'Plane Window' || !Array.isArray(j.flights)) return null;
const uniq = (A, f) => {
const M = new Map();
for (const x of Array.isArray(A) ? A : []) {
const v = f(x);
if (v && !M.has(v[0])) M.set(v[0], v);
}
return [...M.values()];
};
return {
flights: tidy(
j.flights.map((f) =>
f && typeof f === 'object'
? [String(f.date).replace(/-/g, ''), f.tail, f.from, f.to, f.type, f.minutes, f.flight]
: null,
),
).slice(-1500),
planes: uniq(j.planes, plane)
.sort((a, b) => b[4] - a[4])
.slice(0, 4000),
kinds: uniq(j.types, type)
.sort((a, b) => a[3] - b[3])
.slice(0, 400),
saved: Date.parse(j.saved) || 0,
fav: typeof j.favourite === 'string' ? code(j.favourite, 10) : '',
};
};
return {
flight,
plane,
kind: type,
number,
code,
port,
tidy,
same,
merge,
mergePlanes,
mergeKinds,
retype,
order,
fromCsv,
toCsv,
backup,
restore,
dash,
day,
};
})();
const Fun = (() => {
const MO = 'January February March April May June July August September October November December'.split(
' ',
),
INK = '#1b1f25',
YEL = '#f2c230',
FONT = '"Barlow Condensed","Arial Narrow",system-ui,sans-serif';
const yearOf = (t) => new Date(t * 1000).getFullYear(),
num = (n) => Math.round(n).toLocaleString('en-CA');
const years = (B) => {
const Y = new Set([...B.flights.map((r) => (r[0] / 1e4) | 0), ...B.planes.map((p) => yearOf(p[3]))]);
if (!Y.size) Y.add(new Date().getFullYear());
return [...Y].sort((a, b) => b - a);
};
const top = (L) => {
const n = {};
for (const x of L) if (x) n[x] = (n[x] || 0) + 1;
return Object.entries(n).sort((a, b) => b[1] - a[1])[0] || ['', 0];
};
const year = async (B, y, kmOf) => {
const F = B.flights.filter((r) => ((r[0] / 1e4) | 0) === y),
P = B.planes.filter((p) => yearOf(p[3]) === y),
far = {};
let km = 0,
long = ['', 0];
for (const r of F) {
if (!r[2] || !r[3] || !kmOf) continue;
const k = `${r[2]}>${r[3]}`;
far[k] ??= (await kmOf(r[2], r[3])) || 0;
km += far[k];
if (far[k] > long[1]) long = [k, far[k]];
}
const reg = P.reduce((a, p) => (p[2] > (a?.[2] || 1) ? p : a), null);
return {
y,
flights: F.length,
minutes: F.reduce((a, r) => a + r[5], 0),
km,
long: long[0],
airports: new Set(F.flatMap((r) => [r[2], r[3]]).filter(Boolean)).size,
ride: top(F.map((r) => r[4]))[0],
planes: P.length,
types: B.kinds.filter((k) => yearOf(k[3]) === y).length,
special: P.filter((p) => p[5]).length,
regular: reg ? reg[0] : '',
visits: reg ? reg[2] : 0,
};
};
const is = (re) => (c) => c.P.some((p) => re.test(p[1])),
from = (re) => (c) => c.P.some((p) => re.test(p[0])),
many = (n) => (c) => c.P.length >= n;
const EASY = [
['A 737', is(/^B73|^B3[789]M/)],
['An A320 or A321', is(/^A32|^A2[01]N/)],
['A little Cessna', is(/^C1[578]|^C20[68]/)],
['A helicopter', is(/^(EC|AS\d|B06|B407|B41|B429|A139|A109|R22|R44|R66|S76|H\d\d|BK17|UH|MD5)/)],
['A plane that is new to you', (c) => c.P.some((p) => p[3] >= c.start)],
['10 planes', many(10)],
['50 planes', many(50)],
['A regular, seen 3 times', (c) => c.P.some((p) => p[2] >= 3)],
['A tail ending in A', from(/A$/)],
['A double letter in the tail', from(/([A-Z])\1/)],
['Two of the same type', (c) => top(c.P.map((p) => p[1]))[1] >= 2],
[
'A business jet',
is(/^(GLF|GL[57]T|GLEX|CL[36]|C25|C5[056]|C68|C700|E5[05]P|LJ|FA|F2TH|H25|BE40|PRM1|HDJT)/),
],
['A tail with a 7 or a Z', from(/[7Z]/)],
];
const FAIR = [
['A 787', is(/^B78/)],
['A 777', is(/^B77/)],
['An A330', is(/^A33/)],
['An A220', is(/^BCS/)],
['An Embraer jet', is(/^E(17|19|29|7)/)],
['A CRJ', is(/^CRJ/)],
['A Dash 8 or ATR', is(/^DH8|^AT[47]/)],
['A 757 or 767', is(/^B7[56]/)],
['A King Air', is(/^BE(20|30|9L|10)|^B350/)],
['A Pilatus', is(/^PC/)],
['A Piper', is(/^P(28|32|46|A)/)],
['A Cirrus', is(/^SR2|^SF50/)],
['100 planes', many(100)],
['A regular, seen 10 times', (c) => c.P.some((p) => p[2] >= 10)],
['A new type', (c) => c.K.some((k) => k[3] >= c.start)],
['A Diamond', is(/^D(A|V)\d/)],
];
const HARD = [
['An A350', is(/^A35/)],
['An A380', is(/^A38/)],
['A 747', is(/^B74/)],
['Something rare', (c) => c.P.some((p) => p[5])],
['One you have flown on', (c) => c.P.some((p) => c.F.some((r) => r[1] === p[0]))],
['One from the UK', from(/^G-/)],
['One from Germany', from(/^D-/)],
['One from France', from(/^F-/)],
['One from Ireland', from(/^EI-/)],
['One from Mexico', from(/^X[ABC]-/)],
['One from Japan', from(/^JA/)],
['One from the Emirates', from(/^A6-/)],
['A big military plane', is(/^(C17|C130|C30J|A400|K35R|C5M|E3|P8|KC|VC)/)],
['250 planes', many(250)],
['A flight of your own', (c) => c.F.some((r) => ((r[0] / 100) | 0) === c.ym)],
];
const bingo = (B, now) => {
const ym = now.getFullYear() * 100 + now.getMonth() + 1,
start = new Date(now.getFullYear(), now.getMonth(), 1) / 1000;
let seed = ym;
const roll = (n) => {
seed = (Math.imul(seed ^ (seed >>> 15), 0x2c1b3c6d) + 0x9e3779b9) | 0;
return (((seed ^ (seed >>> 13)) >>> 0) % 65521) % n;
};
const mix = (L) => {
L = [...L];
for (let i = L.length - 1; i > 0; i--) {
const j = roll(i + 1);
[L[i], L[j]] = [L[j], L[i]];
}
return L;
};
const c = { P: B.planes.filter((p) => p[4] >= start), K: B.kinds, F: B.flights, start, ym };
const cells = mix([...mix(EASY).slice(0, 9), ...mix(FAIR).slice(0, 10), ...mix(HARD).slice(0, 5)]).map(
([name, f]) => ({ name, done: !!f(c) }),
);
cells.splice(12, 0, { name: 'Look up', done: true });
const five = [0, 1, 2, 3, 4],
L = [
...five.map((r) => five.map((k) => r * 5 + k)),
...five.map((k) => five.map((r) => r * 5 + k)),
five.map((i) => i * 6),
five.map((i) => 4 + i * 4),
].filter((l) => l.every((i) => cells[i].done));
return {
title: `${MO[now.getMonth()]} ${now.getFullYear()}`,
cells,
lines: L,
got: cells.filter((x) => x.done).length - 1,
};
};
const sheet = async (w, h) => {
const canvas = document.createElement('canvas'),
g = canvas.getContext('2d');
canvas.width = w;
canvas.height = h;
await Promise.all(
['500', '600'].map((k) => document.fonts.load(`${k} 40px "Barlow Condensed"`).catch(() => {})),
);
g.textBaseline = 'alphabetic';
return { canvas, g };
};
const text = (g, s, x, y, size, colour, align = 'left', max) => {
g.font = `600 ${size}px ${FONT}`;
g.fillStyle = colour;
g.textAlign = align;
g.fillText(s, x, y, max);
};
const box = (g, x, y, w, h, r, colour) => {
g.fillStyle = colour;
g.beginPath();
g.roundRect(x, y, w, h, r);
g.fill();
};
const flaps = (g, s, x, y, w, h, n, colour, right) => {
s = s.toUpperCase().slice(0, n);
s = right ? s.padStart(n) : s.padEnd(n);
for (let i = 0; i < n; i++) {
const X = x + i * w;
box(g, X + 2, y, w - 4, h, 5, '#1f2023');
box(g, X + 2, y, w - 4, h / 2, 5, '#27282b');
if (s[i] !== ' ') text(g, s[i], X + w / 2, y + h * 0.83, h * 0.92, colour, 'center', w - 8);
g.fillStyle = '#0b0b0c';
g.fillRect(X + 2, y + h / 2 - 1, w - 4, 2);
}
};
const plane = (g, x, y, k, colour, turn = 0) => {
g.save();
g.translate(x, y);
g.rotate(turn);
g.scale(k, k);
g.fillStyle = colour;
g.fill(
new Path2D(
'M30 0C30-2 26-3.4 20-3.4L8-3.4-6-24-11-24-4-3.4-17-3.4-22-10-26-10-23 0-26 10-22 10-17 3.4-4 3.4-11 24-6 24 8 3.4 20 3.4C26 3.4 30 2 30 0Z',
),
);
g.restore();
};
const yearPicture = async (s) => {
const { canvas, g } = await sheet(1080, 1350),
sky = g.createLinearGradient(0, 0, 0, 430);
[
[0, '#1d4f9e'],
[0.6, '#5aa0dc'],
[1, '#d6eaf6'],
].forEach((c) => sky.addColorStop(...c));
g.fillStyle = sky;
g.fillRect(0, 0, 1080, 430);
g.strokeStyle = 'rgba(255,255,255,.75)';
g.lineWidth = 5;
for (const d of [-9, 9]) {
g.beginPath();
g.moveTo(-20, 330 + d);
g.quadraticCurveTo(430, 330 + d, 800, 150 + d);
g.stroke();
}
plane(g, 850, 126, 3.6, '#fff', -0.45);
text(g, 'My year in planes', 60, 110, 64, '#fff');
g.fillStyle = '#0d0d0e';
g.fillRect(0, 430, 1080, 920);
flaps(g, String(s.y), 60, 200, 104, 150, 4, '#f3f1ea');
const some = (n, unit = '') => n && num(n) + unit;
const R = [
['Distance flown', some(s.km, ' KM')],
['New planes spotted', some(s.planes)],
['Flights I took', some(s.flights)],
['Time in the air', some(s.minutes / 60, ' HR')],
['Longest flight', s.long],
['Airports', some(s.airports)],
['Flew most on', s.ride],
['Came by most', s.regular],
['New types', some(s.types)],
['Rare ones', some(s.special)],
].filter((r) => r[1]);
if (!R.length) R.push(['Nothing yet', 'LOOK UP']);
R.forEach(([l, v], i) => {
const big = i < 2,
x = big || i % 2 === 0 ? 60 : 560,
y = big ? 476 + i * 178 : 838 + (((i - 2) / 2) | 0) * 118;
text(g, l, x, y + 30, 34, '#b9bcc1');
const w = big ? 88 : 50;
flaps(
g,
String(v),
x - 2,
y + 42,
Math.min(w, (big ? 960 : 460) / v.length),
big ? 112 : 64,
v.length,
i % 2 ? '#f3f1ea' : YEL,
);
});
text(g, 'planewindow.app', 1020, 404, 32, '#1b1f25', 'right');
return { canvas, alt: `My ${s.y} in planes. ` + R.map((r) => r.join(': ')).join('. ') };
};
const wrap = (g, s, w) => {
const L = [''];
for (const t of s.split(' ')) {
const n = L.at(-1) ? `${L.at(-1)} ${t}` : t;
if (g.measureText(n).width > w && L.at(-1)) L.push(t);
else L[L.length - 1] = n;
}
return L;
};
const bingoPicture = async (c) => {
const { canvas, g } = await sheet(1080, 1350),
S = 192,
X = 60,
Y = 270,
n = c.lines.length;
g.fillStyle = '#efece4';
g.fillRect(0, 0, 1080, 1350);
text(g, 'Spotter bingo', 60, 118, 92, INK);
text(g, c.title, 60, 188, 46, '#5b5f66');
flaps(g, String(c.got), 1020 - 3 * 62, 58, 62, 84, 3, YEL, true);
text(g, 'of 24 spotted', 1020, 190, 36, '#5b5f66', 'right');
c.cells.forEach((q, i) => {
const x = X + (i % 5) * S,
y = Y + ((i / 5) | 0) * S;
box(g, x + 5, y + 5, S - 10, S - 10, 14, q.done ? YEL : '#fff');
g.font = `600 34px ${FONT}`;
const L = wrap(g, q.name, S - 34);
L.forEach((t, k) =>
text(
g,
t,
x + S / 2,
y + S / 2 + 12 + (k - (L.length - 1) / 2) * 36 - (q.done ? 14 : 0),
34,
INK,
'center',
S - 24,
),
);
if (q.done) plane(g, x + S / 2, y + S - 32, 0.72, INK);
});
g.strokeStyle = 'rgba(27,31,37,.4)';
g.lineWidth = 8;
g.lineCap = 'round';
for (const l of c.lines) {
const at = (i) => [X + (i % 5) * S + S / 2, Y + ((i / 5) | 0) * S + S / 2];
g.beginPath();
g.moveTo(...at(l[0]));
g.lineTo(...at(l[4]));
g.stroke();
}
text(g, n ? `Bingo! ${n} line${n > 1 ? 's' : ''}` : 'No line yet', 60, 1302, 42, INK);
text(g, 'planewindow.app', 1020, 1302, 30, '#5b5f66', 'right');
return {
canvas,
alt: `Bingo card for ${c.title}. Spotted: ${c.cells
.filter((q) => q.done)
.map((q) => q.name)
.join(', ')}. Still to find: ${c.cells
.filter((q) => !q.done)
.map((q) => q.name)
.join(', ')}.`,
};
};
const passPicture = async (r, who) => {
const { canvas, g } = await sheet(1900, 800),
[d, tail, a, b, type, mins, no] = r,
when = `${d % 100} ${MO[(((d / 100) | 0) % 100) - 1].slice(0, 3)} ${(d / 1e4) | 0}`,
cut = 1380;
g.beginPath();
g.roundRect(0, 0, 1900, 800, 34);
g.clip();
g.fillStyle = '#f7f4ec';
g.fillRect(0, 0, 1900, 800);
g.fillStyle = YEL;
g.fillRect(0, 0, 1900, 120);
text(g, 'Boarding pass', 60, 84, 68, INK);
text(g, 'Souvenir', cut - 60, 80, 46, INK, 'right');
text(g, no || `${a} to ${b}`, cut + 50, 84, 60, INK, 'left', 420);
g.fillStyle = '#0d0d0e';
g.fillRect(0, 120, cut, 300);
flaps(g, a, 60, 180, 118, 180, 3, '#f3f1ea');
flaps(g, b, cut - 60 - 354, 180, 118, 180, 3, '#f3f1ea');
g.strokeStyle = YEL;
g.lineWidth = 6;
g.setLineDash([4, 18]);
g.lineCap = 'round';
g.beginPath();
g.moveTo(460, 330);
g.quadraticCurveTo(cut / 2, 160, cut - 460, 330);
g.stroke();
plane(g, cut / 2, 243, 2.2, YEL);
const put = (l, v, x, y, w) => {
text(g, l, x, y, 32, '#5b5f66');
text(g, v || '-', x, y + 62, 62, INK, 'left', w);
};
put('Passenger', who, 60, 490, 740);
put('Date', when, 860, 490, 460);
put('Flight', no, 60, 640, 300);
put('Aircraft', type, 400, 640, 220);
put('Tail', tail, 660, 640, 320);
put(
'Time in the air',
mins ? `${(mins / 60) | 0}h ${String(mins % 60).padStart(2, '0')}m` : '',
1020,
640,
320,
);
put('Passenger', who, cut + 50, 190, 420);
put('From', a, cut + 50, 330, 180);
put('To', b, cut + 270, 330, 180);
put('Date', when, cut + 50, 470, 420);
put('Tail', tail, cut + 50, 610, 420);
text(g, 'planewindow.app', 60, 774, 28, '#5b5f66');
text(g, 'A keepsake. Not valid for travel.', cut - 60, 774, 28, '#5b5f66', 'right');
g.strokeStyle = '#9b978b';
g.lineWidth = 4;
g.setLineDash([2, 14]);
g.beginPath();
g.moveTo(cut, 10);
g.lineTo(cut, 790);
g.stroke();
return { canvas, alt: `Souvenir boarding pass, ${no} ${a} to ${b}, ${when}${who ? `, ${who}` : ''}` };
};
return { years, year, bingo, yearPicture, bingoPicture, passPicture };
})();
const LogEdit = (el, S) => {
const MO = 'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec'.split(' '),
YES = S.yes || 'k y',
NO = S.no || 'k',
p2 = (n) => String(n).padStart(2, '0'),
$ = (q) => el.querySelector(q),
esc = (s) => String(s ?? '').replace(/[&<>"]/g, (c) => `&#${c.charCodeAt(0)};`);
const when = (d) => `${d % 100} ${MO[(((d / 100) | 0) % 100) - 1]} ${(d / 1e4) | 0}`,
today = () => {
const d = new Date();
return d.getFullYear() * 1e4 + (d.getMonth() + 1) * 100 + d.getDate();
},
plural = (n, w) => `${n} ${w}${n === 1 ? '' : 's'}`;
if (!document.getElementById('lbcss')) {
const c = document.createElement('style');
c.id = 'lbcss';
c.textContent = `.lb .two{display:flex;gap:10px}.lb .two>*{flex:1 1 0;min-width:0}.lb label{display:block;margin:0 0 12px}.lb label span{display:block;font-size:14px;opacity:.75;margin-bottom:3px}.lb input{width:100%}.lb input[type=file]{position:absolute;width:1px;height:1px;opacity:0;pointer-events:none}.lb .up{text-transform:uppercase}.lb .up::placeholder{text-transform:none}.lb .bt{display:flex;flex-wrap:wrap;gap:8px;margin:0 0 12px}.lb .bt>*{flex:1 1 130px;width:auto;justify-content:center}.lb ul{list-style:none;margin:0 0 12px;padding:0}.lb li.yr{font-weight:600;padding:12px 0 4px}.lb li button{all:unset;box-sizing:border-box;display:grid;grid-template-columns:1fr auto;gap:0 12px;width:100%;min-height:54px;align-content:center;padding:6px 0;border-top:1px solid color-mix(in srgb,currentColor 18%,transparent);cursor:pointer}.lb li button:focus-visible{outline:3px solid #f2c230;outline-offset:2px}.lb li b{font-weight:600}.lb li i{font-style:normal;text-align:right}.lb li small{font-size:14px;opacity:.75}.lb li small+small{text-align:right}.lb h3{margin:18px 0 6px;font-size:19px}.lb p:empty{display:none}`;
document.head.append(c);
}
el.classList.add('lb');
let max = S.max || 30,
was = null,
auto = {},
turn = 0,
held = null,
got = {};
const say = S.say,
all = async () => {
const b = await S.getAll();
return {
flights: Book.tidy(b.flights),
planes: b.planes || [],
kinds: b.kinds || [],
fav: b.fav || '',
};
},
lost = () => say("Can't reach your logbook right now. Try again in a second.");
const act = (fn) => async (e) => {
e?.preventDefault?.();
try {
await fn(e);
} catch (x) {
console.error(x);
lost();
}
};
const twice = (b, ask, fn) => {
const s = b.textContent;
b.onclick = act(async () => {
if (!b.dataset.s) {
b.dataset.s = 1;
b.textContent = ask;
setTimeout(() => {
delete b.dataset.s;
b.textContent = s;
}, 4000);
return;
}
await fn();
});
};
const list = act(async () => {
const B = await all(),
L = B.flights;
let yr = 0,
h = '';
for (let i = L.length - 1; i >= Math.max(0, L.length - max); i--) {
const r = L[i],
y = (r[0] / 1e4) | 0;
if (y !== yr) h += `<li class="yr">${(yr = y)}</li>`;
h += `<li><button type="button" data-i="${i}"><b>${esc(r[2] || '?')} to ${esc(r[3] || '?')}</b><i>${when(r[0])}</i><small>${esc([r[6], r[4], r[1]].filter(Boolean).join(', ') || 'No plane yet')}</small><small>${r[5] ? `${(r[5] / 60) | 0}h ${p2(r[5] % 60)}m` : ''}</small></button></li>`;
}
el.innerHTML = `<div class="bt"><button type="button" class="${YES}" data-a="add">Add a flight</button></div>${L.length ? `<ul>${h}</ul>` : '<p class="m">No flights yet. Add one, or bring in a file below.</p>'}${L.length > max ? `<div class="bt"><button type="button" class="${NO}" data-a="more">Show older flights</button></div>` : ''}
<h3>Fun stuff</h3><p class="m">Pictures to keep, share or print. Open a flight above to make its boarding pass.</p><div class="bt"><button type="button" class="${NO}" data-a="year">Your year</button><button type="button" class="${NO}" data-a="bingo">Spotter bingo</button></div>
<h3>Backup</h3><p class="m">One file with your flights, every plane you've spotted, your life list and your favourite plane. It works on the phone app and on the screen, so you can move everything from one to the other.</p><div class="bt"><button type="button" class="${NO}" data-a="save">Save a backup</button><button type="button" class="${NO}" data-a="pick">Bring in a file</button></div><div class="bt"><button type="button" class="${NO}" data-a="csv">Export spreadsheets</button></div><p class="m">Bring in a backup, a Flightradar24 export, or your own CSV with Date, From and To columns. Flights you already have won't be added twice.</p><input type="file" accept=".json,.csv,.txt,application/json,text/csv,text/plain,text/comma-separated-values,application/vnd.ms-excel" aria-label="Pick a backup or spreadsheet" tabindex="-1">`;
$('ul')?.addEventListener('click', (e) => {
const b = e.target.closest('button');
if (b) form(L[+b.dataset.i]);
});
const on = (a, f) => {
const b = $(`[data-a=${a}]`);
if (b) b.onclick = act(f);
};
on('add', () => form());
on('more', () => {
max += 100;
list();
});
on('pick', () => $('input[type=file]').click());
on('save', async () => {
const B = await all();
await give(
[['plane-window-backup-' + Book.dash(today()) + '.json', Book.backup(B), 'application/json']],
'Backup saved.',
);
});
on('year', () => year());
on('bingo', bingo);
on('csv', async () =>
give(
Object.entries(Book.toCsv(await all())).map(([n, t]) => [n, t, 'text/csv']),
'Spreadsheets saved.',
),
);
$('input[type=file]').onchange = act(take);
});
const give = async (F, done) => {
const files = F.map(([n, t, k]) => new File([t], n, { type: k }));
if (S.share && navigator.canShare?.({ files })) {
try {
await navigator.share({ files });
return;
} catch (e) {
if (e.name === 'AbortError') return;
}
}
for (const f of files) {
const a = document.createElement('a');
a.href = URL.createObjectURL(f);
a.download = f.name;
document.body.append(a);
a.click();
a.remove();
setTimeout(() => URL.revokeObjectURL(a.href), 60000);
await new Promise((r) => setTimeout(r, 250));
}
say(done);
};
const take = async (e) => {
const f = e.target.files[0];
e.target.value = '';
if (!f) return;
if (f.size > 4e6) return say('That file is too big to be a logbook.');
const t = await f.text(),
b = Book.restore(t);
if (b) return choose(b);
const L = /^\s*[{[]/.test(t) ? null : Book.fromCsv(t);
if (!L) return say("That isn't a backup or a list of flights.");
if (!L.length) return say('No flights with a date in that file.');
const B = await all(),
m = Book.merge(B.flights, L);
if (!(await S.setAll({ ...B, flights: m.log }, true))) return lost();
await list();
say(told(m));
};
const told = (m) =>
!m.added && !m.filled
? 'Nothing new in there. You already have them all.'
: [
m.added && `Added ${plural(m.added, 'flight')}`,
m.filled && `${m.added ? 'filled' : 'Filled'} in blanks on ${m.filled}`,
]
.filter(Boolean)
.join(' and ') + '.';
const choose = act(async (b) => {
held = b;
const B = await all(),
d = b.saved ? when(+new Date(b.saved).toLocaleDateString('en-CA').replace(/-/g, '')) : '',
c = (x) =>
`${plural(x.flights.length, 'flight')}, ${plural(x.planes.length, 'plane')} and ${plural(x.kinds.length, 'type')}`;
el.innerHTML = `<h3>Restore this backup?</h3><p>It has ${c(b)}${d ? `, saved ${d}` : ''}.</p><p class="m">You have ${c(B)} here now.</p><div class="bt"><button type="button" class="${YES}" data-a="mix">Add to what's here</button><button type="button" class="${NO}" data-a="swap">Replace what's here</button></div><div class="bt"><button type="button" class="${NO}" data-a="no">Never mind</button></div><p class="m">Adding keeps everything you have and only brings in what's missing. Replacing makes this logbook match the backup exactly.</p>`;
$('[data-a=no]').onclick = list;
$('[data-a=mix]').onclick = act(async () => {
const B = await all(),
m = Book.merge(B.flights, held.flights),
planes = Book.mergePlanes(B.planes, held.planes);
if (
!(await S.setAll({
flights: m.log,
planes,
kinds: Book.mergeKinds(B.kinds, held.kinds, planes),
fav: B.fav || held.fav,
}))
)
return lost();
await list();
say(m.added || m.filled ? told(m) : 'Done. Your flights were all here already.');
});
twice($('[data-a=swap]'), 'Tap again to replace it all', async () => {
if (!(await S.setAll({ flights: held.flights, planes: held.planes, kinds: held.kinds, fav: held.fav })))
return lost();
await list();
say(`Restored ${plural(held.flights.length, 'flight')}.`);
});
});
const show = async (title, draw, file, back, top = '') => {
el.innerHTML = `<h3>${title}</h3>${top}<img alt="" style="display:block;width:100%;border-radius:8px;margin:0 0 12px"><div class="bt"><button type="button" class="${YES}" data-a="keep">${S.share ? 'Share or print' : 'Save the picture'}</button>${S.share ? '' : `<button type="button" class="${NO}" data-a="print">Print it</button>`}<button type="button" class="${NO}" data-a="back">Back</button></div>`;
const img = $('img');
let blob;
const paint = async () => {
const { canvas, alt } = await draw();
blob = await new Promise((r) => canvas.toBlob(r));
URL.revokeObjectURL(img.src);
img.src = URL.createObjectURL(blob);
img.alt = alt;
};
$('[data-a=back]').onclick = back;
$('[data-a=keep]').onclick = act(() => give([[file, blob, 'image/png']], 'Picture saved.'));
if (!S.share)
$('[data-a=print]').onclick = () => {
const f = document.createElement('iframe');
f.style.cssText = 'position:fixed;width:0;height:0;border:0';
f.srcdoc = `<style>@page{margin:12mm}img{max-width:100%;max-height:95vh}</style><img src="${img.src}">`;
f.onload = () => {
f.contentWindow.print();
setTimeout(() => f.remove(), 60000);
};
document.body.append(f);
};
await paint();
el.scrollIntoView?.({ block: 'nearest' });
return paint;
};
const year = async (y) => {
const B = await all(),
Y = Fun.years(B);
y ||= Y[0];
const s = await Fun.year(B, y, S.km);
await show(
`Your ${y}`,
() => Fun.yearPicture(s),
`my-${y}-in-planes.png`,
list,
Y.length > 1
? `<div class="bt">${Y.slice(0, 6)
.map(
(v) =>
`<button type="button" class="${v === y ? YES : NO}" aria-pressed="${v === y}" data-y="${v}">${v}</button>`,
)
.join('')}</div>`
: '',
);
for (const b of el.querySelectorAll('[data-y]')) b.onclick = act(() => year(+b.dataset.y));
};
const bingo = async () => {
const c = Fun.bingo(await all(), new Date());
await show(
'Spotter bingo',
() => Fun.bingoPicture(c),
`bingo-${c.title.toLowerCase().replace(' ', '-')}.png`,
list,
`<p class="m">Squares fill in by themselves as planes go over. A new card comes out on the 1st, and everyone gets the same one.</p>`,
);
};
const pass = async (r) => {
let who = '';
try {
who = localStorage.pwPassenger || '';
} catch {}
const paint = await show(
'Boarding pass',
() => Fun.passPicture(r, who),
`boarding-pass-${r[2]}-${r[3]}-${Book.dash(r[0])}.png`,
() => form(r),
`<label><span>Name on the pass</span><input maxlength="24" autocomplete="name" value="${esc(who)}"></label>`,
);
$('input').onchange = act(async (e) => {
who = e.target.value.trim();
try {
localStorage.pwPassenger = who;
} catch {}
await paint();
});
};
const form = (r, fresh) => {
was = fresh ? null : r || null;
auto = {};
turn++;
r = r || [0, '', '', '', '', 0, ''];
const box = (n, l, v, x = '') =>
`<label><span>${l}</span><input name="${n}" value="${esc(v)}" autocomplete="off" autocorrect="off" spellcheck="false" ${x}></label>`,
U = 'class="up" autocapitalize="characters"';
el.innerHTML = `<form novalidate><h3>${was ? 'Change this flight' : 'Add a flight'}</h3><div class="two">${box('n', 'Flight number', r[6], U + ' maxlength="8" placeholder="AC615"')}${box('d', 'Date it left', r[0] ? Book.dash(r[0]) : '', 'type="date"')}</div><p class="m" role="status" data-m></p><div class="two">${box('f', 'From', r[2], U + ' maxlength="3" placeholder="YYZ"')}${box('t', 'To', r[3], U + ' maxlength="3" placeholder="FRA"')}</div><div class="two">${box('r', 'Tail number', r[1], U + ' maxlength="10" placeholder="C-SAMP"')}${box('k', 'Type', r[4], U + ' maxlength="4" placeholder="B789"')}</div><div class="two">${box('h', 'Hours in the air', r[5] ? (r[5] / 60) | 0 : '', 'inputmode="numeric" maxlength="2"')}${box('m', 'Minutes', r[5] ? r[5] % 60 : '', 'inputmode="numeric" maxlength="2"')}</div><div class="bt" data-g hidden><button type="button" class="${NO}"></button></div><div class="bt"><button class="${YES}">${was ? 'Save' : 'Add it'}</button><button type="button" class="${NO}" data-a="no">Cancel</button></div>${was && r[2] && r[3] ? `<div class="bt"><button type="button" class="${NO}" data-a="pass">Make a boarding pass</button></div>` : ''}${was ? `<div class="bt"><button type="button" class="${NO}" data-a="del">Delete this flight</button></div>` : ''}</form>`;
const I = Object.fromEntries([...$('form').elements].filter((x) => x.name).map((x) => [x.name, x]));
for (const k in I)
I[k].addEventListener('input', () => {
delete auto[k];
delete $('form').dataset.dup;
});
I.n.onchange = I.d.onchange = act(() => find(I));
I.r.onchange = act(() => tail(I));
I.f.onchange = I.t.onchange = act(() => guess(I));
$('[data-a=no]').onclick = () => (S.back ? S.back() : list());
if ($('[data-a=pass]')) $('[data-a=pass]').onclick = act(() => pass(r));
if (was)
twice($('[data-a=del]'), 'Tap again to delete it', async () => {
const B = await all(),
i = spot(B.flights);
if (i >= 0) B.flights.splice(i, 1);
if (!(await S.setAll(B, true))) return lost();
say('Deleted.');
S.back ? S.back() : await list();
});
$('form').onsubmit = act(() => save(I));
el.scrollIntoView?.({ block: 'nearest' });
guess(I);
if (fresh && r[6] && (!r[2] || !r[1])) find(I);
};
const spot = (L) => {
const k = JSON.stringify(was);
return L.findIndex((r) => JSON.stringify(r) === k);
},
note = (s) => {
const m = $('[data-m]');
if (m) m.textContent = s;
};
const set = (I, k, v) => {
if (v && (!I[k].value || auto[k])) {
I[k].value = v;
auto[k] = 1;
return true;
}
return false;
};
const ask = async (u) => {
const r = await fetch('https://api.adsbdb.com/v0/' + u, { signal: AbortSignal.timeout(9000) });
if (r.status === 404) return null;
if (!r.ok) throw new Error(r.status);
return (await r.json()).response;
};
const near = (d) => {
const t = new Date();
t.setDate(t.getDate() - 1);
return d === today() || d === t.getFullYear() * 1e4 + (t.getMonth() + 1) * 100 + t.getDate();
};
const find = async (I) => {
const n = (I.n.value = Book.number(I.n.value)),
d = Book.day(I.d.value.replace(/-/g, '')),
me = ++turn;
if (n.length < 3) return note('');
let q = got[n],
off = false;
if (q === undefined) {
note(`Looking up ${n}...`);
try {
q = got[n] = (await ask('callsign/' + n))?.flightroute || null;
} catch {
off = true;
}
}
if (me !== turn || !I.n.isConnected) return;
const a = q?.origin,
b = q?.destination,
put =
a && b && [set(I, 'f', Book.port(a.iata_code)), set(I, 't', Book.port(b.iata_code))].some(Boolean);
note(
off
? "Couldn't reach the lookup. Type the rest yourself."
: !a
? `${n} isn't listed. Type the rest yourself.`
: put
? `${n} goes from ${a.municipality} to ${b.municipality} these days. Change it if yours was different.`
: '',
);
guess(I);
if (S.live && d && near(d) && (!I.r.value || auto.r)) {
const p = await S.live(n, q?.callsign_icao).catch(() => null);
if (me !== turn || !I.n.isConnected || !p?.r) return;
set(I, 'r', Book.code(p.r, 10));
set(I, 'k', p.t);
note(`${n} is up there right now, so that's its tail number. Check it's the right day.`);
}
};
const tail = async (I) => {
let r = (I.r.value = Book.code(I.r.value, 10));
if (/^C[FGI][A-Z]{3}$/.test(r)) r = I.r.value = 'C-' + r.slice(1);
if (r.length < 3) return;
let k = S.typeOf?.(r) || '';
if (!k)
try {
k = (await ask('aircraft/' + r))?.aircraft?.icao_type || '';
} catch {}
if (I.r.isConnected && I.r.value === r && k) set(I, 'k', k);
};
const guess = async (I) => {
const a = Book.port(I.f.value),
b = Book.port(I.t.value),
g = $('[data-g]');
if (!S.km || !a || !b || a === b || I.h.value || I.m.value) {
if (g) g.hidden = true;
return;
}
const km = await S.km(a, b);
if (!g?.isConnected) return;
g.hidden = !km;
if (!km) return;
const m = Math.round(((km / 850) * 60 + 25) / 5) * 5;
g.firstChild.textContent = `Fill in ${(m / 60) | 0}h ${p2(m % 60)}m, a guess from the distance`;
g.firstChild.onclick = () => {
I.h.value = (m / 60) | 0;
I.m.value = m % 60;
g.hidden = true;
};
};
const save = async (I) => {
const d = Book.day(I.d.value.replace(/-/g, '')),
F = $('form');
if (!d) return say('It needs a date.');
if (d > today() + 1) return say("That one hasn't happened yet. Put it under Your next flight.");
const r = Book.flight([
d,
I.r.value,
I.f.value,
I.t.value,
I.k.value,
(+I.h.value || 0) * 60 + (+I.m.value || 0),
I.n.value,
]);
if (!r[6] && !(r[2] && r[3])) return say('It needs a flight number, or both airports.');
if ((I.h.value && !(+I.h.value <= 24)) || (I.m.value && !(+I.m.value < 60)))
return say("Those hours don't look right.");
const B = await all(),
i = was ? spot(B.flights) : -1;
if (was && i < 0) {
await list();
return say('That flight changed somewhere else. Open it again.');
}
const rest = B.flights.filter((_, k) => k !== i);
if (!F.dataset.dup && rest.some((x) => Book.same(x, r))) {
F.dataset.dup = 1;
return say("That one's already in your logbook. Save again if you really took it twice.");
}
if (!was && rest.length >= 1500) return say('Your logbook is full at 1,500 flights.');
if (i >= 0 && B.flights[i][0] === d) rest.splice(i, 0, r);
else rest.push(r);
if (!(await S.setAll({ ...B, flights: Book.tidy(rest) }, true))) return lost();
const ed = !!was;
S.back ? S.back() : await list();
say(ed ? 'Saved.' : `${r[6] || r[2] + ' to ' + r[3]} is in your logbook.`);
};
return { list, form, choose };
};
{const $=s=>document.querySelector(s),say=m=>{const t=$('#t');t.textContent=m;t.classList.add('on');clearTimeout(say.k);say.k=setTimeout(()=>t.classList.remove('on'),3500)};
const hm=m=>String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0'),mh=s=>{const[a,b]=s.split(':');return a*60+ +b},F=$('#f');let C={};
$('#md').innerHTML=['Live planes','Clock','Airport weather','Daily recap','Logbook','Next flight','Track a flight','Favourite plane','Your sign'].map((n,i)=>`<button type="button" class="q" data-c="mode${i}">${n}</button>`).join('');
const load=async first=>{const s=await(await fetch('/api/state')).json();$('#now').textContent=s.now;$('#loc').textContent=s.loc;$('#wf').textContent=s.wifi;$('#tr').textContent=s.trip;$('#tk').textContent=s.track;$('#fv').textContent=s.fav||'';C=s.cfg;$('#lk').textContent=s.locked?'Locked. Your browser asks for the password, and any name will do. If you forget it, take the screen somewhere without your Wi-Fi and set the Wi-Fi up again. That takes the lock off.':'Right now anyone on the same Wi-Fi can open this page, see your flights and change things. Fine at home, less so at an office.';$('#pwn').hidden=!s.locked;$('#pwy').textContent=s.locked?'Change it':'Lock it';$('#ap').textContent=s.airport;if(first==2)for(const k of['tripFrom','tripTo','tripCity'])F.elements[k].value=s.cfg[k];
if(first==1){const w=(s.cfg.tripWhen||'').split('T');$('#td').value=w[0];$('#tt').value=w[1]||'';const k=(s.cfg.trackWhen||'').split('T');$('#kd').value=k[0];$('#kt').value=k[1]||''}
if(first==1)for(const e of F.elements){if(!e.name)continue;const v=s.cfg[e.name];e.type=='checkbox'?e.checked=v:e.value=e.type=='time'?hm(v):v}if(first==1)$('#nv').textContent=s.cfg.nudge||0};
F.onsubmit=async e=>{e.preventDefault();const o={};for(const x of F.elements)if(x.name)o[x.name]=x.type=='checkbox'?x.checked:x.type=='time'?mh(x.value):/^(radiusKm|refresh|quiet|wakeMin|bright|nightBright|nudge|shade)$/.test(x.name)?+x.value:x.value;
o.tripWhen=$('#td').value+($('#td').value&&$('#tt').value?'T'+$('#tt').value:'');{let kd=$('#kd').value;const kt=$('#kt').value,n=new Date();if(kt&&!kd)$('#kd').value=kd=new Date(n-n.getTimezoneOffset()*6e4).toISOString().slice(0,10);o.trackWhen=kd+(kd&&kt?'T'+kt:'')}
const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});say(r.ok?'Saved. The screen has it now.':'That did not save. Try again.');setTimeout(()=>load(2),4000)};
const lock=async p=>{const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({pass:p})});$('#pw').value='';say(!r.ok?'That did not save. Try again.':p?'Locked.':'The lock is off.');load().catch(()=>{})};$('#pwy').onclick=()=>/^[ -~]{4,23}$/.test($('#pw').value)?lock($('#pw').value):say('Use 4 to 23 plain letters, numbers or symbols.');$('#pwn').onclick=()=>lock('');
document.addEventListener('click',async e=>{const c=e.target.dataset?.c;if(!c)return;e.preventDefault();if(c=='wifi'&&!e.target.dataset.sure){e.target.dataset.sure=1;e.target.textContent='Tap again to confirm. The screen will restart its setup.';return}
await fetch('/api/do?c='+c,{method:'POST'}).catch(()=>{});say(c=='wifi'?'Join the PlaneWindow network to set it up again.':'Done.')});
const text=async u=>{const r=await fetch(u,{cache:'no-store'});if(!r.ok)throw new Error(r.status);return(await r.text()).split('\n').filter(Boolean).map(l=>l.split('|'))},post=async(u,b)=>(await fetch(u,{method:'POST',headers:{'Content-Type':'text/plain'},body:b||'\n'})).ok,lines=A=>A.map(r=>r.join('|')+'\n').join('');
// a backup can bring your favourite plane with it
const favTo=async v=>{if(!v||v==C.fav)return true;const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({fav:v})});if(r.ok){C.fav=v;F.elements.fav.value=v}return r.ok};
const ed=LogEdit($('#ed'),{yes:'',no:'q',say,km:async(a,b)=>+await(await fetch(`/api/km?a=${a}&b=${b}`)).text(),live:async n=>{await fetch('/api/look?f='+n,{method:'POST'});for(let i=0;i<24;i++){await new Promise(r=>setTimeout(r,500));const j=await(await fetch('/api/look',{cache:'no-store'})).json();if(j.state==2)return j}return null},
getAll:async()=>{const f=await text('/api/flown'),s=await text('/api/spotted');return{fav:C.fav||'',flights:f,planes:s.filter(r=>r[0]=='S').map(r=>[r[1],r[2],...r.slice(3).map(Number)]),kinds:s.filter(r=>r[0]=='K').map(r=>[r[1],r[2],...r.slice(3).map(Number)])}},
setAll:async(B,only)=>(only||await post('/api/spotted',lines(B.planes.map(p=>['S',...p]))+lines(B.kinds.map(k=>['K',...k]))))&&await post('/api/flown',lines(B.flights))&&await favTo(B.fav)});
// a trip that came and went without the screen seeing it land
const wonder=async()=>{const w=(C.tripWhen||'').split('T'),id=C.tripFlight+C.tripWhen;let no='';try{no=localStorage.pwNo}catch{}const r=w[0]&&C.tripFlight&&Book.flight([w[0].replace(/-/g,''),'',C.tripFrom,C.tripTo,'',0,C.tripFlight]),age=r?(Date.now()-new Date(w[0]+'T'+(w[1]||'12:00')))/36e5:0,
on=r&&no!=id&&age>20&&age<1440&&C.trackWho!='OUR FLIGHT'&&!Book.tidy(await text('/api/flown')).some(x=>Book.same(x,r));$('#ask').hidden=$('#askb').hidden=!on;if(!on)return;$('#ask').textContent=`Did you take ${r[6]}${r[3]?' to '+r[3]:''} on ${new Date(w[0]+'T12:00').toLocaleDateString([],{month:'long',day:'numeric'})}?`;const hide=()=>{try{localStorage.pwNo=id}catch{}$('#ask').hidden=$('#askb').hidden=true};$('#an').onclick=hide;$('#ay').onclick=()=>{hide();ed.form(r,true)}};
{const b=$('#clr'),s=b.textContent;b.onclick=async()=>{if(!b.dataset.s){b.dataset.s=1;b.textContent='Tap again to erase them';setTimeout(()=>{delete b.dataset.s;b.textContent=s},4000);return}say(await post('/api/flown','')?'Erased.':'That did not work. Try again.');ed.list()}}
load(1).then(()=>ed.list()).then(wonder).catch(()=>say('Lost the screen. Is it on the same Wi-Fi?'));setInterval(()=>load().catch(()=>{}),15000)}</script></body></html>)HTML";
