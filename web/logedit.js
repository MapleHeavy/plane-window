// Add, change and delete flights, and back up or restore the whole logbook. The phone app, the screen's settings page and the demo all use this one.
// The page hands over: el to draw in, and S with getAll(), setAll({flights, planes, kinds}, onlyFlights), say(text), km(from, to), live(number), typeOf(tail), done(). The last four are optional.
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

  // ---- the list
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
  // A phone gets the share sheet, so it can go to Files, Mail or AirDrop. Anything else downloads.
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

  // ---- pictures to keep: your year, the bingo card and boarding passes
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

  // ---- one flight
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
