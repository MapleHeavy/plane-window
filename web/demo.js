// Runs the screen's own drawing code (compiled from planewindow.c) in the browser.
function PlaneWindow(wasm, opt) {
  const $ = (i) => document.getElementById(i),
    none = () => 0,
    now0 = new Date();
  $('glass').style.clipPath = 'inset(20.15px 19.7px round 75.8px)'; // the hole in the real case: 262.6 x 469.7, a little inside the picture
  // label, callsign, type, from, to, from city, to city, feet, knots, heading, km away, look toward, tail, built, seen
  const A = [
    [
      'Air Canada A220',
      'ACA1446',
      'BCS3',
      'YYZ',
      'YOW',
      'Toronto',
      'Ottawa',
      9800,
      290,
      60,
      4,
      40,
      'C-SAMP',
      2020,
      3,
    ],
    [
      'Delta CRJ900',
      'EDV4918',
      'CRJ9',
      'YYZ',
      'JFK',
      'Toronto',
      'New York',
      18500,
      372,
      120,
      3,
      140,
      'N000DL',
      2013,
      6,
    ],
    [
      'Porter E195',
      'POE471',
      'E295',
      'YYZ',
      'YVR',
      'Toronto',
      'Vancouver',
      21000,
      420,
      300,
      6,
      310,
      'C-SMPL',
      2023,
      2,
    ],
    [
      'Porter Dash 8',
      'POE2951',
      'DH8D',
      'YTZ',
      'YUL',
      'Toronto',
      'Montreal',
      7200,
      300,
      62,
      3,
      100,
      'C-SMPM',
      2007,
      23,
    ],
    [
      'WestJet 737',
      'WJA665',
      'B38M',
      'YYZ',
      'YYC',
      'Toronto',
      'Calgary',
      24100,
      421,
      300,
      5,
      300,
      'C-TEST',
      2019,
      4,
    ],
    [
      'Air Transat',
      'TSC240',
      'A21N',
      'YYZ',
      'CDG',
      'Toronto',
      'Paris',
      22400,
      430,
      75,
      8,
      80,
      'C-SAMT',
      2020,
      8,
    ],
    [
      'Flair 737',
      'FLE601',
      'B38M',
      'YYZ',
      'YVR',
      'Toronto',
      'Vancouver',
      26300,
      428,
      300,
      12,
      310,
      'C-SAMF',
      2021,
      11,
    ],
    [
      'Emirates A380',
      'UAE241',
      'A388',
      'DXB',
      'YYZ',
      'Dubai',
      'Toronto',
      7400,
      248,
      235,
      1,
      45,
      'A6-XXX',
      2014,
      9,
    ],
    [
      'Cargojet 767',
      'CJT620',
      'B763',
      'YHM',
      'YWG',
      'Hamilton',
      'Winnipeg',
      28100,
      440,
      310,
      10,
      290,
      'C-SAMC',
      1994,
      12,
    ],
    ['Ornge helicopter', 'CGYNK', 'A139', '', '', '', '', 1200, 135, 320, 2, 330, 'C-GYNK', 2010, 14],
    ['Cessna 172', 'CGABC', 'C172', '', '', '', '', 2100, 95, 250, 3, 200, 'C-GABC', 1979, 5],
    ['King Air', 'CGKNG', 'B350', '', '', '', '', 8200, 240, 90, 5, 110, 'C-GKNG', 2009, 2],
  ];
  const O = [
    [
      'Lufthansa 747',
      'DLH430',
      'B748',
      'FRA',
      'ORD',
      'Frankfurt',
      'Chicago',
      36000,
      470,
      255,
      6,
      20,
      'D-XXXX',
      2013,
      2,
    ],
    [
      'British A350',
      'BAW295',
      'A35K',
      'LHR',
      'ORD',
      'London',
      'Chicago',
      38000,
      478,
      250,
      9,
      350,
      'G-XXXX',
      2019,
      1,
    ],
    [
      'KLM 787',
      'KLM611',
      'B789',
      'AMS',
      'ORD',
      'Amsterdam',
      'Chicago',
      38000,
      480,
      250,
      7,
      10,
      'PH-XXX',
      2016,
      3,
    ],
    [
      'United 777',
      'UAL907',
      'B77W',
      'LHR',
      'ORD',
      'London',
      'Chicago',
      36000,
      482,
      250,
      5,
      30,
      'N000UA',
      2017,
      2,
    ],
    [
      'Korean 777',
      'KAL82',
      'B77W',
      'JFK',
      'ICN',
      'New York',
      'Seoul',
      32000,
      470,
      330,
      11,
      330,
      'HL0000',
      2014,
      1,
    ],
    [
      'Cathay A350',
      'CPA845',
      'A35K',
      'JFK',
      'HKG',
      'New York',
      'Hong Kong',
      33000,
      474,
      335,
      8,
      320,
      'B-XXX',
      2018,
      1,
    ],
    [
      'Atlas cargo 747',
      'GTI8642',
      'B744',
      'ANC',
      'JFK',
      'Anchorage',
      'New York',
      37000,
      490,
      130,
      9,
      300,
      'N000GT',
      1998,
      2,
    ],
    [
      'Cargolux 747',
      'CLX775',
      'B748',
      'LUX',
      'ORD',
      'Luxembourg',
      'Chicago',
      36000,
      475,
      255,
      10,
      20,
      'LX-XXX',
      2012,
      1,
    ],
    [
      'FedEx MD-11',
      'FDX9',
      'MD11',
      'MEM',
      'YYZ',
      'Memphis',
      'Toronto',
      7900,
      255,
      50,
      4,
      230,
      'N000FX',
      1993,
      3,
    ],
    [
      'UPS 767',
      'UPS496',
      'B763',
      'SDF',
      'YHM',
      'Louisville',
      'Hamilton',
      13500,
      320,
      45,
      14,
      240,
      'N000UP',
      1999,
      6,
    ],
    ['US Air Force C-17', 'RCH285', 'C17', '', '', '', '', 31000, 440, 70, 12, 250, '00-0000', 2004, 1],
  ];
  const FAM = [
    [
      'Nomadic',
      'OMD172',
      'B738',
      'ROW',
      'DUB',
      'Roswell',
      'Dublin',
      37000,
      455,
      70,
      5,
      240,
      'N000NA',
      2001,
      1,
    ],
    [
      'Air Drake',
      'N767CJ',
      'B762',
      'YYZ',
      'JFK',
      'Toronto',
      'New York',
      16000,
      420,
      120,
      4,
      120,
      'N767CJ',
      1996,
      2,
    ],
    [
      'Can Force One',
      'CFC01',
      'A332',
      'YOW',
      'YYZ',
      'Ottawa',
      'Toronto',
      12000,
      380,
      240,
      6,
      70,
      '330002',
      2015,
      2,
    ],
    [
      'Vera the Lancaster',
      'CGVRA',
      'LANC',
      'YHM',
      'YHM',
      'Hamilton',
      'Hamilton',
      2000,
      170,
      60,
      2,
      240,
      'C-GVRA',
      1945,
      3,
    ],
    [
      'Trans-Canada retro',
      'ACA457',
      'BCS3',
      'YOW',
      'YYZ',
      'Ottawa',
      'Toronto',
      11000,
      370,
      240,
      6,
      70,
      'C-GNBN',
      2021,
      5,
    ],
    [
      'Air Force One',
      'AF1',
      'B742',
      'ADW',
      'YOW',
      'Washington',
      'Ottawa',
      31000,
      470,
      340,
      9,
      135,
      '82-8000',
      1990,
      1,
    ],
    ['Santa', 'HOHOHO', 'SLEI', '', '', '', '', 1224, 999, 250, 1, 40, 'H0H-0H0', 0, 1],
  ];
  const CALL = [
    [
      'Emergency 7700',
      'ACA856',
      'B77W',
      'YYZ',
      'LHR',
      'Toronto',
      'London',
      11200,
      340,
      250,
      41,
      60,
      'C-SAMQ',
      2009,
      4,
      0,
      { em: 7700, vs: -1900 },
    ],
    [
      'Lost radio 7600',
      'WJA1262',
      'B38M',
      'YYZ',
      'YUL',
      'Toronto',
      'Montreal',
      9000,
      280,
      70,
      18,
      80,
      'C-SMPX',
      2018,
      3,
      0,
      { em: 7600 },
    ],
    [
      "A type you've never seen",
      'CFSRX',
      'SR22',
      '',
      '',
      '',
      '',
      4100,
      165,
      300,
      6,
      330,
      'C-FSRX',
      2016,
      1,
      0,
      { life: 42 },
    ],
  ];
  const MINE = opt.mine,
    FLEET = opt.fleet,
    T = [
      ['Now', now0.getHours() + now0.getMinutes() / 60],
      ['Sunrise', 6.7],
      ['Midday', 13],
      ['Sunset', 19.2],
      ['Night', 22.5],
    ],
    WX = ['Clear', 'Cloud', 'Rain', 'Snow', 'Fog', 'Storm'],
    MODES = ['live', 'clock', 'airport', 'recap', 'logbook', 'trip', 'track', 'sign'];
  WebAssembly.instantiate(wasm, { wasi_snapshot_preview1: new Proxy({}, { get: () => none }) }).then(
    ({ instance: { exports: X } }) => {
      X._initialize?.();
      X.init();
      const p2 = (n) => String(n).padStart(2, '0'),
        FS = Object.fromEntries(FLEET.map((f) => [f[0], f[4] || 0]));
      let cur = A[0],
        live = cur,
        board = null,
        shut = 0,
        listOn = false,
        zz = 0,
        sh = 0,
        sht = 0,
        shf = 0,
        pos = 0,
        again = 0,
        slow = 1,
        pilot = 0,
        last = 0,
        upd = 6000,
        down = null;
      const start = performance.now();
      const put = (p, s, n) => {
        const u = new Uint8Array(X.memory.buffer, p, n);
        u.fill(0);
        for (let i = 0; i < n - 1 && i < s.length; i++) u[i] = s.toUpperCase().charCodeAt(i) & 127;
      };
      const load = (f) => {
        const p = X.flight(),
          d = new DataView(X.memory.buffer),
          I = (o, v) => d.setInt32(p + o, v, true),
          w = f[15] || ['', '', 0];
        put(p, f[1], 10);
        put(p + 10, f[2], 6);
        put(p + 16, f[3], 4);
        put(p + 20, f[4], 4);
        put(p + 24, f[5], 16);
        put(p + 40, f[6], 16);
        I(56, f[7]);
        I(60, f[8]);
        I(64, f[9]);
        d.setFloat32(p + 68, f[10], true);
        I(72, f[11]);
        put(p + 76, f[12], 10);
        I(88, f[13]);
        I(92, f[13] ? now0.getFullYear() - f[13] : 0);
        I(96, f[14]);
        put(p + 100, w[0], 12);
        put(p + 112, w[1], 14);
        I(128, w[2]);
        const x = f[16] || {},
          h = [...f[1]].reduce((a, c) => (a * 31 + c.charCodeAt(0)) >>> 0, 7);
        I(140, x.em || 0);
        I(144, x.life || 0);
        I(148, f[7] > 27000 && f[8] > 400 ? 78 + (h % 8) : 0);
        I(152, x.vs ?? (f[4] === 'YYZ' && f[7] < 20000 ? -1200 : f[3] === 'YYZ' && f[7] < 28000 ? 1700 : 0));
        put(p + 156, x.em ? '' + x.em : [6, 9, 12, 15].map((k) => (h >> k) % 8).join(''), 5);
        X.rarity();
      };
      const mark = (id, n) => {
        const e = $(id);
        if (e) [...e.children].forEach((b, i) => b.setAttribute('aria-pressed', i === n));
      };
      const chips = (id, a, fn) => {
        const e = $(id);
        e.innerHTML = a.map((t) => `<button type="button">${t}</button>`).join('');
        [...e.children].forEach((b, i) => (b.onclick = () => fn(i)));
      };
      const say = (t) => ($('st').textContent = t),
        unlist = () => {
          if (listOn) {
            X.unlist();
            listOn = false;
          }
        };
      // the shade: 0 up, 1 falling, 2 shut, 3 rising, 4 in your hand
      const shade = (s) => {
          sh = s;
          sht = performance.now();
          shf = pos;
        },
        wake = () => {
          if (zz || sh === 1 || sh === 2) {
            zz = 0;
            $('off').classList.remove('on');
            say('');
            shade(3);
          }
        },
        nap = () => {
          if (zz || sh === 1 || sh === 2) return;
          again = 0;
          shade(1);
        };
      const shades = (t) => {
        if (sh === 1 || sh === 3) {
          pos = X.smove(sh === 1 ? 1 : 0, shf, Math.max(0, t - sht) | 0);
          if (sh === 1 && pos >= 1) shade(2);
          else if (sh === 3 && pos <= 0) sh = 0;
        } else if (sh === 2 && t - sht > 700) {
          zz = 1;
          $('off').classList.add('on');
          say('Asleep. Tap the screen to wake it.');
        }
        const h = new Date().getHours();
        X.shade(pos, sh !== 3 || shf < 0.98 ? 0 : h >= 4 && h < 12 ? 1 : 2);
      };
      const show = (f) => {
        cur = live = f;
        board = null;
        shut = 0;
        unlist();
        wake();
        mark('b', 0);
        mark('f', A.indexOf(f));
        mark('fo', O.indexOf(f));
        mark('fm', FAM.indexOf(f));
        mark('cx', CALL.indexOf(f));
        if (!f.mine) $('m').value = '';
        if (!f.any) $('any').value = '';
        load(f);
        X.show();
      };
      chips(
        'f',
        A.map((f) => f[0]),
        (i) => show(A[i]),
      );
      chips(
        'fo',
        O.map((f) => f[0]),
        (i) => show(O[i]),
      );
      chips(
        'fm',
        FAM.map((f) => f[0]),
        (i) => show(FAM[i]),
      );
      chips(
        'cx',
        CALL.map((f) => f[0]),
        (i) => show(CALL[i]),
      );
      // the case leans a little toward the mouse
      if (matchMedia('(hover:hover) and (prefers-reduced-motion:no-preference)').matches)
        addEventListener('pointermove', (e) => {
          const b = $('win').getBoundingClientRect(),
            lean = (v) => Math.max(-1, Math.min(1, v)) * 5;
          $('win').style.setProperty('--ry', lean((e.clientX - b.left - b.width / 2) / 700) + 'deg');
          $('win').style.setProperty('--rx', lean((b.top + b.height / 2 - e.clientY) / 700) + 'deg');
        });
      let hr = 0,
        mo = 0;
      const moon = () => {
        const d = new Date(now0);
        d.setHours(0, T[hr][1] * 60, 0, 0);
        mo ? X.moonat([0, 38, 90, 176][mo], 46, 150) : X.moon((d / 1000) >>> 0, 43.65, -79.38);
        const at = [0, [2, 118], [42, 180], [2, 242], [-40, 0]][hr]; // the sun for the time you picked, or the real one
        if (at) X.sunat(...at);
        document.documentElement.dataset.theme = hr === 4 ? 'dark' : ''; // pick night and the page turns its lights off too
      }; // the real one over Toronto, or one to look at
      chips(
        'h',
        T.map((t) => t[0]),
        (i) => {
          X.hour(T[(hr = i)][1]);
          moon();
          mark('h', i);
        },
      );
      chips('mo', ["Tonight's moon", 'Crescent', 'Half', 'Full'], (i) => {
        mo = i;
        if (i) {
          X.hour(T[(hr = 4)][1]);
          mark('h', 4);
        }
        moon();
        mark('mo', i);
      });
      chips('wx', WX, (i) => {
        X.weather(i);
        mark('wx', i);
      });
      $('m').innerHTML =
        `<option value="">${opt.mineLabel}</option>` +
        MINE.map(
          (r, i) => `<option value="${i}">${r[4]}, ${r[2]} to ${r[3]}${r[5] ? ', ' + r[5] : ''}</option>`,
        ).join('');
      $('m').onchange = (e) => {
        if (!e.target.value) return;
        const r = MINE[+e.target.value],
          i = [...r[4]].reduce((a, c) => (a * 31 + c.charCodeAt(0)) >>> 0, 7),
          pr = r[1] === 'DH8D',
          c1 = r[1] === 'C172',
          far = !/^Y/.test(r[2]) || !/^Y/.test(r[3]),
          f = [
            '',
            r[0],
            r[1],
            r[2],
            r[3],
            opt.city[r[2]] || '',
            opt.city[r[3]] || '',
            c1 ? 2400 : pr ? 16000 : far ? 29000 : 21000,
            c1 ? 98 : pr ? 340 : 455,
            i % 360,
            2 + (i % 9),
            i % 331,
            r[4],
            0,
            2,
            [r[5] || r[7], r[2] + '>' + r[3], r[6]],
          ];
        f.mine = 1;
        show(f);
      };
      const G = [...new Set(FLEET.map((s) => s[2]))];
      $('any').innerHTML =
        `<option value="">All ${FLEET.length} aircraft types</option>` +
        G.map(
          (g) =>
            `<optgroup label="${g}">` +
            FLEET.map((s, i) => (s[2] === g ? `<option value="${i}">${s[1]} (${s[0]})</option>` : '')).join(
              '',
            ) +
            '</optgroup>',
        ).join('');
      $('any').onchange = (e) => {
        if (!e.target.value) return;
        const s = FLEET[+e.target.value],
          sm = /Light|Heli/.test(s[2]),
          f = [
            '',
            s[3] ? (s[3] === 'ORN' ? 'CGYNK' : s[3] + '123') : 'CG' + s[0],
            s[0],
            '',
            '',
            '',
            '',
            sm ? 1800 : 24000,
            sm ? 120 : 420,
            +e.target.value % 2 ? 80 : 260,
            3,
            70,
            s[0] === 'A139'
              ? 'C-GYNK'
              : s[0] === 'PC12'
                ? 'C-GRXB'
                : s[0] === 'LANC'
                  ? 'C-GVRA'
                  : 'C-G' + s[0].slice(0, 3),
            0,
            1,
          ];
        f.any = 1;
        show(f);
      };
      const DY = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'],
        MO = ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'],
        day = (d) => DY[d.getDay()] + ' ' + d.getDate() + ' ' + MO[d.getMonth()],
        write = (r) => r.forEach((s, i) => put(X.text() + i * 16, s, 16));
      // the logbook: your flights, then every sample plane as if it had been spotted this month
      const hrs = (m) => (((m + 3) / 60) | 0) + '.' + ((((m + 3) % 60) / 6) | 0),
        FN = Object.fromEntries(FLEET.map((f) => [f[0], f[1]])),
        RARE = /^(A388|B748|B744|B742|MD11|C17|LANC)$/,
        box = (k, d) => {
          try {
            return JSON.parse(localStorage[k]) ?? d;
          } catch {
            return d;
          }
        },
        stow = (k, v) => {
          try {
            localStorage[k] = JSON.stringify(v);
            return true;
          } catch {
            return false;
          }
        };
      let log = Book.tidy(box('pwLog', opt.log)),
        SP = [...A, ...O, ...FAM.slice(0, -1)].map((f, i, a) => {
          const t = now0 - (a.length - i) * 17e6;
          return [
            f[12],
            f[2],
            f[14],
            (t / 1000) | 0,
            (Math.min(now0, t + (f[14] - 1) * 3e7) / 1000) | 0,
            RARE.test(f[2]) || FAM.includes(f) ? 1 : 0,
          ];
        }),
        KN = [];
      for (const p of SP) {
        const k = KN.find((k) => k[0] === p[1]);
        if (k) k[2]++;
        else KN.push([p[1], p[0], 1, p[3], p[5]]);
      }
      // what each column sorts by, and which ones start at the newest or biggest
      const COLS = [
          [(r) => r[0], (r) => r[4], (r) => r[1], (r) => r[2], (r) => r[3], (r) => r[5]],
          [(s) => s[3], (s) => s[1], (s) => s[0], (s) => s[2], (s) => s[4]],
          [(k) => k[5], (k) => k[3], (k) => k[0], (k) => (FN[k[0]] || k[0]).toUpperCase(), (k) => k[2]],
        ],
        BIG = [
          [1, 0, 0, 0, 0, 1],
          [1, 0, 0, 1, 1],
          [0, 1, 0, 0, 1],
        ],
        sorts = [0, 1, 2].map((t) => {
          const [c, d] = box('pwSort', [])[t] || [];
          return COLS[t][c] ? [c, d ? 1 : 0] : [0, 0];
        });
      let shelf = [];
      const bk = { t: 0, p: 0, n: 1 },
        chart = (p) => {
          const v = new DataView(X.memory.buffer),
            a = X.hops(),
            L = log.slice(-3000);
          L.forEach((r, i) => {
            const q = a + i * 18;
            put(q, r[2], 4);
            put(q + 4, r[3], 4);
            put(q + 8, r[6], 8);
            v.setUint16(q + 16, r[5], true);
          });
          X.map(L.length, p);
        };
      const openBook = (t) => {
          shelf =
            t > 2
              ? []
              : Book.order(
                  t === 0 ? log : t === 1 ? SP : KN.map((k, i) => [...k.slice(0, 5), i + 1]),
                  COLS[t][sorts[t][0]],
                  sorts[t][1],
                );
          book(t, t < 3 && !sorts[t][0] && !sorts[t][1] ? -1 : 0);
        },
        sortBy = (c) => {
          const s = sorts[bk.t];
          if (s[0] === c) s[1] ^= 1;
          else {
            s[0] = c;
            s[1] = BIG[bk.t][c];
          }
          stow('pwSort', sorts);
          openBook(bk.t);
          book(bk.t, 0);
        };
      const book = (t, p) => {
        bk.t = t;
        if (t === 3) {
          bk.n = 2;
          bk.p = Math.max(0, Math.min(1, p));
          return chart(bk.p);
        }
        const R = shelf,
          [sc, sd] = sorts[t];
        bk.n = Math.max(1, Math.ceil(R.length / 11));
        bk.p = p = p < 0 || p >= bk.n ? bk.n - 1 : p;
        const at = p * 11,
          L = R.slice(at, at + 11),
          year = (s) => new Date(s * 1000).getFullYear(),
          span = (f) => {
            const y = L.map(f);
            return [Math.min(...y), Math.max(...y)];
          },
          yr = span((r) => (t ? year(r[3]) : (r[0] / 1e4) | 0)),
          y2 = t === 1 ? span((r) => year(r[4])) : yr,
          sum = (a) => a.reduce((x, r) => x + r[5], 0);
        const dt = (d, m, y, many) => (many ? `${MO[m]} '${p2(y % 100)}` : p2(d) + ' ' + MO[m]),
          un = (s, many) => {
            const d = new Date(s * 1000);
            return dt(d.getDate(), d.getMonth(), d.getFullYear(), many);
          },
          name = (k) => (FN[k] || k).toUpperCase();
        const C = L.map((r) =>
          t === 0
            ? [
                dt(r[0] % 100, (((r[0] / 100) | 0) % 100) - 1, (r[0] / 1e4) | 0, yr[0] !== yr[1] && sc),
                r[4],
                r[1],
                r[2],
                r[3],
                r[5] ? hrs(r[5]) : '',
              ]
            : t === 1
              ? [
                  un(r[3], sc && yr[0] !== yr[1]),
                  r[1],
                  r[0],
                  'X' + r[2],
                  un(r[4], sc !== 4 && y2[0] !== y2[1]),
                  '',
                ]
              : [r[5] + '', un(r[3], sc > 1 && yr[0] !== yr[1]), r[0], name(r[0]), r[2] + '', ''],
        );
        for (let i = 0; i < 66; i++) put(X.cells() + i * 16, C[(i / 6) | 0]?.[i % 6] || '', 16);
        const top = [...SP].sort((a, b) => b[2] - a[2])[0],
          big = [...KN].sort((a, b) => (FS[b[0]] || 0) - (FS[a[0]] || 0))[0];
        [
          ...[
            ['THIS PAGE', 'BROUGHT FORWARD', 'TOTAL HOURS'],
            ['DIFFERENT PLANES', 'SIGHTINGS', 'MOST OFTEN'],
            ['TYPES SPOTTED', 'BIGGEST', 'NEWEST'],
          ][t],
          ...[
            () => [hrs(sum(L)), hrs(sum(R.slice(0, at))), hrs(sum(R))],
            () => [R.length + '', R.reduce((x, r) => x + r[2], 0) + '', top ? top[0] + ' X' + top[2] : ''],
            () => [R.length + '', big ? name(big[0]) : '', KN.length ? name(KN.at(-1)[0]) : ''],
          ][t](),
          !L.length ? '' : yr[0] === yr[1] ? yr[0] + '' : p2(yr[0] % 100) + '/' + p2(yr[1] % 100),
          R.length ? '' : 'NOTHING IN HERE YET.',
          R.length || t ? '' : 'ADD ONE BELOW.',
        ].forEach((w, i) => put(X.words() + i * 32, w, 32));
        X.log(
          t,
          p,
          bk.n,
          L.length,
          L.reduce((m, r, i) => (t && (t === 1 ? r[5] : r[4]) ? m | (1 << i) : m), 0),
          sc,
          sd,
        );
      };
      // the airport report is a made-up one
      const wrap = (s) => {
        const L = [14, 14, 14, 13, 12],
          o = [''];
        for (const w of s.split(' ')) {
          const i = o.length - 1;
          if (!o[i]) o[i] = w;
          else if (o[i].length + 1 + w.length <= L[i % 5]) o[i] += ' ' + w;
          else o.push(w);
        }
        return o;
      };
      let V = {};
      const BD = {
        airport: () => {
          const n = new Date(),
            a = Math.floor(n / 6000) % 2;
          if (!pilot)
            return [
              'CYYZ',
              'PEARSON',
              'WIND NW 14G22',
              'VIS 4 MILES',
              a ? 'LIGHT SNOW' : 'CLOUD 2500FT',
              a ? `AT ${p2(n.getHours())}:00` : 'MVFR    -3C',
            ];
          const w = wrap(
              `${p2(n.getUTCDate())}${p2(n.getUTCHours())}00Z 32014G22KT 4SM -SN BKN025 OVC040 M03/M06 A2992`,
            ),
            k = w.length > 5 && a ? 5 : 0;
          return ['CYYZ', ...[0, 1, 2, 3, 4].map((i) => w[k + i] || '')];
        },
        clock: () => {
          const d = new Date();
          return [
            ' ' + p2(d.getHours()) + ':' + p2(d.getMinutes()),
            day(d),
            'TORONTO',
            '-2C SNOW',
            pilot ? p2(d.getUTCHours()) + p2(d.getUTCMinutes()) + ' ZULU' : '',
            '',
          ];
        },
        recap: () => ['TODAY', '214 PLANES', 'BIG A380-800', 'OLDEST 1945', 'FARTHEST HKG', 'MY RIDES 1'],
        trip: () => {
          const [y, mo, d] = $('tdate').value.split('-').map(Number),
            tm = $('ttime').value,
            t = new Date(y, mo - 1, d, ...(tm ? tm.split(':').map(Number) : [0, 0])),
            n = new Date(),
            m = Math.floor((t - n) / 6e4),
            D = Math.round((t - new Date(n.getFullYear(), n.getMonth(), n.getDate())) / 864e5),
            num = $('tflight')
              .value.toUpperCase()
              .replace(/[^A-Z0-9]/g, '');
          return [
            $('tcode').value ? (V.tfrom || 'YYZ') + '>' + $('tcode').value : num,
            num || 'YOUR FLIGHT',
            $('tcity').value,
            day(t),
            ...(tm
              ? m > 0
                ? [
                    'DEPARTS IN',
                    Math.floor(m / 1440) + 'D ' + p2(Math.floor(m / 60) % 24) + 'H ' + p2(m % 60) + 'M',
                  ]
                : ['HAVE FUN', '']
              : D > 1
                ? ['DEPARTS IN', D + ' DAYS']
                : D >= 0
                  ? ['DEPARTS', D ? 'TOMORROW' : 'TODAY']
                  : ['HAVE FUN', '']),
          ];
        },
        track: () => {
          // the demo pretends the plane is most of the way there
          const n = Date.now(),
            tot = V.kkm ?? 5710,
            left = Math.max(0, tot * 0.22 - ((n - (V.kt0 ?? 0)) / 36e5) * 890),
            at = new Date(n + ((left / 890) * 60 + Math.min(10, left / 15)) * 6e4),
            m = Math.round((at - n) / 6e4),
            a = Math.floor(n / 5000) % 2,
            num =
              $('kflight')
                .value.toUpperCase()
                .replace(/[^A-Z0-9-]/g, '') || 'AC849';
          return [
            (V.kfrom || 'LHR') + '>' + (V.kto || 'YYZ'),
            $('kwho').value.toUpperCase() || 'TRACKING',
            a ? (pilot ? 'FL380   481KT' : '38000FT 481KT') : 'TO ' + (V.kcity || 'TORONTO'),
            num.padEnd(10) + 'B789',
            left ? (pilot ? Math.round(left / 1.852) + 'NM TO GO' : Math.round(left) + 'KM TO GO') : 'LANDED',
            left
              ? a
                ? m > 59
                  ? `IN ${Math.floor(m / 60)}H ${p2(m % 60)}M`
                  : `IN ${m} MIN`
                : `LANDS ${p2(at.getHours())}:${p2(at.getMinutes())}`
              : '',
          ];
        },
        sign: () => [$('big').value, $('line').value, '', '', '', ''],
      };
      const page = (n) => {
        if (n === 'logbook') {
          unlist();
          wake();
          board = n;
          mark('b', MODES.indexOf(n));
          listOn = 'log';
          openBook(bk.t);
          return;
        }
        const plane = n === 'trip' || n === 'track';
        board = n;
        unlist();
        wake();
        mark('b', MODES.indexOf(n));
        if (plane)
          load([
            '',
            ((n === 'track' ? V.kair : V.tair) || 'ACA') + '1',
            'B789',
            'YYZ',
            '',
            '',
            '',
            0,
            0,
            200,
            0,
            0,
            '',
            0,
            0,
          ]);
        write(BD[n]());
        X.page(plane ? 1 : 0);
        if (n === 'airport') X.rim(0x3a7bff);
      };
      const go = (i) => {
        i = (i + 8) % 8;
        i ? page(MODES[i]) : show(live);
        if (!listOn) X.dots(i, 8);
      };
      chips(
        'b',
        [
          'Live planes',
          'Clock',
          'Airport weather',
          'Daily recap',
          'Logbook',
          'Next flight',
          'Track a flight',
          'Your sign',
        ],
        go,
      );
      const talk = (i) => {
        pilot = i;
        X.pilot(i);
        mark('pl', i);
        if (board && board !== 'logbook') {
          write(BD[board]());
          X.rows();
        } else if (!board) {
          load(cur);
          X.show();
        }
      };
      chips('pl', ['Like a person', 'Like a pilot'], talk);
      $('off').onclick = () => {
        wake();
        const m = +$('zwake').value;
        again = performance.now() + m * 6e4;
        say(`Awake for ${m} minute${m > 1 ? 's' : ''}, then back to sleep.`);
      };
      const IDS = [
        'big',
        'line',
        'tcode',
        'tcity',
        'tdate',
        'zfrom',
        'zto',
        'zwake',
        'tflight',
        'ttime',
        'kwho',
        'kflight',
      ];
      try {
        V = JSON.parse(localStorage.pwText) || {};
      } catch {}
      const keep = () => {
        try {
          localStorage.pwText = JSON.stringify(V);
        } catch {}
      };
      IDS.forEach((k, i) => {
        $(k).value = V[k] ?? opt.defaults[i];
        $(k).oninput = () => {
          V[k] = $(k).value;
          keep();
        };
      });
      V.tdone ??= $('tflight').value;
      V.kdone ??= $('kflight').value;
      V.kt0 ??= Date.now();
      const up = () => {
        if (innerWidth < 861)
          $('win').scrollIntoView({
            block: 'start',
            behavior: matchMedia('(prefers-reduced-motion:reduce)').matches ? 'auto' : 'smooth',
          });
      };
      const find = async (n, was) => {
        if (!n || n === was) return null;
        say(`Looking up ${n}...`);
        try {
          const f = (
            await (
              await fetch('https://api.adsbdb.com/v0/callsign/' + n, { signal: AbortSignal.timeout(7000) })
            ).json()
          ).response?.flightroute;
          if (f?.destination)
            return {
              from: f.origin.iata_code,
              to: f.destination.iata_code,
              city: f.destination.municipality
                .normalize('NFD')
                .replace(/[^ -~]/g, '')
                .toUpperCase()
                .slice(0, 11),
              air: f.airline?.icao || 'ACA',
              msg: `${n} goes from ${f.origin.municipality} to ${f.destination.municipality}.`,
              km: ((a, b, c, d) => {
                const p = Math.PI / 180;
                return (
                  12742 *
                  Math.asin(
                    Math.sqrt(
                      Math.sin(((c - a) * p) / 2) ** 2 +
                        Math.cos(a * p) * Math.cos(c * p) * Math.sin(((d - b) * p) / 2) ** 2,
                    ),
                  )
                );
              })(f.origin.latitude, f.origin.longitude, f.destination.latitude, f.destination.longitude),
            };
        } catch {}
        return 0;
      };
      const clean = (k) =>
        $(k)
          .value.toUpperCase()
          .replace(/[^A-Z0-9-]/g, '');
      $('s').onsubmit = (e) => {
        e.preventDefault();
        page('sign');
        up();
      };
      $('z').onsubmit = (e) => {
        e.preventDefault();
        nap();
        up();
      };
      $('k').onsubmit = async (e) => {
        e.preventDefault();
        const n = clean('kflight'),
          f = await find(n, V.kdone);
        if (f) {
          V.kfrom = f.from;
          V.kto = f.to;
          V.kcity = f.city;
          V.kair = f.air;
          V.kkm = f.km;
          V.kdone = n;
        }
        V.kt0 = Date.now();
        keep();
        page('track');
        up();
        say(
          f === 0
            ? `Couldn't look up ${n}, so this is still the last one.`
            : 'This demo pretends the plane is most of the way there. The real screen goes and finds it.',
        );
      };
      $('t').onsubmit = async (e) => {
        e.preventDefault();
        if (!$('tdate').value) return say('Pick a date first.');
        const n = clean('tflight'),
          f = await find(n, V.tdone),
          msg = f ? f.msg : f === 0 ? `Couldn't look up ${n}. Type the airport and city yourself.` : '';
        if (f) {
          V.tfrom = f.from;
          V.tair = f.air;
          V.tcode = $('tcode').value = f.to;
          V.tcity = $('tcity').value = f.city;
          V.tdone = n;
          keep();
        }
        page('trip');
        up();
        if (msg) say(msg);
      };
      $('z').onsubmit = (e) => {
        e.preventDefault();
        nap();
        up();
      };
      for (const id of ['b', 'f', 'fo', 'fm', 'cx', 'pl', 'h', 'wx', 'mo'])
        $(id).addEventListener('click', (e) => {
          if (e.target.matches('button')) up();
        });
      for (const id of ['m', 'any']) $(id).addEventListener('change', up);
      const c = $('c'),
        g = c.getContext('2d');
      let rows = [];
      c.onpointerdown = (e) => {
        down = { x: e.clientX, x0: e.clientX, ox: e.offsetX, y: e.offsetY, y0: e.clientY, m: 0 };
        c.setPointerCapture(e.pointerId);
      };
      c.onpointermove = (e) => {
        if (!down) return;
        const d = e.clientX - down.x;
        down.x = e.clientX;
        down.m += Math.abs(d);
        const v = e.clientY - down.y0;
        if (
          down.pull ||
          (down.y < 110 && !listOn && !sh && v > 14 && v > Math.abs(down.x - down.x0) * 1.25)
        ) {
          down.pull = 1;
          sh = 4;
          pos = Math.min(0.97, Math.max(0.02, (down.y + v) / 480));
          return;
        }
        if (down.y <= 202 && !listOn) X.drag(d);
      };
      c.onpointercancel = () => {
        if (down?.pull) shade(3);
        down = null;
      };
      c.addEventListener(
        'touchstart',
        (e) => {
          if (e.touches[0].clientY - c.getBoundingClientRect().top < 110) e.preventDefault();
        },
        { passive: false },
      );
      c.onpointerup = () => {
        if (!down) return;
        if (down.pull) {
          down = null;
          again = 0;
          shade(pos > 0.45 ? 1 : 3);
          return;
        }
        const w = down.x - down.x0,
          y = down.y,
          ox = down.ox,
          tap = down.m < 8;
        down = null;
        if (listOn === 'log') {
          if (tap) {
            const h = X.loghit(ox | 0, y | 0);
            if (h >= 10) sortBy(h - 10);
            else if (h < 4) openBook(h);
            else {
              const p = bk.p + (h === 5 ? 1 : -1);
              if (p >= 0 && p < bk.n) book(bk.t, p);
            }
          } else if (Math.abs(w) > 36) go(MODES.indexOf('logbook') + (w < 0 ? 1 : -1));
          return;
        }
        if (listOn) {
          if (tap) {
            const i = X.hit(y | 0);
            show(rows[i] || live);
          }
          return;
        }
        if (y <= 202) {
          if (tap) {
            X.zoom();
            shut ^= 1;
          }
        } else if (Math.abs(w) > 36) go(MODES.indexOf(board || 'live') + (w < 0 ? 1 : -1));
        else if (tap) {
          rows = [...A.slice(0, 7), O[0], FAM[0]].sort((a, b) => a[10] - b[10]);
          rows.forEach((f, i) => {
            load(f);
            X.put(i);
          });
          X.list(rows.length);
          listOn = true;
        }
      };
      // the same flight editor and backup the real settings page has, on made-up flights
      const kmOf = (a, b) => {
          const p = X.flight();
          put(p + 16, a, 4);
          put(p + 20, b, 4);
          return X.km();
        },
        see = () => {
          sorts[0] = [0, 0];
          stow('pwSort', sorts);
          bk.t = 0;
          page('logbook');
          up();
        }; // back in date order, so you land on the newest
      const ed = LogEdit($('lb'), {
        yes: 'btn y',
        no: 'btn',
        max: 5,
        say,
        km: kmOf,
        typeOf: (r) => SP.find((p) => p[0] === r)?.[1],
        getAll: () => ({ flights: log, planes: SP, kinds: KN }),
        setAll: (B, only) => {
          log = B.flights;
          if (!only) {
            SP = B.planes;
            KN = B.kinds;
          }
          stow('pwLog', log);
          see();
          return true;
        },
      });
      ed.list();
      $('tland').onclick = async () => {
        const n = Book.number($('tflight').value) || 'AC856',
          f = V.tfrom || 'YYZ',
          t = $('tcode').value.toUpperCase() || 'LHR',
          d = new Date(),
          m = Book.merge(log, [
            Book.flight([
              d.getFullYear() * 1e4 + (d.getMonth() + 1) * 100 + d.getDate(),
              'C-SAMP',
              f,
              t,
              'B789',
              (kmOf(f, t) / 850) * 60 + 25,
              n,
            ]),
          ]);
        log = m.log;
        stow('pwLog', log);
        see();
        await ed.list();
        say(
          m.added
            ? `${n} landed and wrote itself in. The real one uses the plane's actual tail number and time in the air.`
            : `${n} is already in there today, so it wasn't written twice.`,
        );
      };
      const sp = (i) => {
        slow = !i;
        mark('sp', i);
        $('spn').textContent = i
          ? 'Smoother than the real screen will be.'
          : `Paced to match a simulation of the real chip: about ${opt.fps[0]} frames a second, ${opt.fps[1]} in close-up.`;
      };
      chips('sp', ['Like the real screen', 'Smooth'], sp);
      sp(0);
      const draw = (t) => {
        shades(t);
        const p = X.tick((t - start + 1000) | 0);
        g.putImageData(
          new ImageData(new Uint8ClampedArray(X.memory.buffer, p, 272 * 480 * 4), 272, 480),
          0,
          0,
        );
      };
      X.calm(matchMedia('(prefers-reduced-motion:reduce)').matches ? 1 : 0);
      X.hour(T[(hr = 3)][1]); // open at sunset, with a plane low over the city
      moon();
      mark('h', 3);
      mark('mo', 0);
      X.weather(0);
      mark('wx', 0);
      mark('pl', 0);
      draw(start);
      show(A[0]);
      const loop = (t) => {
        requestAnimationFrame(loop);
        if (again && t > again) nap();
        if (zz || t - last < (slow ? 1000 / opt.fps[shut ? 1 : 0] : 33) - 6) return;
        last = t;
        if (!listOn && t - start > upd) {
          if (board) {
            upd += 2000;
            write(BD[board]());
            X.rows();
          } else {
            upd += 5000;
            const f = cur;
            if (f[2] !== 'SLEI') {
              f[7] = Math.max(1000, f[7] + (f[4] === 'YYZ' ? -1 : 1) * 100 * ((Math.random() * 4) | 0));
              f[8] += ((Math.random() * 7) | 0) - 3;
            }
            load(f);
            X.update();
          }
        }
        draw(t);
      };
      requestAnimationFrame(loop);
    },
  );
}
