// The phone app is a web page, and browsers won't let a page ask these services directly.
// This passes the question along and nothing else. It keeps no log, and only knows the questions the app asks.
const UA = 'PlaneWindow/1.0 (+https://planewindow.app)',
  N = '-?\\d{1,3}(?:\\.\\d{1,6})?',
  ID = '[A-Za-z0-9-]{1,10}';
const WAYS = [
  // planes near a spot, one plane by callsign or tail, and emergency codes
  [new RegExp(`^/api/lol/(point/${N}/${N}/${N}|(?:callsign|reg|sqk)/${ID})$`), 'https://api.adsb.lol/v2/', 2],
  // airport weather reports
  [/^\/api\/(metar)$/, 'https://aviationweather.gov/api/data/', 60],
];
const say = (code, error) =>
  Response.json({ error }, { status: code, headers: { 'Cache-Control': 'no-store' } });

export default {
  async fetch(req, env) {
    const u = new URL(req.url);
    if (!u.pathname.startsWith('/api/')) return env.ASSETS.fetch(req);
    if (req.method !== 'GET') return say(405, 'Only GET works here');
    for (const [shape, to, keep] of WAYS) {
      const m = shape.exec(u.pathname);
      if (!m) continue;
      const q = new URLSearchParams();
      if (m[1] === 'metar')
        for (const k of ['format', 'ids', 'bbox']) {
          const v = u.searchParams.get(k);
          if (v && /^[A-Za-z0-9.,-]{1,60}$/.test(v)) q.set(k, v);
        }
      try {
        const r = await fetch(to + m[1] + (q.size ? '?' + q : ''), {
          headers: { 'User-Agent': UA, Accept: 'application/json' },
          signal: AbortSignal.timeout(9000),
          cf: { cacheEverything: true, cacheTtlByStatus: { '200-299': keep, '300-599': 0 } },
        });
        // 204 is how the weather service says "no airports there"
        return new Response(r.status === 204 ? null : r.body, {
          status: r.status,
          headers: {
            'Content-Type': r.headers.get('Content-Type') || 'application/json',
            'Cache-Control': 'no-store',
          },
        });
      } catch {
        return say(502, 'That service did not answer');
      }
    }
    return say(404, 'Nothing here');
  },
};
