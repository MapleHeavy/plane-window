// The rules for your logbook, shared by the phone app, the screen's settings page and the demo.
// A flight is [date, tail, from, to, type, minutes, flight number], like [20250704, 'C-SAMP', 'YHZ', 'YYZ', 'BCS3', 140, 'AC615'].
// A plane is [tail, type, times seen, first, last, special] and a kind is [type, tail, planes, first, special]. Times are in seconds.
const Book = (() => {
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

  // Is this the same trip? Blanks don't count against it, and codeshares go by the plane.
  const same = (a, b) => {
    if (a[0] !== b[0]) return false;
    const off = (i) => a[i] && b[i] && a[i] !== b[i],
      on = (i) => a[i] && a[i] === b[i];
    if (off(2) || off(3)) return false;
    const dig = (s) => (/\d+/.exec((s || '').slice(2)) || [''])[0];
    if (a[6] && b[6]) return (dig(a[6]) === dig(b[6]) && a[6][0] === b[6][0]) || !!(on(1) && on(2) && on(3));
    return !!(on(2) && on(3)) && !off(1);
  };
  // Adds the ones you don't have and fills in what's blank. Never changes something you've already written down.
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

  // Some tails were written down with the wrong type. real(tail, type) says what it should have been. A type you only had by mistake comes off the life list.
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

  // Sorting: blanks go last whichever way it's pointing, and ties go newest first.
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

  // Spreadsheets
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

  // Backups: one file with everything, the same on the phone and the screen. Your favourite plane's tail goes along, so you only pick it once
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
if (typeof module !== 'undefined') module.exports = Book;
