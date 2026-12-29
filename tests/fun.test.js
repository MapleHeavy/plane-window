// Your year and the bingo card: node tests/fun.test.js
const F = require('../web/fun.js'), A = require('assert');
const t = (y, m, d) => new Date(y, m - 1, d, 12) / 1000;
const B = {
  flights: [[20251230, 'C-OLD', 'YYZ', 'YUL', 'BCS3', 70, 'AC1'], [20260704, 'C-SAMP', 'YYZ', 'LHR', 'B789', 420, 'AC856'], [20260720, 'C-SAMP', 'LHR', 'YYZ', 'B789', 450, 'AC857'], [20261202, '', 'YYZ', '', '', 0, 'AC9']],
  planes: [['C-SAMP', 'B789', 12, t(2026, 2, 1), t(2026, 12, 5), 0], ['N1', 'B748', 1, t(2026, 12, 2), t(2026, 12, 2), 1], ['G-ABCD', 'A388', 3, t(2025, 5, 1), t(2026, 11, 30), 0]],
  kinds: [['B789', 'C-SAMP', 1, t(2026, 2, 1), 0], ['A388', 'G-ABCD', 1, t(2025, 5, 1), 0]],
};
(async () => {
  A.deepEqual(F.years(B), [2026, 2025]);
  A.deepEqual(F.years({ flights: [], planes: [], kinds: [] }), [new Date().getFullYear()]);
  const s = await F.year(B, 2026, async (a, b) => (a === b ? 0 : 5700));
  A.deepEqual(s, { y: 2026, flights: 3, minutes: 870, km: 11400, long: 'YYZ>LHR', airports: 2, ride: 'B789', planes: 2, types: 1, special: 1, regular: 'C-SAMP', visits: 12 });
  A.equal((await F.year(B, 2025)).km, 0);
  // two years of cards: always 25 different squares, never the same card twice running, and the same one all month
  let was = '', all = new Set();
  for (let i = 0; i < 24; i++) {
    const c = F.bingo(B, new Date(2026, i, 1)), n = c.cells.map((x) => x.name);
    A.equal(new Set(n).size, 25); A.equal(n[12], 'Look up'); A.notEqual(n.join(), was); was = n.join();
    A.equal(F.bingo(B, new Date(2026, i, 28)).cells.map((x) => x.name).join(), was); n.forEach((x) => all.add(x));
  }
  A.ok(all.size > 40, 'most squares get a turn: ' + all.size);
  // only this month's planes count: the A380 last came in November
  const got = {}; for (let y = 2026; y < 2030; y++) for (let m = 0; m < 12; m++) for (const q of F.bingo(B, new Date(y, m, 9)).cells) got[`${y}-${m + 1} ${q.name}`] = q.done;
  for (const k in got) if (/An A380|from the UK/.test(k) && k.startsWith('2027')) A.equal(got[k], false, k);
  const none = F.bingo({ flights: [], planes: [], kinds: [] }, new Date(2026, 11, 9)); A.equal(none.got, 0); A.equal(none.lines.length, 0);
  const lots = Array.from({ length: 300 }, (_, i) => ['C-FA' + i, 'B738', 20, t(2026, 12, 2), t(2026, 12, 3), 1]);
  A.ok(F.bingo({ ...B, planes: lots }, new Date(2026, 11, 9)).got >= 5);
  console.log('fun ok');
})();
