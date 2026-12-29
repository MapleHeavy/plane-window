// Things to keep, made from your logbook: your year in review, a spotter bingo card and boarding passes.
// Shared by the phone app, the screen's settings page and the demo. The rows are the ones book.js describes.
const Fun = (() => {
  const MO = 'January February March April May June July August September October November December'.split(
      ' ',
    ),
    INK = '#1b1f25',
    YEL = '#f2c230',
    FONT = '"Barlow Condensed","Arial Narrow",system-ui,sans-serif';
  const yearOf = (t) => new Date(t * 1000).getFullYear(),
    num = (n) => Math.round(n).toLocaleString('en-CA');

  // ---- your year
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
    // times seen is a running total, so only this year's planes can say who came by most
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

  // ---- bingo. Every square stays ticked once it's ticked, so it only asks things that can't come undone in a month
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

  // ---- drawing
  const sheet = async (w, h) => {
    const canvas = document.createElement('canvas'),
      g = canvas.getContext('2d');
    canvas.width = w;
    canvas.height = h;
    // the settings page on the screen doesn't carry the font, and falls back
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
  // split-flap letters: s in n tiles from x, or ending there if right is on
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
  // a little airliner from above, nose to the right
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
    // the first two get a line each, the rest go in two columns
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
if (typeof module !== 'undefined') module.exports = Fun;
