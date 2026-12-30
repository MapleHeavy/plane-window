// Plane Window for your phone. The picture comes from planewindow.c, the same code the desk screen runs.
// This file does what main.cpp and net.h do there: finds the planes, picks one, and keeps the logbook.
(async () => {
  'use strict';
  const W = 272,
    BRD = 250,
    K = 3,
    $ = (i) => document.getElementById(i),
    now = () => Date.now() / 1000;
  const EVERY = 30; // seconds between looks. Every look from every phone counts against the site's daily limit
  const DEF = {
    place: '',
    radius: 15,
    alerts: true,
    chime: false,
    pilot: false,
    shade: 0,
    wx: '',
    dim: true,
    sleepOn: false,
    sleepFrom: '23:00',
    sleepTo: '07:00',
    wake: 5,
    quiet: 'clock',
    big: 'ALL OFF',
    line: 'NOTHING ABOVE',
    tripFlight: '',
    tripFrom: '',
    tripTo: '',
    tripCity: '',
    tripDate: '',
    tripTime: '',
    tripTrack: true,
    tripDone: '',
    tripAsked: '',
    who: '',
    flight: '',
    date: '',
    time: '',
    fav: '',
  };
  const load0 = (k, d) => {
      try {
        return JSON.parse(localStorage['pwl.' + k]) ?? d;
      } catch {
        return d;
      }
    },
    keep = (k, v) => {
      try {
        localStorage['pwl.' + k] = JSON.stringify(v);
        return true;
      } catch {
        return false;
      }
    };
  const cfg = { ...DEF, ...load0('cfg', {}) },
    saveCfg = () => keep('cfg', cfg);
  let log = Book.tidy(load0('log', [])); // your flights, oldest first: [20250704, tail, from, to, type, minutes, flight number]. The rules for them are in book.js
  const seen = new Map(load0('seen', [])),
    kinds = load0('kinds', []); // reg: [type, times, first, last, special]   and   {t, r, n, f, s} in the order you got them
  let today = load0('today', {}),
    dirty = false,
    here = load0('here', null),
    city = '';

  // Phones come in different shapes, so there are three cuts of the same picture: regular, short and wide (a closed iPhone Duo), and one with a big sky for wide open screens.
  const CUT = { 48: 'planewindow3.wasm', 0: 'planewindow3-short.wasm', 145: 'planewindow3-tall.wasm' },
    engines = {};
  const engine = (tall) =>
    (engines[tall] ||= (async () => {
      const r = await fetch('/live/' + CUT[tall]);
      if (!r.ok) throw new Error(CUT[tall] + ' ' + r.status);
      const w = await WebAssembly.instantiate(await r.arrayBuffer(), {
          wasi_snapshot_preview1: new Proxy({}, { get: () => () => 0 }),
        }),
        e = w.instance.exports;
      e._initialize?.();
      e.init();
      return e;
    })().catch((e) => {
      delete engines[tall];
      throw e;
    }));
  const fit = () => {
    const p = getComputedStyle($('probe')),
      [t, r, b, l] = ['Top', 'Right', 'Bottom', 'Left'].map((k) => parseFloat(p['padding' + k]) || 0),
      w = innerWidth - l - r,
      h = innerHeight - Math.max(t, 6) - b,
      side = w > h,
      rail = r >= 70 ? 'railr' : l >= 70 ? 'raill' : ''; // rail: the Duo keeps its clock in a strip down one side
    return side
      ? { side, rail, tall: ((h - 16) / ((w - 34) / 2)) * W > 330 ? 145 : 48 }
      : { side, rail, tall: w / h < 0.545 ? 48 : 0 };
  };
  let X = await engine(fit().tall),
    H = 528,
    SKY = 250;
  const using = (e, f) => {
    const was = X;
    X = e;
    try {
      return f();
    } finally {
      X = was;
    }
  };
  const put = (p, s, n) => {
    const u = new Uint8Array(X.memory.buffer, p, n);
    u.fill(0);
    s = String(s ?? '')
      .normalize('NFD')
      .toUpperCase();
    let j = 0;
    for (let i = 0; i < s.length && j < n - 1; i++) {
      const c = s.charCodeAt(i);
      if (c < 127) u[j++] = c;
    }
  };
  const str = (p, n = 24) => {
    const u = new Uint8Array(X.memory.buffer, p, n);
    let s = '';
    for (const c of u) {
      if (!c) break;
      s += String.fromCharCode(c);
    }
    return s;
  };
  const stage = (f) => {
    const p = X.flight(),
      d = new DataView(X.memory.buffer),
      I = (o, v) => d.setInt32(p + o, Math.round(v || 0), true);
    put(p, f.cs, 10);
    put(p + 10, f.t, 6);
    put(p + 16, f.from, 4);
    put(p + 20, f.to, 4);
    put(p + 24, f.fc, 16);
    put(p + 40, f.tc, 16);
    I(56, f.alt);
    I(60, f.kts);
    I(64, f.hdg);
    d.setFloat32(p + 68, f.km || 0, true);
    I(72, f.brg);
    put(p + 76, f.r, 12);
    I(88, f.built);
    I(92, f.built ? new Date().getFullYear() - f.built : 0);
    I(96, f.seen);
    put(p + 100, f.flew, 12);
    put(p + 112, f.flewOn, 14);
    I(128, f.times);
    I(132, f.rare);
    put(p + 136, f.cat, 4);
    I(140, f.em);
    I(144, f.lifer);
    I(148, f.mach);
    I(152, f.vs);
    put(p + 156, f.sq, 5);
    I(164, f.fav);
  };
  const typeName = (t) => (stage({ t }), str(X.tname())),
    typeSize = (t) => (stage({ t }), X.tsize()),
    icao = (s) => (stage({ cs: s }), str(X.icao())),
    realType = (t, r, cs) => {
      t = (t || '').toUpperCase();
      if (!t || !X.fixtype) return t;
      stage({ t, r, cs });
      return str(X.fixtype());
    }; // the plane lists get some types wrong

  // ---- words and numbers -------------------------------------------------------------------------
  const p2 = (n) => String(n).padStart(2, '0'),
    DOW = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'],
    MON = ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'],
    WIND = ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW'],
    R = Math.PI / 180;
  const kmTo = (a, b, c, d) =>
      12742 *
      Math.asin(
        Math.sqrt(
          Math.sin(((c - a) * R) / 2) ** 2 +
            Math.cos(a * R) * Math.cos(c * R) * Math.sin(((d - b) * R) / 2) ** 2,
        ),
      ),
    bearing = (a, b, c, d) =>
      (Math.atan2(
        Math.sin((d - b) * R) * Math.cos(c * R),
        Math.cos(a * R) * Math.sin(c * R) - Math.sin(a * R) * Math.cos(c * R) * Math.cos((d - b) * R),
      ) /
        R +
        360) %
      360;
  const dayText = (d) => `${DOW[d.getDay()]} ${d.getDate()} ${MON[d.getMonth()]}`,
    dm = (t) => {
      const d = new Date(t * 1000);
      return p2(d.getDate()) + ' ' + MON[d.getMonth()];
    },
    hm = (t) => {
      const d = new Date(t * 1000);
      return p2(d.getHours()) + ':' + p2(d.getMinutes());
    },
    dayKey = () => new Date().toLocaleDateString('en-CA'),
    hours = (m) => (((m + 3) / 60) | 0) + '.' + ((((m + 3) % 60) / 6) | 0),
    mins = (s) => +s.slice(0, 2) * 60 + +s.slice(3, 5);
  const clean = (s) =>
      String(s || '')
        .toUpperCase()
        .replace(/[^A-Z0-9-]/g, ''),
    localAt = (date, time) => {
      const [y, m, d] = date.split('-').map(Number),
        [h, i] = (time || '0:0').split(':').map(Number);
      return new Date(y, m - 1, d, h, i) / 1000;
    };
  // A flight time is on the clock at the airport it leaves from, so use that airport's zone if we know it
  const airTime = (date, time, port) => {
    const [y, m, d] = date.split('-').map(Number),
      [h, i] = (time || '0:0').split(':').map(Number);
    stage({ from: port });
    return X.utc(Date.UTC(y, m - 1, d, h, i) / 1000) >>> 0 || localAt(date, time);
  };
  const get = async (u, ms = 12000) => {
    try {
      const r = await fetch(u, { signal: AbortSignal.timeout(ms), cache: 'no-store' });
      return {
        code: r.status,
        j: r.status === 200 || r.status === 404 ? await r.json().catch(() => null) : null,
      };
    } catch {
      return { code: -1, j: null };
    }
  };

  // ---- where you are -------------------------------------------------------------------------------
  let geoSay = '',
    geoAt = 0;
  const setHere = (la, lo, how) => {
    const far = !here || kmTo(here.la, here.lo, la, lo) > 2;
    here = { la, lo, how };
    keep('here', here);
    if (far) {
      nextSky = nextWx = nextMetar = 0;
      sky.cur = null;
      city = '';
    }
  };
  const locate = async () => {
    geoAt = now();
    const m = /^\s*(-?\d+(?:\.\d+)?)\s*,\s*(-?\d+(?:\.\d+)?)/.exec(cfg.place);
    if (m) {
      geoSay = 'Using the spot you typed.';
      return setHere(+m[1], +m[2], 'typed');
    }
    if (cfg.place) {
      const { j } = await get(
          'https://geocoding-api.open-meteo.com/v1/search?count=1&name=' + encodeURIComponent(cfg.place),
        ),
        r = j?.results?.[0];
      if (r) {
        geoSay = `Using ${r.name}${r.admin1 ? ', ' + r.admin1 : ''}.`;
        setHere(r.latitude, r.longitude, 'typed');
        city = r.name.toUpperCase();
        return;
      }
      geoSay = `Couldn't find ${cfg.place}.`;
    }
    const g = await new Promise((ok) =>
      navigator.geolocation
        ? navigator.geolocation.getCurrentPosition(
            (p) => ok(p.coords),
            (e) => ok(e),
            { timeout: 15000, maximumAge: 300000 },
          )
        : ok(null),
    );
    if (g?.latitude !== undefined) {
      geoSay = "Using your phone's location.";
      return setHere(g.latitude, g.longitude, 'phone');
    }
    if (!here || here.how === 'net') {
      const { j } = await get('https://ipwho.is/');
      if (j?.success) {
        geoSay = `Guessing ${j.city} from your internet connection. Turn on location, or type your city.`;
        setHere(j.latitude, j.longitude, 'net');
      } else geoSay = "Can't tell where you are. Type your city.";
    } else geoSay = 'Location is off, so this is the last place it knew.';
    if (!here) say(geoSay);
  };

  // ---- weather, and the airport's own report -------------------------------------------------------
  let wx = { code: 0, temp: null },
    metar = null,
    metarAsked = false;
  const weather = async () => {
    const { j } = await get(
        `https://api.open-meteo.com/v1/forecast?latitude=${here.la.toFixed(2)}&longitude=${here.lo.toFixed(2)}&current=weather_code,temperature_2m&timezone=auto`,
      ),
      c = j?.current?.weather_code;
    if (c === undefined) return false;
    wx = {
      temp: Math.round(j.current.temperature_2m),
      code:
        c >= 95
          ? 5
          : (c >= 71 && c <= 77) || c === 85 || c === 86
            ? 3
            : (c >= 51 && c <= 67) || (c >= 80 && c <= 82)
              ? 2
              : c === 45 || c === 48
                ? 4
                : c === 3
                  ? 1
                  : 0,
    };
    X.weather(skyWx());
    return true;
  };
  // the airport can see a thunderstorm before the forecast does
  const skyWx = () =>
    metar && /THUNDER/.test(metar.what) && metar.km < 60 && now() - metar.at < 5400 ? 5 : wx.code;
  const WORDS = [
    ['TS', 'THUNDERSTORM'],
    ['FZRA', 'FREEZING RAIN'],
    ['FZDZ', 'ICY DRIZZLE'],
    ['PL', 'ICE PELLETS'],
    ['GR', 'HAIL'],
    ['+SN', 'HEAVY SNOW'],
    ['BLSN', 'BLOWING SNOW'],
    ['-SN', 'LIGHT SNOW'],
    ['SHSN', 'SNOW SHOWERS'],
    ['SN', 'SNOW'],
    ['+RA', 'HEAVY RAIN'],
    ['-RA', 'LIGHT RAIN'],
    ['SHRA', 'SHOWERS'],
    ['RA', 'RAIN'],
    ['DZ', 'DRIZZLE'],
    ['FZFG', 'ICY FOG'],
    ['FG', 'FOG'],
    ['BR', 'MIST'],
    ['FU', 'SMOKE'],
    ['HZ', 'HAZE'],
  ];
  const fetchMetar = async () => {
    let best = null;
    for (const r of cfg.wx ? [0] : [0.5, 1.5, 4]) {
      const q = r / Math.max(0.2, Math.cos(here.la * R)),
        { code, j } = await get(
          '/api/metar?format=json&' +
            (cfg.wx
              ? 'ids=' + cfg.wx
              : `bbox=${[here.la - r, here.lo - q, here.la + r, here.lo + q].map((v) => v.toFixed(1)).join(',')}`),
        );
      if (code !== 200 && code !== 204) return false;
      for (const o of j || []) {
        if (typeof o.lat !== 'number' || typeof o.wspd !== 'number' || o.visib == null || !o.fltCat) continue;
        const km = kmTo(here.la, here.lo, o.lat, o.lon);
        if (!best || km < best.km) best = { ...o, km };
      }
      if (best) break;
    }
    metarAsked = true;
    if (!best) {
      metar = null;
      return true;
    }
    const o = best,
      full = (o.name || '')
        .split(',')[0]
        .toUpperCase()
        .replace(/ (INTL|ARPT|AIRPORT|RGNL|MUNI).*/, ''),
      v = o.visib,
      solid = (o.clouds || []).find((c) => /BKN|OVC|OVX/.test(c.cover)),
      cl = solid || (o.clouds || []).find((c) => typeof c.base === 'number'),
      raw = (o.rawOb || '').split(' RMK')[0],
      at = raw.indexOf(o.icaoId);
    metar = {
      id: o.icaoId,
      km: o.km,
      name: full.length > 14 && full.includes('/') ? full.split('/')[1] : full,
      kts: o.wspd,
      gust: o.wgst || 0,
      dir: typeof o.wdir === 'number' ? o.wdir : null,
      vis: typeof v === 'string' ? v : v < 3 && v % 1 ? v.toFixed(1) : v.toFixed(0),
      base: cl ? cl.base : null,
      what: (WORDS.find((w) => (o.wxString || '').includes(w[0])) || [, ''])[1],
      cat: o.fltCat,
      temp: typeof o.temp === 'number' ? Math.round(o.temp) : null,
      at: o.obsTime || 0,
      raw: raw
        .slice(at < 0 ? 0 : at + 4)
        .replace(/[$=]/g, '')
        .trim(),
    };
    if (!cfg.wx && !city) city = full.split('/')[0];
    return true;
  };

  // ---- the planes ------------------------------------------------------------------------------------
  const sky = { p: [], cur: null, ok: false, seq: 0, at: 0 },
    routes = new Map(),
    codes = new Map();
  let nextSky = 0,
    nextWx = 0,
    nextMetar = 0,
    nextEm = 0,
    nextTrack = 0,
    skyAt = 0,
    emg = null,
    curAt = 0;
  // Planes come from adsb.lol, by way of this site. One missed answer gets a second try before it counts.
  const ask = async (u) => {
    for (let i = 0; i < 2; i++) {
      if (i) await new Promise((r) => setTimeout(r, 1500));
      const { j } = await get('/api/lol/' + u);
      if (Array.isArray(j?.ac)) return j.ac;
    }
    return null;
  };
  const flownBy = (r) => {
    let w = null,
      n = 0;
    if (r)
      for (const f of log)
        if (f[1] === r) {
          w = f;
          n++;
        }
    return (
      w && {
        flew: `${w[0] % 100} ${MON[(((w[0] / 100) | 0) % 100) - 1]} ${p2(((w[0] / 1e4) | 0) % 100)}`,
        flewOn: `${w[2]}>${w[3]}`,
        times: n,
      }
    );
  };
  // 7700 emergency, 7600 dead radio, 7500 hijack. Pilots brush past them while turning the dial, so it has to still be there on a second look.
  const checkCode = (hex, sq) => {
    if (!cfg.alerts || !/^(7700|7600|7500)$/.test(sq)) return 0;
    const k = hex + sq,
      c = codes.get(k),
      t = now();
    if (!c || t - c.last > 180) {
      codes.set(k, { first: t, last: t });
      return 0;
    }
    c.last = t;
    return t - c.first >= 8 ? +sq : 0;
  };
  const liferNo = (f) => {
      const i = f.t ? kinds.findIndex((k) => k.t === f.t) : -1;
      return i >= 0 && kinds[i].r === f.r && now() - kinds[i].f < 3 * 3600 ? i + 1 : 0;
    },
    newType = (f) => kinds.length >= 25 && f.t && f.r && (!kinds.some((k) => k.t === f.t) || liferNo(f));
  const rank = (f) =>
    f.em ? 5 : f.rare === 3 || f.fav ? 4 : f.flew ? 3 : f.rare === 2 || f.lifer > 25 ? 2 : f.rare;
  const read = (o) => {
    if (typeof o.alt_baro !== 'number' || typeof o.lat !== 'number' || o.alt_baro < 150) return null;
    const y = +o.year || 0,
      f = {
        hex: o.hex || '',
        cs: (o.flight || '').trim().toUpperCase(),
        r: (o.r || '').toUpperCase(),
        t: (o.t || '').toUpperCase(),
        cat: o.category || '',
        sq: o.squawk || '',
        alt: o.alt_baro,
        kts: Math.round(o.gs || 0),
        hdg: o.track | 0,
        mach: Math.round((o.mach || 0) * 100),
        vs: o.baro_rate | 0,
        la: o.lat,
        lo: o.lon,
        km: kmTo(here.la, here.lo, o.lat, o.lon),
        brg: Math.round(bearing(here.la, here.lo, o.lat, o.lon)) % 360,
        built: y > 1930 && y <= new Date().getFullYear() ? y : 0,
      };
    f.cs ||= f.r || f.hex.toUpperCase();
    f.fav = cfg.fav && f.r === cfg.fav ? 1 : 0;
    f.t = realType(f.t, f.r, f.cs);
    f.em = checkCode(f.hex, f.sq);
    stage(f);
    f.rare = X.rarity();
    Object.assign(f, flownBy(f.r));
    return f;
  };
  const count = (f) => {
    if (!f.r) return;
    const t = now();
    if (today.day !== dayKey())
      today = {
        day: dayKey(),
        planes: 0,
        rides: 0,
        fresh: 0,
        lifers: 0,
        big: '-',
        size: 0,
        oldest: 0,
        far: '-',
        farKm: 0,
      };
    let s = seen.get(f.r);
    if (!s) {
      s = ['', 0, t, 0, 0];
      if (seen.size >= 4000) {
        let o = null;
        for (const [k, v] of seen) if (!o || v[3] < o[1]) o = [k, v[3]];
        seen.delete(o[0]);
      }
      seen.set(f.r, s);
    }
    if (t - s[3] > 3 * 3600) {
      const first = !s[1],
        newDay = first || new Date(s[3] * 1000).toLocaleDateString('en-CA') !== today.day;
      s[1]++;
      dirty = true;
      if (f.t && f.t !== 'ZZZZ' && !s[0]) {
        s[0] = f.t;
        let k = kinds.find((k) => k.t === f.t);
        if (!k && kinds.length < 400) {
          kinds.push((k = { t: f.t, r: f.r, n: 0, f: t, s: 0 }));
          today.lifers++;
        }
        if (k) {
          k.n++;
          if (f.rare) k.s = 1;
        }
      }
      if (f.rare || f.flew || f.em) s[4] = 1;
      if (newDay) {
        today.planes++;
        if (first) today.fresh++;
        if (f.flew) today.rides++;
        const z = typeSize(f.t);
        if (z > today.size) {
          today.size = z;
          today.big = typeName(f.t);
        }
        if (f.built && (!today.oldest || f.built < today.oldest)) today.oldest = f.built;
      }
    }
    s[3] = t;
    f.seen = s[1];
    f.lifer = liferNo(f);
  };
  const addRoute = async (f) => {
    if (!/^[A-Z]{3}\d/.test(f.cs)) return null;
    let r = routes.get(f.cs);
    if (r === undefined) {
      const { code, j } = await get('https://api.adsbdb.com/v0/callsign/' + f.cs, 8000);
      if (code !== 200 && code !== 404) return null;
      const q = j?.response?.flightroute;
      r =
        q?.origin?.iata_code && q?.destination?.iata_code
          ? {
              from: q.origin.iata_code,
              to: q.destination.iata_code,
              fc: q.origin.municipality,
              tc: q.destination.municipality,
              a: [q.origin.latitude, q.origin.longitude],
              b: [q.destination.latitude, q.destination.longitude],
            }
          : null;
      if (routes.size > 200) routes.clear();
      routes.set(f.cs, r);
    }
    // a listed route can be last season's. If the plane is nowhere near that path, don't show it
    if (!r || kmTo(...r.a, f.la, f.lo) + kmTo(f.la, f.lo, ...r.b) > kmTo(...r.a, ...r.b) * 1.35 + 250)
      return null;
    Object.assign(f, { from: r.from, to: r.to, fc: r.fc, tc: r.tc });
    return r;
  };
  const fetchSky = async () => {
    // The flight services only get your spot rounded to about a kilometre. Exact distances are worked out here on the phone.
    const la = here.la.toFixed(2),
      lo = here.lo.toFixed(2),
      nm = ((Math.max(cfg.radius, cfg.alerts ? 40 : 0) / 1.852) | 0) + 2,
      ac = await ask(`point/${la}/${lo}/${nm}`);
    skyAt = now();
    if (!ac) {
      sky.ok = false;
      return false;
    }
    let p = ac
      .map(read)
      .filter((f) => f && (f.km <= cfg.radius || f.em || f.fav || f.rare || f.flew || newType(f)))
      .sort((a, b) => a.km - b.km)
      .slice(0, 60);
    if (cfg.alerts && emg && now() - emg.at < 90 && !p.some((f) => f.hex === emg.f.hex)) p.push(emg.f);
    p.forEach(count);
    {
      const f = p.find((f) => f.fav);
      if (f) {
        favIn();
        stage(f);
        X.favlook(1, 1, f.la, f.lo, now() >>> 0);
        favOut();
      }
    } // your favourite is right here: a free look, and the live board is already calling it out
    let best = null;
    for (const f of p)
      if ((cfg.alerts || f.km <= cfg.radius) && (!best || (cfg.alerts && rank(f) > rank(best)))) best = f;
    const stay = sky.cur && p.find((f) => f.hex === sky.cur.hex);
    if (
      stay &&
      best &&
      stay !== best &&
      (!cfg.alerts || rank(stay) >= rank(best)) &&
      (best.km > stay.km * 0.6 || now() - curAt < 25)
    )
      best = stay; // don't flick between two neighbours
    if (pin) {
      const f = p.find((f) => f.hex === pin.hex);
      if (f && f !== best) await addRoute(f);
    }
    if (best) {
      const r = await addRoute(best);
      if (r)
        for (const [c, q] of [
          [r.from, r.a],
          [r.to, r.b],
        ]) {
          const k = kmTo(here.la, here.lo, ...q);
          if (k > (today.farKm || 0)) {
            today.farKm = k;
            today.far = c;
          }
        }
      if (sky.cur?.hex !== best.hex) curAt = now();
    }
    const nick = santa();
    if (nick) {
      count(nick);
      p.unshift(nick);
      if (!best || rank(best) < 5) {
        if (sky.cur?.hex !== nick.hex) curAt = now();
        best = nick;
      }
    }
    Object.assign(sky, { p, cur: best, ok: true, at: now() });
    sky.seq++;
    return true;
  };
  // One night a year, from four in the afternoon until two: four minutes out of every twelve, so the regular planes get a turn
  const santa = () => {
    const d = new Date(),
      h = d.getHours(),
      day = d.getMonth() * 100 + d.getDate();
    if (!((day === 1124 && h >= 16) || (day === 1125 && h < 2)) || d.getMinutes() % 12 > 3) return null;
    const f = {
      hex: 'santa',
      cs: 'HOHOHO',
      r: 'H0H-0H0',
      t: 'SLEI',
      cat: '',
      sq: '',
      alt: 1224,
      kts: 999,
      hdg: d.getMinutes() % 24 < 12 ? 250 : 70,
      mach: 0,
      vs: 0,
      la: here.la,
      lo: here.lo,
      km: 1,
      brg: 0,
      built: 0,
      em: 0,
      times: 0,
    };
    stage(f);
    f.rare = X.rarity();
    return f;
  };
  let turn = 0;
  const fetchEmergency = async () => {
    const up = emg && now() - emg.at < 90,
      code = up ? emg.f.em : [7700, 7600, 7700, 7500][turn++ & 3],
      ac = await ask('sqk/' + code);
    let near = 250;
    for (const o of ac || []) {
      if (typeof o.lat !== 'number' || kmTo(here.la, here.lo, o.lat, o.lon) > 250) continue;
      const f = read(o);
      if (f?.em && f.km <= near) {
        near = f.km;
        emg = { f, at: now() };
        nextSky = Math.min(nextSky, now() + 2);
      }
    }
  };

  // ---- your next flight, and following one -----------------------------------------------------------
  let tripSay = '',
    trk = null;
  const lookup = async (n) => {
    const { code, j } = await get('https://api.adsbdb.com/v0/callsign/' + n);
    return { code, r: j?.response?.flightroute };
  };
  const lookupTrip = async () => {
    tripSay = `Looking up ${cfg.tripFlight}...`;
    const { code, r } = await lookup(cfg.tripFlight);
    if (r?.origin?.iata_code) {
      Object.assign(cfg, {
        tripFrom: r.origin.iata_code,
        tripTo: r.destination.iata_code,
        tripCity: (r.destination.municipality || '').toUpperCase().slice(0, 14),
      });
      saveCfg();
      tripSay = `${cfg.tripFlight} goes from ${r.origin.municipality} to ${r.destination.municipality}.`;
    } else
      tripSay =
        code === 404 || code === 200
          ? `Couldn't find ${cfg.tripFlight}. Fill in the airports yourself.`
          : "Couldn't look that up right now. Save again to retry.";
    fillForm(true);
  };
  const newTrack = () => {
      trk = null;
      nextTrack = 0;
      keep('trk', null);
    },
    trackId = () => [cfg.flight, cfg.date, cfg.time, cfg.who].join(),
    ours = () => cfg.who === 'OUR FLIGHT',
    trackStart = () => (cfg.date ? airTime(cfg.date, cfg.time, trk?.from) - (cfg.time ? 3600 : 0) : 0),
    due = () => now() >= trackStart();
  const pad = (km) => Math.min(600, km * 4),
    left = (t) => Math.max(0, t.km - Math.max(0, now() - t.at) * t.kms),
    lands = (t) => {
      const l = left(t);
      return now() + l / t.kms + pad(l);
    };
  {
    const w = load0('trk', null);
    if (w?.id === trackId() && w.t?.f) trk = w.t;
  } // it was following something when you closed it
  const tripAt = () => airTime(cfg.tripDate, cfg.tripTime || '04:00', cfg.tripFrom),
    tripId = () => cfg.tripFlight + cfg.tripDate + cfg.tripTime;
  const handover = () => {
    // an hour before your own flight leaves, or 4 am if you gave no time, start following it
    if (!cfg.tripTrack || !cfg.tripFlight || !cfg.tripDate || cfg.flight) return;
    const from = tripAt() - (cfg.tripTime ? 3600 : 0),
      id = tripId();
    if (now() < from || now() > from + 20 * 3600 || cfg.tripDone === id) return;
    Object.assign(cfg, {
      flight: cfg.tripFlight,
      who: 'OUR FLIGHT',
      date: cfg.tripDate,
      time: cfg.tripTime,
      tripDone: id,
    });
    saveCfg();
    fillForm();
    newTrack();
  };
  // Your own flight goes in the logbook when it lands, with the plane and the hours. If it's already there, this only fills in the blanks.
  const landed = (t) => {
    t.logged = true;
    const mine = cfg.tripFlight === cfg.flight,
      r = Book.flight([
        cfg.date.replace(/-/g, ''),
        t.f.r,
        (mine && cfg.tripFrom) || t.from,
        (mine && cfg.tripTo) || t.to,
        t.f.t,
        t.upAt ? Math.max(1, (t.downAt - t.upAt) / 60) : 0,
        cfg.flight,
      ]);
    if (!r) return;
    const m = Book.merge(log, [r]);
    if (m.added || m.filled) {
      setLog(m.log);
      say(`${r[6]} is in your logbook.`);
    }
  };
  const fetchTrack = async () => {
    const me = trackId(),
      no = cfg.flight;
    let t = trk;
    if (!t) {
      const { code, r } = await lookup(no);
      if (code !== 200 && code !== 404) return false;
      t = { cs: r?.callsign_icao || no, tail: false, km: 0, kms: 0.22, at: 0, f: {} };
      if (r?.origin?.iata_code && r?.destination?.iata_code)
        Object.assign(t, {
          route: true,
          from: r.origin.iata_code,
          to: r.destination.iata_code,
          city: r.destination.municipality,
          la: r.destination.latitude,
          lo: r.destination.longitude,
          a: r.origin.latitude,
          b: r.origin.longitude,
        });
      else if (/-|^N\d/.test(no)) t.tail = true;
      else if (/^..\d/.test(no)) {
        const a = icao(no);
        if (a) t.cs = a + no.slice(2);
      }
    }
    if (trackId() !== me) return true;
    trk = t;
    if (!due()) return true;
    const ac = await ask(`${t.tail ? 'reg' : 'callsign'}/${t.cs}`);
    if (!ac || trackId() !== me) return !!ac;
    const n = now(),
      o = ac.find((o) => typeof o.lat === 'number'),
      eta = t.at + t.km / t.kms + pad(t.km);
    if (t.up && !t.down && t.route && n > eta + 3 * 3600) {
      t.down = t.guess = true;
      t.downAt = eta;
    } // out of touch for hours after it was due, so anything using this number now is another day's flight
    else if (o && !(t.down && n - t.downAt > 1800)) {
      const gs = o.gs || 0,
        away = t.route ? kmTo(o.lat, o.lon, t.la, t.lo) : 0,
        up = typeof o.alt_baro === 'number' && gs > 60,
        ty = realType(o.t, (o.r || '').toUpperCase(), (o.flight || '').trim().toUpperCase()),
        v =
          away > 250 && o.alt_baro < 25000
            ? Math.max(gs, /^(DH8|AT)/.test(ty) ? 330 : 440)
            : Math.max(gs, 120),
        kms = (v * 1.852) / 3600;
      if (up && !t.up) {
        const gone = t.a === undefined ? 0 : kmTo(t.a, t.b, o.lat, o.lon),
          at = n - gone / kms - pad(gone);
        if (cfg.date && t.a !== undefined && at < (cfg.time ? trackStart() - 7200 : trackStart() - 5400))
          return true;
        t.upAt = at;
      } // it left before yours did: that's the one before, still on its way
      t.f = {
        cs: t.tail ? o.r : t.cs,
        t: ty || t.f.t || '',
        r: (o.r || '').toUpperCase() || t.f.r || '',
        alt: up ? o.alt_baro : 0,
        kts: Math.round(gs),
        hdg: o.track | 0,
      };
      if (up) Object.assign(t, { kms, up: true, ground: false, down: false, guess: false });
      else {
        t.ground = true;
        if (t.up && !t.down && (!t.route || away < 40)) {
          t.down = true;
          t.downAt = n;
        }
      }
      t.km = away;
      t.at = n;
    } else if (!o && t.up && !t.down) {
      const gone = n - t.at;
      if (t.route && t.km < 60 && t.f.alt < 12000 && gone > 300) {
        t.down = true;
        t.downAt = t.at + t.km / t.kms;
      } else if (t.route && left(t) <= 0 && gone > t.km / t.kms + 1800) {
        t.down = t.guess = true;
        t.downAt = eta;
      }
    }
    if (t.down && !t.logged && ours()) landed(t);
    if ((t.down && n - t.downAt > 4 * 3600) || (!t.up && ours() && n > trackStart() + 30 * 3600)) {
      Object.assign(cfg, { flight: '', who: '', date: '', time: '' });
      saveCfg();
      fillForm();
      newTrack();
    } else keep('trk', { id: me, t });
    return true;
  };
  // Your phone was probably in airplane mode, so if a trip has come and gone and isn't in the logbook, ask.
  const missing = () => {
    if (
      !cfg.tripFlight ||
      !cfg.tripDate ||
      cfg.tripAsked === tripId() ||
      (trk && ours() && trk.up && !trk.down)
    )
      return null;
    const t = tripAt() + (cfg.tripTime ? 0 : 20 * 3600),
      r = Book.flight([cfg.tripDate.replace(/-/g, ''), '', cfg.tripFrom, cfg.tripTo, '', 0, cfg.tripFlight]);
    if (!r || now() < t + (r[2] && r[3] ? kmOf(r[2], r[3]) / 850 : 6) * 3600 + 5400 || now() > t + 60 * 86400)
      return null;
    if (ours() && trk?.f.r && cfg.flight === cfg.tripFlight) {
      r[1] = Book.code(trk.f.r, 10);
      r[4] = trk.f.t;
    }
    return log.some((x) => Book.same(x, r)) ? null : r;
  };
  const kmOf = (a, b) => {
    stage({ from: a, to: b });
    return X.km();
  };

  // ---- your favourite plane, wherever it is ------------------------------------------------------------
  // One tail number, asked after every few minutes. What counts as taking off and landing is decided in planewindow.c, the same as on the desk screen.
  // Its notes are 72 bytes that live here between visits, and get handed to whichever cut of the picture is up before anything is asked of them.
  let favB = load0('fav', null),
    nextFav = 0,
    favPop = null; // favPop: its board has taken over for a minute and a half, and what to go back to
  const zone = () => -new Date().getTimezoneOffset() * 60;
  const favIn = () => {
    const u = new Uint8Array(X.memory.buffer, X.fav(), 72);
    u.fill(0);
    if (Array.isArray(favB) && favB.length === 72) u.set(favB);
    put(X.favreg(), cfg.fav, 12);
    X.favset();
  };
  const favOut = () => {
    favB = [...new Uint8Array(X.memory.buffer, X.fav(), 72)];
    keep('fav', favB);
  };
  const favGet = () => {
    favIn();
    const p = X.fav(),
      d = new DataView(X.memory.buffer);
    return {
      reg: str(p),
      type: str(p + 12),
      cs: str(p + 18),
      near: str(p + 28),
      from: str(p + 32),
      to: str(p + 36),
      air: d.getUint8(p + 40),
      seen: d.getUint32(p + 60, true),
      since: d.getUint32(p + 64, true),
    };
  };
  const setFav = (v) => {
    cfg.fav = Book.code(v, 10);
    saveCfg();
    nextFav = 0;
    favPop = null;
    favIn();
    favOut();
    pageUp = pageUp === 'start' ? pageUp : '';
  }; // a different tail starts blank
  const favSay = () => (cfg.fav ? (favIn(), str(X.favsay(now() >>> 0, zone()), 120)) : '');
  const favEvent = () => {
    if (paper || dark || mode === 'fav' || sky.cur?.em) return;
    favPop = { until: now() + 90, back: mode };
    mode = 'fav';
    pageUp = '';
  }; // it doesn't butt in on the logbook, the list or an emergency
  const fetchFav = async () => {
    const reg = cfg.fav,
      ac = await ask('reg/' + reg);
    if (!ac || cfg.fav !== reg) return !!ac;
    const o = ac.find((o) => (o.r || '').toUpperCase() === reg && typeof o.lat === 'number'),
      n = now() >>> 0; // only the tail we asked for, and only if they know where it is
    if (!o) {
      favIn();
      const ev = X.favlook(0, 0, 0, 0, n);
      favOut();
      if (ev) favEvent();
      return true;
    }
    const gs = o.gs || 0,
      air = typeof o.alt_baro === 'number' && gs > 60,
      cs = (o.flight || '').trim().toUpperCase() || reg,
      t = realType(o.t, reg, cs);
    favIn();
    stage({ cs, t, r: reg, alt: air ? o.alt_baro : 0, kts: Math.round(gs), hdg: o.track | 0 });
    const ev = X.favlook(1, air ? 1 : 0, o.lat, o.lon, n);
    favOut();
    if (ev) favEvent();
    if (air && !favGet().from) {
      const q = { cs, la: o.lat, lo: o.lon };
      if ((await addRoute(q)) && cfg.fav === reg && favGet().cs === cs) {
        put(X.fav() + 32, q.from, 4);
        put(X.fav() + 36, q.to, 4);
        favOut();
      }
    } // its route, for the flight number it's using
    return true;
  };

  // ---- the boards --------------------------------------------------------------------------------------
  const MODES = ['live', 'clock', 'airport', 'recap', 'logbook', 'trip', 'track', 'fav', 'sign'],
    NAMES = [
      'Live planes',
      'Clock',
      'Airport',
      'Daily recap',
      'Logbook',
      'Next flight',
      'Track a flight',
      'Favourite plane',
      'Your sign',
    ];
  let mode = 'live',
    paper = '',
    pageUp = '',
    shown = '',
    pin = null,
    listed = [],
    bk = { t: 0, p: 0, n: 1 },
    shelf = [],
    modeAt = 0,
    typeUp = '';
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
  const BOARD = {
    clock: () => {
      const d = new Date();
      return [
        ' ' + hm(now()),
        dayText(d),
        city,
        wx.temp === null ? '' : `${wx.temp}C ${['CLEAR', 'CLOUDY', 'RAIN', 'SNOW', 'FOG', 'STORM'][wx.code]}`,
        cfg.pilot ? p2(d.getUTCHours()) + p2(d.getUTCMinutes()) + ' ZULU' : '',
        sky.ok || !here ? '' : 'NO SIGNAL',
      ];
    },
    airport: () => {
      const m = metar,
        a = Math.floor(now() / 6) % 2;
      if (eggOn()) {
        const d = new Date(),
          n = Math.floor(
            (Date.UTC(d.getFullYear(), d.getMonth(), d.getDate()) - Date.UTC(2022, 1, 27)) / 864e5,
          );
        return [
          'RA82078',
          'ANTONOV AN-124',
          'STUCK AT YYZ',
          'SINCE FEB 2022',
          n + ' DAYS',
          a ? 'AND COUNTING' : `BILL ${((n * 1065.6) / 1e6).toFixed(2)}M`,
        ];
      }
      if (!m)
        return metarAsked
          ? [cfg.wx || 'NO WX', 'NO REPORT', cfg.wx ? 'CHECK THE CODE' : 'NEAR YOU']
          : ['AIRPORT', 'GETTING THE', 'WEATHER'];
      if (cfg.pilot) {
        const w = wrap(m.raw),
          k = w.length > 5 && a ? 5 : 0;
        return [m.id, ...w.slice(k, k + 5)];
      }
      const d = m.dir === null ? 'ANY' : WIND[(((m.dir + 22) / 45) | 0) & 7];
      return [
        m.id,
        m.name,
        !m.kts ? 'WIND CALM' : m.gust ? `WIND ${d} ${m.kts}G${m.gust}` : `WIND ${d} ${m.kts}KT`,
        `VIS ${m.vis} MILE${m.vis === '1' ? '' : 'S'}`,
        m.what && a ? m.what : m.base === null ? 'SKY CLEAR' : m.base ? `CLOUD ${m.base}FT` : 'CLOUD ON DECK',
        a || m.temp === null ? 'AT ' + hm(m.at) : m.cat.padEnd(7) + (m.temp + 'C').padStart(4),
      ];
    },
    recap: () => {
      const t = today.day === dayKey() ? today : { planes: 0, fresh: 0, rides: 0, big: '-', far: '-' };
      return [
        'TODAY',
        t.planes + ' PLANES',
        'BIG ' + t.big,
        t.lifers && Math.floor(now() / 5) % 2
          ? `${t.lifers} LIFER${t.lifers > 1 ? 'S' : ''}`
          : t.oldest
            ? 'OLDEST ' + t.oldest
            : 'NEW TO YOU ' + t.fresh,
        'FARTHEST ' + t.far,
        'MY RIDES ' + t.rides,
      ];
    },
    trip: () => {
      if (!cfg.tripDate || (!cfg.tripTo && !cfg.tripFlight)) return ['NO TRIP', 'ADD ONE WITH', 'THE GEAR'];
      const at = airTime(cfg.tripDate, cfg.tripTime, cfg.tripFrom),
        d = new Date(localAt(cfg.tripDate) * 1000),
        n = new Date(),
        m = Math.floor((at - now()) / 60),
        D = Math.round(
          (new Date(d.getFullYear(), d.getMonth(), d.getDate()) -
            new Date(n.getFullYear(), n.getMonth(), n.getDate())) /
            864e5,
        );
      return [
        cfg.tripTo ? `${cfg.tripFrom}>${cfg.tripTo}` : cfg.tripFlight,
        cfg.tripFlight || 'YOUR FLIGHT',
        cfg.tripCity,
        dayText(d),
        ...(cfg.tripTime
          ? m > 0
            ? ['DEPARTS IN', `${(m / 1440) | 0}D ${p2(((m / 60) | 0) % 24)}H ${p2(m % 60)}M`]
            : ['HAVE FUN', '']
          : D > 1
            ? ['DEPARTS IN', D + ' DAYS']
            : D >= 0
              ? ['DEPARTS', D ? 'TOMORROW' : 'TODAY']
              : ['HAVE FUN', '']),
      ];
    },
    track: () => {
      if (!cfg.flight) return ['TRACK', 'ADD A FLIGHT', 'WITH THE GEAR'];
      const k = trk,
        n = now(),
        a = Math.floor(n / 5) % 2;
      if (!k) return [cfg.flight, cfg.who || 'TRACKING', '', '', 'LOOKING', 'IT UP'];
      let b = k.route ? 'TO ' + k.city : 'ROUTE UNKNOWN',
        e = '',
        g = '';
      if (k.up && !k.down && a) {
        const s = ((n - k.at) / 60) | 0;
        b =
          s >= 4
            ? s < 100
              ? `NO SIGNAL ${s}M`
              : `NO SIGNAL ${(s / 60) | 0}H`
            : cfg.pilot && k.f.alt >= 18000
              ? `FL${String(Math.round(k.f.alt / 100)).padStart(3, '0')}   ${k.f.kts}KT`
              : `${String(k.f.alt).padStart(5)}FT ${String(k.f.kts).padStart(3)}KT`;
      }
      if (!due()) {
        e = 'FLIES';
        g = dayText(new Date(trackStart() * 1000));
      } else if (k.down) {
        [e, g] =
          k.logged && a
            ? ['SAVED IN', 'YOUR LOGBOOK']
            : k.guess
              ? ['SHOULD BE', 'DOWN BY NOW']
              : ['LANDED', 'AT ' + hm(k.downAt)];
      } else if (!k.up) [e, g] = k.ground ? ['ON THE', 'GROUND'] : ['NOT UP YET', ''];
      else if (k.ground) [e, g] = ['ON THE', 'GROUND'];
      else if (k.route) {
        const l = left(k),
          t = lands(k),
          m = Math.round((t - n) / 60);
        e = cfg.pilot ? Math.round(l / 1.852) + 'NM TO GO' : Math.round(l) + 'KM TO GO';
        g = a ? (m >= 60 ? `IN ${(m / 60) | 0}H ${p2(m % 60)}M` : `IN ${m} MIN`) : 'LANDS ' + hm(t);
      } else e = 'IN THE AIR';
      return [
        k.route ? `${k.from}>${k.to}` : cfg.flight,
        cfg.who || 'TRACKING',
        b,
        cfg.flight.padEnd(Math.max(cfg.flight.length + 1, 14 - (k.f.t || '').length)) + (k.f.t || ''),
        e,
        g,
      ];
    },
    fav: () => {
      if (!cfg.fav) return ['NO FAVE', 'PICK A PLANE', 'WITH THE GEAR'];
      favIn();
      X.favrows(now() >>> 0, zone(), cfg.pilot ? 1 : 0);
      return [0, 1, 2, 3, 4, 5].map((i) => str(X.text() + i * 16, 16));
    },
    sign: () => [cfg.big, cfg.line],
    start: () => ['ONE SEC', here ? 'LOOKING UP' : 'FINDING OUT', here ? '' : 'WHERE YOU ARE'],
  };
  const rimOf = () => (!metar ? 0 : { VFR: 0x2fcf6a, MVFR: 0x3a7bff, IFR: 0xff3b30 }[metar.cat] || 0xe052e0),
    write = (r) => {
      for (let i = 0; i < 6; i++) put(X.text() + i * 16, r[i] ?? '', 16);
    };
  // Easter egg: tap the Pearson weather board. A Volga-Dnepr An-124 landed there on 27 Feb 2022, hours before Canada shut its sky to Russian planes, and never left.
  // The airport said in 2022 it bills 74 cents a minute to park, so the tab is that rate times the days.
  let egg = 0;
  const eggOn = () => egg > now() && /^C?YYZ$/.test(cfg.wx);
  const showPage = (n) => {
    write(BOARD[n]());
    const e = n === 'airport' && eggOn(),
      g = n === 'fav' && cfg.fav ? favGet() : null,
      plane = (n === 'trip' && cfg.tripTo) || (n === 'track' && trk?.f.t) || g?.type || e,
      ty = e ? 'egg' : n === 'track' ? trk?.f.t || '' : g ? g.type : '';
    if (pageUp !== n || typeUp !== ty) {
      typeUp = ty;
      if (plane)
        stage(
          e
            ? { cs: 'VDA1', r: 'RA-82078', t: 'A124', hdg: 250 }
            : n === 'track'
              ? trk.f
              : g
                ? { cs: g.cs || g.reg, t: g.type, r: g.reg, hdg: 250 }
                : { cs: (icao(cfg.tripFlight) || 'ACA') + '1', t: 'B789', hdg: 200 },
        );
      write(BOARD[n]());
      X.page(plane ? 1 : 0);
      pageUp = n;
      shown = '';
    } else X.rows();
    X.rim(n === 'airport' ? rimOf() : 0);
    frame(n === 'airport' ? '#' + rimOf().toString(16).padStart(6, '0') : '');
  };
  // Sideways, paper gets its own engine: the logbook opens as a two-page spread, and the list takes the board's half.
  let P = null;
  const leafs = () => (side ? P : X),
    needPaper = async () => {
      if (side) {
        P ||= await engine(0);
        P.flat(1);
      }
      return true;
    };
  const unlist = () => {
      if (paper) {
        leafs().unlist();
        paper = '';
        sizes();
      }
    },
    go = async (m) => {
      unlist();
      mode = m;
      modeAt = now();
      pageUp = '';
      favPop = null;
      if (m === 'logbook') {
        try {
          await needPaper();
        } catch {
          say("The logbook didn't load. Try again in a second.");
          return go('live');
        }
        if (mode !== m || paper) return;
        paper = 'log';
        sizes();
        openBook(bk.t);
      }
      step(true);
    };
  const openList = async () => {
    try {
      await needPaper();
    } catch {
      return;
    }
    if (paper || mode === 'logbook') return;
    paper = 'list';
    sizes();
    modeAt = now();
    using(leafs(), () => {
      listed = sky.p.slice(0, X.listmax());
      listed.forEach((f, i) => {
        stage(f);
        X.put(i);
      });
      X.list(listed.length);
      if (side) {
        X.tick(performance.now() | 0, 1);
        gb.putImageData(image(480), 0, 0);
      }
    });
  };
  let mapSeen = 0; // the sighting the map shows
  const openFavMap = async () => {
    try {
      await needPaper();
    } catch {
      return;
    }
    if ((paper && paper !== 'map') || mode !== 'fav') return;
    if (!paper) modeAt = now();
    paper = 'map';
    sizes();
    mapSeen = favGet().seen;
    using(leafs(), () => {
      favIn();
      X.pilot(cfg.pilot ? 1 : 0);
      X.favmap(now() >>> 0);
      if (side) {
        X.tick(performance.now() | 0, 1);
        gb.putImageData(image(480), 0, 0);
      }
    });
    if (!side) redraw = true;
  };
  // What each column sorts by, and which ones start at the newest or biggest. It remembers the last one you picked for each section.
  const COLS = [
      [(r) => r[0], (r) => r[4], (r) => r[1], (r) => r[2], (r) => r[3], (r) => r[5]],
      [(s) => s[1][2], (s) => s[1][0], (s) => s[0], (s) => s[1][1], (s) => s[1][3]],
      [(k) => k.no, (k) => k.f, (k) => k.t, (k) => typeName(k.t), (k) => k.n],
    ],
    BIG = [
      [1, 0, 0, 0, 0, 1],
      [1, 0, 0, 1, 1],
      [0, 1, 0, 0, 1],
    ];
  const sorts = [0, 1, 2].map((t) => {
    const [c, d] = load0('sort', [])[t] || [];
    return COLS[t][c] ? [c, d ? 1 : 0] : [0, 0];
  });
  const restock = (t) => {
    shelf =
      t > 2
        ? []
        : Book.order(
            [
              log,
              t === 1 ? [...seen].filter((s) => s[1][1]) : [],
              kinds.map((k, i) => ({ ...k, no: i + 1 })),
            ][t],
            COLS[t][sorts[t][0]],
            sorts[t][1],
          );
  };
  const openBook = (t) => {
      restock(t);
      book(t, t < 3 && !sorts[t][0] && !sorts[t][1] ? -1 : 0);
    },
    sortBy = (c) => {
      const s = sorts[bk.t];
      if (s[0] === c) s[1] ^= 1;
      else {
        s[0] = c;
        s[1] = BIG[bk.t][c];
      }
      keep('sort', sorts);
      restock(bk.t);
      book(bk.t, 0);
    }; // in date order it opens at the newest page, like a real one
  const book = (t, p) => {
    const N = leafs().logmax(),
      n = t === 3 ? 2 : Math.max(1, Math.ceil(shelf.length / N));
    bk.t = t;
    bk.n = side ? Math.ceil(n / 2) * 2 : n;
    if (p < 0 || p >= bk.n) p = n - 1;
    bk.p = side ? (p -= p % 2) : p;
    using(leafs(), () => {
      leaf(t, p, shelf, N);
      if (!side) return;
      for (const g of [ga, gb]) {
        if (g === gb) leaf(t, p + 1, shelf, N);
        X.tick(performance.now() | 0, 1);
        g.putImageData(image(480), 0, 0);
      }
    });
    if (!side) redraw = true;
  };
  const chart = (p) => {
    const L = log.slice(-3000),
      a = X.hops(),
      v = new DataView(X.memory.buffer);
    L.forEach((r, i) => {
      const q = a + i * 18;
      put(q, r[2], 4);
      put(q + 4, r[3], 4);
      put(q + 8, r[6], 8);
      v.setUint16(q + 16, r[5], true);
    });
    X.map(L.length, p);
  };
  const leaf = (t, p, A, N) => {
    if (t === 3) return chart(p);
    const at = p * N,
      L = A.slice(at, at + N),
      sum = (a) => a.reduce((x, r) => x + r[5], 0),
      year = (t) => new Date(t * 1000).getFullYear(),
      [sc, sd] = sorts[t];
    const span = (f) => {
        const y = L.map(f);
        return [Math.min(...y), Math.max(...y)];
      },
      yr = span((r) => (t === 0 ? (r[0] / 1e4) | 0 : year(t === 1 ? r[1][2] : r.f))),
      y2 = t === 1 ? span((r) => year(r[1][3])) : yr,
      col = t === 2 ? 1 : 0;
    // out of date order, a page can jump between years, so those say JUL '24 instead of the day
    const dt = (d, m, y, many) => (many ? `${MON[m]} '${p2(y % 100)}` : p2(d) + ' ' + MON[m]),
      un = (s, c, q) => {
        const d = new Date(s * 1000);
        return dt(d.getDate(), d.getMonth(), d.getFullYear(), q[0] !== q[1] && sc !== c && !(t === 2 && !sc));
      };
    const C = L.map((r) =>
      t === 0
        ? [
            dt(r[0] % 100, (((r[0] / 100) | 0) % 100) - 1, (r[0] / 1e4) | 0, yr[0] !== yr[1] && sc),
            r[4],
            r[1],
            r[2],
            r[3],
            r[5] ? hours(r[5]) : '',
          ]
        : t === 1
          ? [un(r[1][2], 0, yr), r[1][0], r[0], 'X' + r[1][1], un(r[1][3], 4, y2), '']
          : [r.no, un(r.f, col, yr), r.t, typeName(r.t), r.n, ''],
    );
    for (let r = 0; r < N; r++)
      for (let c = 0; c < 6; c++) put(X.cells() + (r * 6 + c) * 16, C[r]?.[c] ?? '', 16);
    let v, w;
    if (t === 0) {
      const h = sum(A);
      w = ['THIS PAGE', 'BROUGHT FORWARD', h ? 'TOTAL HOURS' : 'TOTAL FLIGHTS'];
      v = h ? [hours(sum(L)), hours(sum(A.slice(0, at))), hours(h)] : [L.length, at, A.length];
    } else if (t === 1) {
      const top = A.reduce((a, b) => (!a || b[1][1] > a[1][1] ? b : a), null);
      w = ['DIFFERENT PLANES', 'SIGHTINGS', 'MOST OFTEN'];
      v = [A.length, A.reduce((x, r) => x + r[1][1], 0), top ? `${top[0]} X${top[1][1]}` : ''];
    } else {
      const big = A.reduce((a, b) => (!a || typeSize(b.t) > typeSize(a.t) ? b : a), null);
      w = ['TYPES SPOTTED', 'BIGGEST', 'NEWEST'];
      v = [A.length, big ? typeName(big.t) : '', kinds.length ? typeName(kinds.at(-1).t) : ''];
    }
    if (A.length && !L.length) v = ['', '', '']; // the blank page at the back of the book
    [
      ...w,
      ...v,
      !L.length ? '' : yr[0] === yr[1] ? yr[0] : p2(yr[0] % 100) + '/' + p2(yr[1] % 100),
      A.length || p ? '' : t ? 'WAITING FOR THE FIRST PLANE.' : 'ADD YOURS WITH THE PENCIL.',
    ].forEach((s, i) => put(X.words() + i * 32, s, 32));
    X.log(
      t,
      p,
      bk.n,
      L.length,
      L.reduce((m, r, i) => ((t === 1 ? r[1][4] : t === 2 ? r.s : 0) ? m | (1 << i) : m), 0),
      sc,
      sd,
    );
  };
  const setLog = (L) => {
    log = L;
    const ok = keep('log', log);
    for (const f of sky.p) {
      f.flew = f.flewOn = '';
      f.times = 0;
      Object.assign(f, flownBy(f.r));
    }
    if (paper === 'log' && bk.t % 3 === 0) {
      restock(bk.t);
      book(bk.t, Math.min(bk.p, bk.n - 1));
    }
    return ok;
  };
  let glowNow = '';
  const frame = (c) => {
      if (c === glowNow) return;
      glowNow = c;
      const g = $('glass');
      g.dataset.g = c.startsWith('#') ? 'on' : c;
      g.style.setProperty('--g', c.startsWith('#') ? c : 'transparent');
    },
    frameOf = (f) =>
      f.em
        ? 'em'
        : f.t === 'SLEI'
          ? 'xmas'
          : f.fav
            ? '#ff5fa2'
            : f.flew
              ? '#ffc21a'
              : f.rare === 3
                ? 'rainbow'
                : f.rare === 2
                  ? '#9fe6ff'
                  : f.rare
                    ? '#ff3b30'
                    : f.lifer
                      ? '#46e08c'
                      : '';

  // A special plane is close enough to see: blink, buzz if the phone can, and play the cabin chime if it's on
  let looked = '',
    audio = null;
  const chime = () => {
      audio ||= new (window.AudioContext || window.webkitAudioContext)();
      audio.resume();
      [659, 523].forEach((hz, i) => {
        const o = audio.createOscillator(),
          g = audio.createGain(),
          at = audio.currentTime + i * 0.45;
        o.frequency.value = hz;
        g.gain.setValueAtTime(0.25, at);
        g.gain.exponentialRampToValueAtTime(0.001, at + 1.2);
        o.connect(g).connect(audio.destination);
        o.start(at);
        o.stop(at + 1.2);
      });
    },
    lookUp = () => {
      X.look();
      $('glass').classList.add('look');
      setTimeout(() => $('glass').classList.remove('look'), 2400);
      navigator.vibrate?.([200, 100, 200]);
      if (cfg.chime && audio) chime();
    };
  // phones only allow sound after a touch
  addEventListener('pointerup', () => {
    if (!cfg.chime) return;
    audio ||= new (window.AudioContext || window.webkitAudioContext)();
    audio.resume();
  });
  // what the window should be showing right now
  let seq = 0,
    emptyAt = 0,
    nextPage = 0,
    called = '',
    calledFor = 0,
    soon = false,
    off = false,
    liveAt = 0,
    liveF = null;
  const step = (force) => {
    const t = now(),
      fresh = sky.seq !== seq;
    seq = sky.seq;
    let f = sky.cur;
    if (pin) {
      if (t - pin.at > 60 || f?.em) pin = null;
      else f = sky.p.find((q) => q.hex === pin.hex) || f;
    }
    if (f) emptyAt = 0;
    else emptyAt ||= t;
    if (fresh && f && cfg.alerts && rank(f) >= 2 && (called !== f.hex || rank(f) > calledFor)) {
      called = f.hex;
      calledFor = rank(f);
      if (rank(f) === 5 ? mode !== 'live' || paper : mode !== 'live' && !paper && mode !== 'track') {
        unlist();
        mode = 'live';
        pageUp = '';
      }
    }
    if (trk?.up && !trk.down) {
      if (!off) {
        off = true;
        if (cfg.who === 'OUR FLIGHT' && !paper) {
          mode = 'track';
          pageUp = '';
        }
      }
      if (!trk.ground && trk.route && lands(trk) - t < 1800) {
        if (!soon) {
          soon = true;
          unlist();
          mode = 'track';
          pageUp = '';
        }
      } else soon = false;
    } else if (!trk?.up) off = soon = false;
    if (favPop && (mode !== 'fav' || t > favPop.until)) {
      if (mode === 'fav') {
        mode = favPop.back;
        pageUp = '';
      }
      favPop = null;
    } // your favourite's minute and a half is up
    {
      const on = mode === 'live' && !paper && sh === 'up' && !!f?.r && f.hex !== 'santa';
      liveF = on ? f : null;
      document.body.classList.toggle('star', on);
      if (on) $('star').classList.toggle('on', f.r === cfg.fav);
    } // the star only shows with a plane that has a tail to remember
    if (mode === 'logbook' && !paper) return; // still opening
    if (paper) {
      if (paper === 'map' && (!cfg.fav || t - modeAt > 120)) {
        unlist();
        pageUp = '';
      } else if (paper === 'map') {
        if (favGet().seen !== mapSeen) openFavMap();
      } else if (t - modeAt > (paper === 'log' ? 180 : 30)) {
        const was = paper;
        unlist();
        if (was === 'log') {
          mode = 'live';
          pageUp = '';
        }
      }
      return;
    }
    if (mode === 'live') {
      if (f) {
        if (force || pageUp || shown !== f.hex) {
          pageUp = '';
          shown = f.hex;
          stage(f);
          X.show();
          frame(frameOf(f));
          liveAt = t;
        } else if (fresh) {
          stage(f);
          X.update();
          frame(frameOf(f));
        } else if (glowNow && !f.em && !f.flew && !f.fav && f.rare !== 3 && t - liveAt > 14) frame('');
        if (cfg.alerts && rank(f) >= 1 && f.km <= 10 && looked !== f.hex) {
          looked = f.hex;
          lookUp();
        }
      } else if (force || t - emptyAt > 45 || !shown) {
        const n = !sky.at && t - bootAt < 25 ? 'start' : cfg.quiet;
        if (pageUp !== n || t >= nextPage) {
          showPage(n);
          nextPage = t + 2;
        }
      }
    } else if (force || !pageUp || t >= nextPage) {
      showPage(mode);
      nextPage = t + 1;
    }
  };

  // ---- the shade and sleep ------------------------------------------------------------------------------
  // It starts down. Your tap to open it is also what lets the page ask to stay awake.
  let sh = 'shut',
    shAt = 0,
    shFrom = 1,
    pos = 1,
    dark = false,
    wakeUntil = 0,
    forced = false,
    opened = false,
    shText = 'TAP TO OPEN',
    bootAt = now();
  const shade = (s) => {
      sh = s;
      shAt = performance.now();
      shFrom = pos;
    },
    napTime = () => {
      if (!cfg.sleepOn) return false;
      const d = new Date(),
        m = d.getHours() * 60 + d.getMinutes(),
        a = mins(cfg.sleepFrom),
        b = mins(cfg.sleepTo);
      return a < b ? m >= a && m < b : a > b && (m >= a || m < b); // the same time twice means never
    };
  const words = (s) => {
    if (shText !== s) shText = s;
    put(X.words() + 8 * 32, shText, 32);
  };
  const shades = (t) => {
    if (sh === 'falling' || sh === 'rising') {
      pos = X.smove(sh === 'falling' ? 1 : 0, shFrom, Math.max(0, t - shAt) | 0);
      if (sh === 'falling' && pos >= 1) shade('shut');
      else if (sh === 'rising' && pos <= 0) sh = 'up';
    }
    const nap = opened && !(wakeUntil > now()) && (forced || napTime());
    if (forced && napTime()) forced = false;
    if (nap && !dark && paper && side) {
      unlist();
      if (mode === 'logbook') mode = 'live';
      pageUp = shown = '';
    }
    if (nap && !dark) {
      if (sh === 'up' || sh === 'rising') {
        words('GOOD NIGHT');
        shade('falling');
      } else if (sh === 'shut' && t - shAt > 700) {
        dark = true;
        $('off').classList.add('on');
      }
    } else if (!nap && opened && (dark || sh === 'shut' || sh === 'falling')) {
      if (dark) nextSky = 0;
      dark = false;
      $('off').classList.remove('on');
      const h = new Date().getHours();
      words(h >= 4 && h < 12 ? 'GOOD MORNING' : 'HELLO AGAIN');
      shade('rising');
    }
    X.shade(pos);
  };
  const wakeUp = () => {
    forced = false;
    wakeUntil = napTime() ? now() + cfg.wake * 60 : 0;
  };
  let lock = null,
    lockSay = '';
  const stayAwake = async () => {
    if (!navigator.wakeLock) {
      lockSay = "This phone can't keep the screen on for web apps. It needs iOS 18.4 or later.";
      return;
    }
    try {
      if (!lock || lock.released) lock = await navigator.wakeLock.request('screen');
      lockSay = '';
    } catch {
      lockSay = "Your phone didn't let it stay awake. Low Power Mode can do that.";
    }
  };
  const open = () => {
    opened = true;
    navigator.storage?.persist?.().catch(() => {});
    setTimeout(wonder, 2500);
    bootAt = now();
    stayAwake();
    locate();
    if (napTime()) wakeUp();
  };

  // ---- drawing ---------------------------------------------------------------------------------------------
  const A = $('a'),
    B = $('b'),
    ga = A.getContext('2d', { alpha: false }),
    gb = B.getContext('2d', { alpha: false });
  let side = null,
    redraw = true,
    last = 0;
  const image = (h) =>
    new ImageData(new Uint8ClampedArray(X.memory.buffer, X.pixels(), W * K * h * K * 4), W * K, h * K);
  const sizes = () => {
    const spread = side && paper === 'log',
      page = side && (paper === 'list' || paper === 'map');
    document.body.classList.toggle('spread', spread);
    document.body.classList.toggle('page', page);
    document.body.classList.toggle('log', paper === 'log');
    const size = (c, h) => {
      c.width = W * K;
      c.height = h * K;
    };
    size(A, spread ? 480 : side ? SKY : H);
    size(B, spread || page ? 480 : BRD);
    redraw = true;
  };
  const still = matchMedia('(prefers-reduced-motion:reduce)');
  let shape = '',
    laying = 0;
  const layout = async () => {
    const f = fit(),
      id = JSON.stringify(f);
    if (id === shape) return;
    const n = ++laying;
    let e;
    try {
      e = await engine(f.tall);
    } catch {
      return;
    }
    if (n !== laying || id === shape) return;
    const inLog = mode === 'logbook';
    unlist();
    shape = id;
    X = e;
    H = 480 + f.tall;
    SKY = 202 + f.tall;
    side = f.side;
    const c = document.body.classList;
    c.toggle('side', side);
    c.toggle('big', side && f.tall === 145);
    for (const r of ['railr', 'raill']) c.toggle(r, f.rail === r);
    $('glass').style.setProperty('--rows', side ? SKY : H);
    for (const b of ['gear', 'pen', 'star']) $(b).style.setProperty('--rows', side ? SKY : H);
    X.flat(side ? 1 : 0);
    X.pilot(cfg.pilot ? 1 : 0);
    X.shadecolour(+cfg.shade || 0);
    X.weather(skyWx());
    X.calm(still.matches ? 1 : 0);
    words(shText);
    X.shade(pos);
    hourAt = 0;
    sizes();
    pageUp = shown = '';
    if (!opened) {
      write(['PLANE', 'WINDOW']);
      X.page(0);
    } else if (inLog) go('logbook');
    else step(true);
    if (side) setTimeout(() => side && needPaper().catch(() => {}), 5000);
  };
  const draw = (t) => {
    shades(t);
    if (side && paper === 'log') return;
    const board = X.tick(t | 0, redraw ? 1 : 0);
    redraw = false;
    const im = image(H);
    if (side) {
      ga.putImageData(im, 0, 0, 0, 0, W * K, SKY * K);
      if (board && !paper) gb.putImageData(im, 0, -SKY * K, 0, SKY * K, W * K, BRD * K);
    } else ga.putImageData(im, 0, 0, 0, 0, W * K, (board ? H : SKY) * K);
  };
  let hourAt = 0,
    fitAt = 0,
    wxUp = -1;
  const loop = (t) => {
    requestAnimationFrame(loop);
    if (t - fitAt > 1000) {
      fitAt = t;
      layout();
    }
    const gap = dark ? 1000 : sh !== 'up' ? 24 : mode === 'live' && shown && !paper ? 30 : 60;
    if (t - last < gap || document.hidden) return;
    last = t;
    if (t - hourAt > 20000 || !hourAt) {
      hourAt = t || 1;
      const d = new Date(),
        h = d.getHours() + d.getMinutes() / 60;
      X.hour(h);
      if (here) X.moon(now() >>> 0, here.la, here.lo);
      if (skyWx() !== wxUp) X.weather((wxUp = skyWx()));
      $('dim').classList.toggle('on', cfg.dim && (h >= 20.5 || h < 6.5));
    }
    if (opened) step(false);
    if (dark) {
      shades(t);
      return;
    }
    draw(t);
  };

  // ---- network, one thing at a time -----------------------------------------------------------------------
  let slow = 0;
  const net = async () => {
    for (;;) {
      await new Promise((r) => setTimeout(r, 400));
      if (document.hidden || !opened) continue;
      const t = now();
      // nobody has answered for two minutes, so those planes are long gone
      if (sky.p.length && t - sky.at > 120 + EVERY) Object.assign(sky, { p: [], cur: null });
      try {
        if (cfg.flight && t >= nextTrack) {
          const ok = await fetchTrack();
          nextTrack = now() + (!ok ? 45 : mode === 'track' && !dark && trk?.up && !trk.down ? 20 : 90);
        }
        handover();
        if (cfg.fav && t >= nextFav && t - skyAt > 2 && (dark || !here || nextSky - t > 2)) {
          const ok = await fetchFav();
          favIn();
          const w = X.favwait(now() >>> 0);
          nextFav = now() + (!ok ? 60 : mode === 'fav' && !dark ? Math.min(w, 60) : w);
        } // between looks at the sky, so the two never land in the same second
        if (!cfg.place && t - geoAt > 600) await locate();
        if (!here) continue;
        // the next try is set first, so an answer that makes no sense can't hold up the planes
        if (t >= nextWx) {
          nextWx = t + 120;
          if (await weather()) nextWx = now() + 900;
        }
        if (dark) continue;
        if (t >= nextMetar) {
          nextMetar = t + 90;
          if (await fetchMetar()) nextMetar = now() + 600;
        }
        if (now() >= nextSky) {
          const ok = await fetchSky();
          slow = ok ? 0 : Math.min(slow * 2 + 10, 300);
          nextSky = now() + EVERY + slow;
        } else if (cfg.alerts && t >= nextEm && t - skyAt > 2 && nextSky - t > 2) {
          await fetchEmergency();
          const hot = (emg && now() - emg.at < 90) || [...codes.values()].some((c) => now() - c.last < 60);
          nextEm = now() + (hot ? 15 : 60);
        }
      } catch (e) {
        console.error(e);
        nextSky = Math.max(nextSky, now() + 10);
      }
      if (dirty && now() - savedAt > 60) save();
    }
  };
  let savedAt = 0;
  const save = () => {
    savedAt = now();
    dirty = false;
    keep('seen', [...seen]);
    keep('kinds', kinds);
    keep('today', today);
  };

  // ---- touch -----------------------------------------------------------------------------------------------------
  let dn = null;
  const at = (e) => {
    const c = e.currentTarget,
      b = c.getBoundingClientRect();
    return {
      x: ((e.clientX - b.left) / b.width) * W,
      y: ((e.clientY - b.top) / b.height) * (c.height / K) + (c === B && !paper ? SKY : 0),
    };
  };
  for (const c of [A, B]) {
    c.addEventListener('touchstart', (e) => e.preventDefault(), { passive: false });
    c.onpointerdown = (e) => {
      if (dn) return;
      c.setPointerCapture?.(e.pointerId);
      const p = at(e);
      dn = { ...p, x0: p.x, y0: p.y, c, m: 0, t: performance.now(), id: e.pointerId };
      const me = dn;
      if (paper === 'log' && !bk.t)
        setTimeout(() => {
          if (dn !== me || me.m > 8 || paper !== 'log' || bk.t) return;
          const i = leafs().logrow((me.y0 * K) | 0),
            r = i < 0 ? null : shelf[(bk.p + (c === B ? 1 : 0)) * leafs().logmax() + i];
          if (r) {
            dn = null;
            edit(r);
          }
        }, 520);
    }; // press and hold a flight to change it
    c.onpointermove = (e) => {
      if (dn?.id !== e.pointerId) return;
      const p = at(e),
        d = p.x - dn.x,
        v = p.y - dn.y0;
      dn.m += Math.abs(d) + Math.abs(p.y - dn.y) / 4;
      dn.x = p.x;
      dn.y = p.y;
      const top = dn.c === A && dn.y0 < 110;
      if (!opened) return;
      if (dn.pull || (top && !paper && sh === 'up' && v > 14 && v > Math.abs(p.x - dn.x0) * 1.25)) {
        dn.pull = true;
        sh = 'held';
        words('GOOD NIGHT');
        pos = Math.min(0.97, Math.max(0.02, p.y / (side ? SKY : H)));
      } else if (dn.y0 < SKY && !paper) X.drag(d);
    };
    c.onpointercancel = () => {
      if (dn?.pull) shade('rising');
      dn = null;
    };
    c.onpointerup = (e) => {
      if (dn?.id !== e.pointerId) return;
      const d = dn,
        w = d.x - d.x0;
      dn = null;
      hint();
      if (d.pull) {
        if (pos > 0.45) {
          forced = true;
          wakeUntil = 0;
          shade('falling');
        } else shade('rising');
        return;
      }
      if (!opened) return open();
      if (sh === 'shut' || sh === 'falling') return wakeUp();
      if (wakeUntil) wakeUntil = now() + cfg.wake * 60;
      const tap = d.m < 14 && performance.now() - d.t < 900;
      if (Math.abs(w) > 40 && (d.y0 >= SKY || paper)) {
        const N = MODES.length,
          dir = w < 0 ? 1 : -1;
        let i = MODES.indexOf(paper === 'list' ? 'live' : mode);
        do i = (i + dir + N) % N;
        while ((MODES[i] === 'track' && !cfg.flight) || (MODES[i] === 'fav' && !cfg.fav));
        go(MODES[i]);
        const on = MODES.filter((m) => (m !== 'track' || cfg.flight) && (m !== 'fav' || cfg.fav));
        if (!paper) X.dots(on.indexOf(MODES[i]), on.length);
        return;
      } // no flight to track or no favourite, no board for it
      if (!tap) return;
      if (paper === 'list') {
        const f = side && d.c === A ? null : listed[leafs().hit((d.y * K) | 0)];
        unlist();
        mode = 'live';
        pageUp = '';
        if (f) {
          pin = { hex: f.hex, at: now() };
          nextSky = Math.min(nextSky, now() + 1);
        }
        return step(true);
      }
      if (paper === 'map') {
        unlist();
        pageUp = '';
        return step(true);
      }
      if (paper === 'log') {
        const z = d.c.getBoundingClientRect().width / W,
          y = d.y >= 62 && d.y < 62 + 44 / z ? Math.min(d.y, 90) : d.y,
          h = leafs().loghit((d.x * K) | 0, (y * K) | 0);
        modeAt = now();
        if (h >= 10) sortBy(h - 10);
        else if (h < 4) {
          if (h !== bk.t) openBook(h);
        } else {
          const p = bk.p + (side ? (d.c === B ? 2 : -2) : h === 5 ? 1 : -1);
          if (p >= 0 && p < bk.n) book(bk.t, p);
        }
        return;
      }
      if (d.y0 < SKY) X.zoom();
      else if (mode === 'airport' && !eggOn() && ((egg = now() + 15), eggOn())) step(true);
      else if (mode === 'fav' && cfg.fav && favGet().seen) openFavMap();
      else {
        egg = 0;
        openList();
      }
    };
  } // a second tap puts the weather back and opens the list
  $('off').onclick = wakeUp;
  $('star').onclick = () => {
    const f = liveF;
    if (!f?.r) return;
    const was = cfg.fav === f.r;
    setFav(was ? '' : f.r);
    f.fav = was ? 0 : 1;
    shown = '';
    step(true);
    say(was ? `${f.r} isn't your favourite any more.` : `${f.r} is your favourite plane now.`);
  };
  for (const k of ['touchend', 'click'])
    addEventListener(
      k,
      () => {
        if (opened && (!lock || lock.released)) stayAwake();
      },
      { passive: true },
    ); // iPhones only count some touches as permission

  // ---- settings ----------------------------------------------------------------------------------------------------
  const F = $('f'),
    sheet = $('sheet');
  let sayT = 0;
  const say = (s) => {
    const e = $('say');
    (document.querySelector('dialog[open]') || document.body).append(e);
    e.textContent = s;
    e.classList.add('on');
    clearTimeout(sayT);
    sayT = setTimeout(() => e.classList.remove('on'), 4000);
  };
  const status = () => {
    $('s-loc').textContent = geoSay || (here ? '' : 'It asks for your location when you open the shade.');
    $('s-trip').textContent = tripSay;
    $('s-air').textContent = metar
      ? `Using ${metar.id}, ${metar.km.toFixed(0)} km away.`
      : metarAsked && cfg.wx
        ? 'No report from that one. It needs the 4 letter code, like CYYZ.'
        : '';
    $('s-log').textContent = log.length
      ? `${log.length} flights, ${hours(log.reduce((x, r) => x + r[5], 0))} hours.`
      : 'No flights yet. Add one, or bring in a file.';
    $('s-seen').textContent = seen.size
      ? `${seen.size} planes and ${kinds.length} types spotted so far.`
      : '';
    $('s-wake').textContent = lockSay;
    $('s-fav').textContent = favSay();
    $('s-track').textContent = !cfg.flight
      ? ''
      : !trk
        ? `Looking up ${cfg.flight}...`
        : !due()
          ? 'Waiting for the day of the flight.'
          : trk.down
            ? trk.guess
              ? 'It should be down by now, but nobody saw it land.'
              : 'It has landed' +
                (trk.logged ? " and it's in your logbook" : '') +
                '. This clears itself in a few hours.'
            : trk.up
              ? trk.route
                ? `${Math.round(left(trk))} km from ${trk.to}, landing around ${hm(lands(trk))}.`
                : "In the air. The route isn't listed, so there's no landing time."
              : `Can't see ${cfg.flight} in the air yet. If it has left, try the tail number instead.`;
    $('s-now').textContent = !here
      ? ''
      : !sky.at
        ? 'Looking for planes...'
        : !sky.ok
          ? "Can't reach the flight data right now. It keeps trying."
          : sky.cur
            ? `Showing ${sky.cur.cs}, ${sky.cur.km.toFixed(0)} km away. ${sky.p.length} nearby.`
            : 'Nothing overhead right now.';
  };
  const fillForm = (tripOnly) => {
    for (const e of F.elements)
      if (e.name && (!tripOnly || /^trip(From|To|City)$/.test(e.name))) {
        if (e.type === 'checkbox') e.checked = cfg[e.name];
        else e.value = cfg[e.name];
      }
    status();
  };
  $('modes').innerHTML = NAMES.map((n, i) => `<button type="button" data-m="${i}">${n}</button>`).join('');
  $('modes').onclick = (e) => {
    const m = e.target.dataset.m;
    if (m === undefined) return;
    sheet.close();
    if (!opened) open();
    go(MODES[m]);
  };
  $('gear').onclick = () => {
    hint();
    fillForm();
    sheet.showModal();
    sheet.scrollTop = 0;
  };
  $('done').onclick = () => sheet.close();
  sheet.onclick = (e) => {
    if (e.target === sheet) sheet.close();
  };
  setInterval(() => {
    if (sheet.open) status();
  }, 1000);
  F.onsubmit = (e) => e.preventDefault();
  F.onchange = (e) => {
    const el = e.target,
      k = el.name;
    if (!k) return;
    const was = { ...cfg };
    let v = el.type === 'checkbox' ? el.checked : typeof DEF[k] === 'number' ? +el.value : el.value.trim();
    if (/^(tripFlight|flight|wx|tripFrom|tripTo)$/.test(k)) v = clean(v);
    if (k === 'fav') v = Book.code(v, 10);
    if (/^(big|line|who|tripCity)$/.test(k)) v = v.toUpperCase();
    cfg[k] = v;
    if (el.type !== 'checkbox' && el.type !== 'date' && el.type !== 'time') el.value = v;
    if (k === 'time' && v && !cfg.date) cfg.date = F.elements.date.value = dayKey();
    saveCfg();
    if (k === 'place') {
      city = '';
      locate().then(status);
    }
    if (k === 'pilot') {
      X.pilot(v ? 1 : 0);
      shown = '';
    }
    if (k === 'shade') X.shadecolour(v);
    if (k === 'wx') {
      metar = null;
      metarAsked = false;
      nextMetar = 0;
    }
    if (k === 'dim') hourAt = 0;
    if (k === 'chime' && v) chime();
    if (/^(radius|alerts)$/.test(k)) nextSky = 0;
    if (/^(flight|date|time)$/.test(k)) newTrack();
    if (k === 'fav') setFav(v);
    if (k === 'tripFlight' && v !== was.tripFlight) {
      cfg.tripFrom = cfg.tripTo = cfg.tripCity = '';
      saveCfg();
      fillForm(true);
      if (v) lookupTrip();
      else tripSay = '';
    }
    pageUp = pageUp === 'start' ? pageUp : '';
    status();
  };
  // the flight editor and backups, in its own page. logedit.js draws it
  const mine = $('mine'),
    spotRows = () => [...seen].filter((s) => s[1][1]).map(([r, s]) => [r, ...s]),
    editor = LogEdit($('ed'), {
      share: true,
      say,
      km: kmOf,
      typeOf: (r) => seen.get(r)?.[0] || log.findLast((x) => x[1] === r && x[4])?.[4],
      live: async (n, cs) => {
        const c = cs || (/^..\d/.test(n) && icao(n) ? icao(n) + n.slice(2) : n),
          a = await ask('callsign/' + c),
          o = a?.find((o) => o.r);
        return o && { r: o.r.toUpperCase(), t: realType(o.t, o.r.toUpperCase(), c) };
      },
      getAll: () => ({
        flights: log,
        planes: spotRows(),
        kinds: kinds.map((k) => [k.t, k.r, k.n, k.f, k.s]),
        fav: cfg.fav,
      }),
      setAll: (B, only) => {
        if (B.fav && B.fav !== cfg.fav) {
          setFav(B.fav);
          fillForm();
        } // a backup can bring your favourite plane with it
        if (!only) {
          seen.clear();
          for (const [r, ...s] of B.planes) seen.set(r, s);
          kinds.length = 0;
          for (const [t, r, n, f, s] of B.kinds) kinds.push({ t, r, n, f, s });
          retype();
          save();
          if (paper === 'log') {
            restock(bk.t);
            book(bk.t, 0);
          }
        }
        const ok = setLog(B.flights);
        status();
        return ok;
      },
    });
  // planes spotted before their type was known to be wrong get the right one, and the life list follows
  const retype = () => {
    const F = Book.retype(
      [...seen].map(([r, s]) => [r, ...s]),
      kinds.map((k) => [k.t, k.r, k.n, k.f, k.s]),
      (r, t) => realType(t, r, ''),
    );
    if (!F.changed) return;
    for (const [r, ...s] of F.planes) seen.set(r, s);
    kinds.length = 0;
    for (const [t, r, n, f, s] of F.kinds) kinds.push({ t, r, n, f, s });
    dirty = true;
  };
  const edit = (r, fresh) => {
    hint();
    if (sheet.open) sheet.close();
    r ? editor.form(r, fresh) : editor.list();
    if (!mine.open) mine.showModal();
    mine.scrollTop = 0;
  };
  $('pen').onclick = $('book').onclick = () => edit();
  $('plus').onclick = () => edit([0, '', '', '', '', 0, ''], true);
  $('mdone').onclick = () => mine.close();
  mine.onclick = (e) => {
    if (e.target === mine) mine.close();
  };
  for (const d of [sheet, mine]) d.addEventListener('close', () => document.body.append($('say'))); // a message outlives the page it was on
  const wonder = () => {
    const r = missing();
    if (!r) return;
    const [y, m, d] = cfg.tripDate.split('-').map(Number);
    $('ask-q').textContent =
      `Did you take ${r[6]}${cfg.tripCity ? ' to ' + cfg.tripCity.toLowerCase().replace(/\b\w/g, (c) => c.toUpperCase()) : ''} on ${d} ${MON[m - 1][0] + MON[m - 1].slice(1).toLowerCase()}?`;
    $('ask').classList.add('on');
    $('ask-y').onclick = () => {
      asked();
      edit(r, true);
    };
  };
  const asked = () => {
    cfg.tripAsked = tripId();
    saveCfg();
    $('ask').classList.remove('on');
  };
  $('ask-n').onclick = asked;
  const sure = (id, go2) => {
    const b = $(id),
      s = b.textContent;
    b.onclick = () => {
      if (!b.dataset.s) {
        b.dataset.s = 1;
        b.textContent = 'Tap again to erase';
        setTimeout(() => {
          delete b.dataset.s;
          b.textContent = s;
        }, 4000);
        return;
      }
      delete b.dataset.s;
      b.textContent = s;
      go2();
      status();
    };
  };
  sure('clr', () => setLog([]));
  sure('clr2', () => {
    seen.clear();
    kinds.length = 0;
    today = {};
    save();
    if (paper === 'log') openBook(bk.t);
  });

  // ---- go ------------------------------------------------------------------------------------------------------------
  const standalone = navigator.standalone || matchMedia('(display-mode: standalone)').matches,
    phone = /iPhone|iPad|iPod|Android/.test(navigator.userAgent),
    hint = () => $('add').classList.remove('on');
  if (phone && !standalone) $('add').classList.add('on');
  $('nope').onclick = hint;
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) {
      save();
      return;
    }
    if (opened) {
      stayAwake();
      if (now() - skyAt > 20) nextSky = 0;
      if (now() - geoAt > 300) geoAt = 0;
    }
    redraw = true;
    hourAt = 0;
  });
  addEventListener('pagehide', save);
  addEventListener('resize', layout);
  visualViewport?.addEventListener('resize', layout);
  await layout();
  retype();
  if (dirty) save();
  requestAnimationFrame(loop);
  net();
  document.body.classList.add('ready');
  if (/[?&]test/.test(location.search))
    window.__pw = {
      cfg,
      sky,
      seen,
      kinds,
      get log() {
        return log;
      },
      get trk() {
        return trk;
      },
      get fav() {
        return cfg.fav ? favGet() : null;
      },
      get favPop() {
        return favPop;
      },
      fetchFav,
      favSay,
      favTick: () => {
        nextFav = 0;
      },
      get mode() {
        return mode;
      },
      get paper() {
        return paper;
      },
      get metar() {
        return metar;
      },
      get dark() {
        return dark;
      },
      get today() {
        return today;
      },
      get sh() {
        return sh;
      },
      get shape() {
        return shape;
      },
      get bk() {
        return bk;
      },
      sorts,
      get shelf() {
        return shelf;
      },
      missing,
      wonder,
      fetchTrack,
      santa,
      skyWx,
      set metar(v) {
        metar = v;
      },
      moon: (...a) => {
        X.moon(...a);
      },
      moonat: (...a) => X.moonat(...a),
      hour: (h) => X.hour(h),
      wx: (c) => {
        wx.code = c;
        X.weather(skyWx());
      },
      handover,
      hops: () => X.hops(),
      airTime,
      get rows() {
        return H;
      },
      BOARD,
      go,
      tick: () => {
        nextSky = nextEm = 0;
      },
      em: () => {
        nextEm = 0;
      },
      codes,
    };
})().catch((e) => {
  document.getElementById('say').textContent = 'It did not load. Check your connection and open it again.';
  document.getElementById('say').classList.add('on');
  console.error(e);
});
