// fakeunit.js - a pretend printer: answers the page's /api requests with
// believable data and prints nothing. ONE copy, used by:
//   - the test server (test/mock.js),
//   - preview.html and demo.html, built by tools/build_pages.js.
// Plain JavaScript, no libraries; runs in Node and in the browser.
//
// handle(req) takes { method, path, query, headers, text, file } where text
// is a JSON body (string) and file the bytes of an uploaded file, and returns
// { status, json } or { status, bytes, type }.
(function (root) {
  const LIM = { d: 10, s: 20, p: 8 };

  // Heatshrink decoder (window 2^11, lookahead 2^4), as RasterZ.h. Returns
// exactly `raw` bytes, or null if the data runs out first.
function hsDecode(src, raw) {
  const out = new Uint8Array(raw), win = new Uint8Array(2048);
  let pos = 0, bit = 0, o = 0, head = 0;
  const bits = (n) => { let v = 0; while (n--) { if (pos >= src.length) return -1;
    v = (v << 1) | ((src[pos] >> (7 - bit)) & 1); if (++bit === 8) { bit = 0; pos++; } } return v; };
  const emit = (c) => { out[o++] = c; win[head & 2047] = c; head++; };
  while (o < raw) {
    const t = bits(1); if (t < 0) return null;
    if (t) { const c = bits(8); if (c < 0) return null; emit(c); }
    else { const d = bits(11), k = d < 0 ? -1 : bits(4); if (k < 0) return null;
      for (let j = 0; j <= k && o < raw; j++) emit(win[(head - d - 1) & 2047]); }
  }
  return out;
}

function createUnit(opt) {
    opt = opt || {};
    const fresh = () => ({ items: { d: [], s: [], p: [] }, pic: '', picData: null, nextId: 1, jobs: [], log: [], bins: {}, ver: 1,
      remote: !!opt.remote });
    let st = fresh();
    // ---- SmartThermal Pro (v0.27): a printer that takes its time ----------
    // With opt.pro, prints wait in a list and "print" one at a time (about
    // 3 s each), so the Waiting list can be tried: hold, cancel, move up, and
    // "paper out" (setPaperOut) to see prints wait instead of failing.
    const pro = { wait: [], cur: null, ups: {}, paperOut: false, next: 1000 };
    const proJob = (kind, q, file, text, remote) => {
      const id = ++pro.next;
      // A visitor's name (?n=, v0.27.0-s3): online only, as WebApi::requestSource.
      const from = remote && q.n ? String(q.n).replace(/[^\x20-\x7E]/g, '').replace(/\s+/g, ' ').trim().slice(0, 24) : '';
      const job = { id, src: from ? from + ', online' : remote ? 'online (browser)' : 'web (browser)', type: kind === 'text' ? 'text' : 'raster',
                    q, at: clock(), status: 'queued', body: text ? JSON.parse(text) : (file ? file.length : 0), from };
      const print = kind === 'text' ? { kind: 'text', job: job.body, from }
                  : { kind: 'raster', width: +q.width, rows: +q.rows, cut: q.cut === '1', data: file, from: q.cut === '1' ? from : '' };
      pro.wait.push({ id, job, print, held: false, client: q.c || '', kind: kind === 'text' ? 'text' : 'picture',
                      mm: kind === 'text' ? 0 : Math.round(+q.rows / 8), chars: text ? (job.body.text || '').length : 0,
                      from: remote ? 'online' : (job.from ? job.from + ', online' : 'web (browser)') });
      tick();
      return id;
    };
    const tick = () => {
      if (!opt.pro) return;
      const t = Date.now();
      if (pro.cur) {
        if (pro.paperOut) { pro.cur.state = 'paper'; pro.cur.until = t + 2500; return; }
        if (pro.cur.state !== 'printing') { pro.cur.state = 'printing'; pro.cur.until = t + 2500; return; }
        if (t < pro.cur.until) return;
        pro.cur.job.status = 'done'; st.jobs.push(pro.cur.job);
        if (opt.onPrint) opt.onPrint(pro.cur.print);
        pro.cur = null;
      }
      const i = pro.wait.findIndex(w => !w.held);
      if (i >= 0) {
        pro.cur = pro.wait.splice(i, 1)[0];
        pro.cur.state = pro.paperOut ? 'paper' : 'printing';
        pro.cur.until = t + 2500 + pro.cur.mm * 15;
      }
    };
    pro.upd = { state: 'idle', available: '', progress: null, installed: '', at: 0, lastCheck: 0 };
    const updTick = () => {
      const u = pro.upd, t = Date.now();
      if (u.state === 'checking' && t - u.at > 1500) { u.state = 'idle'; u.available = '0.27.1'; u.lastCheck = Math.floor(t / 1000); }
      if (u.state === 'downloading') { u.progress = Math.min(100, Math.floor((t - u.at) / 40)); if (u.progress >= 100) { u.state = 'installed'; u.installed = u.available; u.available = ''; u.at = t; } }
      // "Restart": the pretend printer is on the new version a few seconds later.
      if (u.state === 'installed' && t - u.at > 5000) { opt.version = u.installed; u.state = 'idle'; u.installed = ''; }
    };
    const updView = () => { updTick(); const u = pro.upd; return Object.assign({ version: opt.version, key: true, state: u.state, confirming: false, rolledBack: false,
      source: 'latest.json' },
      u.available ? { available: u.available } : {}, u.installed ? { installed: u.installed } : {},
      u.progress != null && u.state === 'downloading' ? { progress: u.progress } : {}, u.lastCheck ? { lastCheck: u.lastCheck } : {}); };
    const cancelled = (w) => { w.job.status = 'failed'; w.job.error = 'cancelled'; st.jobs.push(w.job); };
    const qInfo = (w, c) => Object.assign({ id: w.id, kind: w.kind, from: w.from, mine: !!c && w.client === c },
      w.mm ? { mm: w.mm } : {}, w.chars ? { chars: w.chars } : {});
    // (from: the name, when given, as the firmware's "<name>, online" label)
    const queueView = (remote, c) => Object.assign({ control: remote ? 'own' : 'all', max: 23,
      waiting: pro.wait.map(w => Object.assign(qInfo(w, c), { held: w.held })) },
      pro.cur ? { now: Object.assign(qInfo(pro.cur, c), { state: pro.cur.state }) } : {});
    const now = () => Math.floor(Date.now() / 1000);
    const ok = (status, json) => ({ status, json });
    const clock = () => {
      const d = new Date(Date.now() + 8 * 3600e3);                    // Perth
      return d.toISOString().slice(0, 16).replace('T', ' ');
    };

    function handle(r) {
      tick();
      let p = r.path; const q = r.query || {}, h = r.headers || {};
      const remote = st.remote || !!h['x-via-relay'];
      st.log.push(r.method + ' ' + p);
      if (st.log.length > 200) st.log.shift();

      // Test-only controls (the Node test server); never in the built pages.
      if (opt.testHooks) {
        if (p === '/__state') return ok(200, st);
        if (p === '/__reset') { st = fresh(); return ok(200, {}); }
        if (p === '/__oom') { st.oom = +q.n || 0; return ok(200, {}); }
        if (p === '/__remote') { st.remote = q.on === '1'; return ok(200, {}); }
        if (p === '/__paper') { pro.paperOut = q.on === '1'; tick(); return ok(200, {}); }
        if (p === '/__names') { pro.askName = q.on === '1'; return ok(200, {}); }
        if (p === '/__pro') return ok(200, { wait: pro.wait.map(w => ({ id: w.id, held: w.held, client: w.client })), cur: pro.cur && { id: pro.cur.id, state: pro.cur.state } });
        if (p === '/__edit') { const it = st.items.d.find(i => i.id === +q.id); const b = JSON.parse(r.text); if (b.prevSrc) it.prev = it.src; it.src = b.src; it.title = b.title; it.rev++; it.by = 'other'; it.edits++; st.ver++; return ok(200, it); }
      }

      // Online, the unit leaves out the home network's addresses (as the firmware does).
      if (p === '/api/printer/status') return ok(200, { connected: true, ip: remote ? undefined : '192.168.1.50', port: remote ? undefined : 9100, alert: { code: '', message: '' }, restingMs: 0,
        paper: { name: '80 mm', printableDots: 576, charsPerLine: 48 },
        queue: { pending: pro.wait.length, busy: !!pro.cur, completed: st.jobs.length, failed: 0, faults: 0 },
        ...(opt.pro && pro.paperOut ? { alert: { code: 'E04', message: 'Out of paper. Load a new roll and close the cover; the print carries on by itself.' } } : {}),
        system: { version: opt.version || '0.0.0', hostname: opt.hostname || 'print', ip: remote ? undefined : '192.168.1.40', freeHeap: 160000, largestBlock: 110000,
          maxImageBytes: 98000, rasterz: !!opt.rasterz, photoRoom: remote ? 50000 : 120000, clockSet: true, localTime: clock(), historyStored: st.jobs.length,
          features: (opt.pro ? ['psram', 'bigimage', 'queue', 'names', 'update'] : []).concat(opt.features || []),
          ...(opt.pro ? { pro: true, proMaxJob: 524288, psram: { total: 8388608, free: 8384512 },
                          ...(!remote && (updView(), pro.upd.available) ? { update: pro.upd.available } : {}) } : {}) },
        local: !remote,
        online: Object.assign(opt.demo ? { state: 'on', text: 'On' }
          : { state: 'on', text: 'On', url: remote || !opt.home ? undefined : opt.home.url },
          opt.pro ? { names: !!(pro.askName || (st.online && st.online.names)) } : {}),
        image: { gamma: 60, threshold: 128, brightness: 0, contrast: 0 },
        items: { ver: st.ver, d: st.items.d.length, s: st.items.s.length, p: st.items.p.length, limit: LIM, pic: st.pic, free: 700000, reserve: 65536, running: 0, waiting: false } });

      if (p === '/api/jobs' && q.id) {
        const w = pro.cur && pro.cur.id === +q.id ? pro.cur : pro.wait.find(x => x.id === +q.id);
        if (w) return ok(200, { id: w.id, status: w === pro.cur && w.state === 'printing' ? 'printing' : 'queued', type: w.job.type });
        const j = st.jobs.find(x => x.id === +q.id);
        return j ? ok(200, Object.assign({ id: j.id, status: j.status || 'done', type: j.type, source: remote ? 'online' : 'web' }, j.error ? { error: j.error } : {})) : ok(404, { error: 'unknown job' });
      }
      if (p === '/api/jobs/clear') { if (remote) return ok(403, { error: 'local only' }); st.jobs = []; return ok(200, { ok: true }); }
      if (p === '/api/jobs') return ok(200, { jobs: st.jobs.slice().reverse().map(j => Object.assign({ id: j.id, status: j.status || 'done', type: j.type, localTime: j.at },
        j.error ? { error: j.error } : {},
        remote ? { source: /^online/.test(j.src) ? 'online' : 'home' } : { source: j.src, ip: '192.168.1.20' })), stored: st.jobs.length, capacity: 100, pending: pro.wait.length });

      // Pro Waiting list (v0.27), as WebApi::sendQueue / handleQueuePost.
      if (p === '/api/queue') {
        if (!opt.pro) return ok(404, { error: 'not found' });
        const c = q.c || '';
        if (r.method === 'POST') {
          const b = JSON.parse(r.text || '{}'), all = !remote;
          const mine = w => all || (!!c && w.client === c);
          if (pro.cur && pro.cur.id === b.id) {
            if (!mine(pro.cur)) return ok(409, { error: 'not your print' });
            if (pro.cur.state === 'printing') return ok(409, { error: 'already printing' });
            if (b.a === 'cancel') { cancelled(pro.cur); pro.cur = null; }
            else if (b.a === 'hold') { pro.cur.held = true; pro.wait.unshift(pro.cur); pro.cur = null; }
            else return ok(409, { error: 'it is at the printer' });
            tick(); return ok(200, queueView(remote, c));
          }
          const i = pro.wait.findIndex(w => w.id === b.id);
          if (i < 0) return ok(409, { error: 'not waiting any more' });
          if (!mine(pro.wait[i])) return ok(409, { error: 'not your print' });
          if (['up', 'down', 'first'].includes(b.a) && !all) return ok(409, { error: 'only the owner can change the order' });
          const w = pro.wait[i];
          if (b.a === 'hold') w.held = true;
          else if (b.a === 'release') w.held = false;
          else if (b.a === 'cancel') { pro.wait.splice(i, 1); cancelled(w); }
          else if (b.a === 'up' && i > 0) { pro.wait.splice(i, 1); pro.wait.splice(i - 1, 0, w); }
          else if (b.a === 'down' && i + 1 < pro.wait.length) { pro.wait.splice(i, 1); pro.wait.splice(i + 1, 0, w); }
          else if (b.a === 'first' && i > 0) { pro.wait.splice(i, 1); pro.wait.unshift(w); }
          else if (!['up', 'down', 'first'].includes(b.a)) return ok(400, { error: 'unknown action' });
          tick(); return ok(200, queueView(remote, c));
        }
        return ok(200, queueView(remote, c));
      }

      if (p === '/api/print/raster' && st.oom > 0) { st.oom--; return ok(400, { error: 'out of memory (41000 free)' }); }
      // EXPERIMENT (RASTERZ): compressed online photo; decoded like the unit does.
      if (p === '/api/print/rasterz') {
        if (!opt.rasterz) return ok(404, { error: 'not found' });
        const raw = (+q.width / 8) * +q.rows, d = hsDecode(r.file || new Uint8Array(0), raw);
        if (!d) return ok(400, { error: 'compressed image is cut short' });
        r = Object.assign({}, r, { file: d });
        p = '/api/print/raster';
      }
      // Pro (v0.27): a picture in pieces (?u=&off=), joined, then one job.
      if (opt.pro && p === '/api/print/raster' && q.u) {
        const total = (+q.width / 8) * +q.rows, off = +q.off || 0, f = r.file || new Uint8Array(0);
        if (total > 524288) return ok(413, { error: 'image too tall for one print' });
        if (off === 0) pro.ups[q.u] = { buf: new Uint8Array(total), got: 0 };
        const u = pro.ups[q.u];
        if (!u) return ok(410, { error: 'upload expired - send it again' });
        if (off !== u.got || u.got + f.length > total) { delete pro.ups[q.u]; return ok(400, { error: 'pieces out of order' }); }
        u.buf.set(f, off); u.got += f.length;
        if (u.got < total) return ok(200, { received: u.got });
        delete pro.ups[q.u];
        return ok(202, { jobId: proJob('raster', q, u.buf, null, remote), status: 'queued' });
      }
      if (opt.pro && (p === '/api/print/text' || p === '/api/print/raster'))
        return ok(202, { jobId: proJob(p.endsWith('text') ? 'text' : 'raster', q, r.file, p.endsWith('text') ? (r.text || '{}') : null, remote), status: 'queued' });
      if (p === '/api/print/text' || p === '/api/print/raster') {
        const id = st.jobs.length + 1, text = p.endsWith('text');
        const job = { id, src: remote ? 'online (browser)' : 'web (browser)', type: text ? 'text' : 'raster', q, at: clock(),
          body: text ? JSON.parse(r.text || '{}') : (r.file ? r.file.length : 0) };
        st.jobs.push(job);
        if (opt.onPrint) opt.onPrint(text ? { kind: 'text', job: job.body } : { kind: 'raster', width: +q.width, rows: +q.rows, cut: q.cut === '1', data: r.file });
        return ok(200, { jobId: id });
      }
      if (p.startsWith('/api/print/')) return ok(403, { error: 'not available here' });

      if (p.startsWith('/api/online')) {
        // Home-network sample data comes from the caller (tests, preview);
        // the public demo is built without it.
        if (remote || !opt.home) return ok(403, { error: 'local only' });
        st.online = st.online || Object.assign({ enabled: true, name: 'kitchen', visible: true, secure: true, paused: false, state: 'on', text: 'On' }, opt.home);
        if (p === '/api/online' && r.method === 'POST') Object.assign(st.online, JSON.parse(r.text || '{}'));
        return ok(200, st.online);
      }
      if (p === '/api/settings' && remote) return ok(403, { error: 'local only' });
      if (p === '/api/settings') {
        if (r.method === 'POST') return ok(200, { ok: true });
        return ok(200, { papers: [{ index: 0, name: '80 mm', printableDots: 576 }, { index: 1, name: '58 mm', printableDots: 384 }], paperIndex: 0,
          printerIp: '192.168.1.50', printerPort: 9100, hostname: opt.hostname || 'print', image: { gamma: 60, threshold: 128, brightness: 0, contrast: 0 } });
      }
      if (p === '/api/theme' || p === '/api/kiosk') return ok(200, {});
      // Templates (designer feature, 0.27.0-s7), as Designer.cpp answers.
      if (p.startsWith('/api/templates')) {
        const T = st.tpl = st.tpl || { list: [], hidden: opt.demo ? ['coupon-kinky'] : [], share: {}, next: 1 }, id = +q.id || 0, sh = k => k in T.share ? T.share[k] : 1, at = T.list.findIndex(t => t.id === id && (!remote || sh(id)));
        if (p === '/api/templates/file') { const f = (opt.files || {})[q.n]; if (!f) return ok(404, { error: 'no such file' });
          return { status: 200, type: 'application/octet-stream', bytes: typeof f === 'string' ? Uint8Array.from(atob(f), c => c.charCodeAt(0)) : new Uint8Array(f) }; }
        if (p === '/api/templates/one') return at < 0 ? ok(404, { error: 'that template was deleted' }) : ok(200, JSON.parse(T.list[at].data));
        if (p === '/api/templates/delete') { if (at < 0) return ok(404, { error: 'that template was deleted' }); T.list.splice(at, 1); return ok(200, { ok: true }); }
        if (p === '/api/templates/starter') { T.hidden = q.key === '*' ? [] : T.hidden.filter(k => k !== q.key).concat(q.show === '1' ? [] : [q.key]); return ok(200, { ok: true }); }
        if (p === '/api/templates/share' && q.gap && !remote) { if (+q.gap < 64 || +q.gap > 320) return ok(400, { error: '8 to 40 mm' }); T.gap = +q.gap; return ok(200, { ok: true }); }
        if (p === '/api/templates/share') { if (remote) return ok(403, { error: "Settings can only be changed on the printer's own network" }); T.share[id || q.key] = +q.s; return ok(200, { ok: true }); }
        if (p === '/api/templates/public') return id ? (at < 0 || sh(id) !== 2 ? ok(404, { error: 'that template was deleted' }) : ok(200, JSON.parse(T.list[at].data))) : ok(200, { list: T.list.filter(t => sh(t.id) === 2).map(t => ({ id: t.id, name: t.name, rev: t.rev })) });
        if (r.method === 'POST') {
          const f = r.file || new Uint8Array(0);
          if (!q.name) return ok(400, { error: 'the template needs a name' });
          if (f.length !== +q.bytes) return ok(400, { error: 'the template arrived incomplete - try again' });
          if (f.length > 96 * 1024) return ok(413, { error: 'this template is too big to store - use fewer or smaller pictures' });
          if (id && at < 0) return ok(404, { error: 'that template was deleted' });
          if (id && T.list[at].rev !== +q.rev) return ok(409, { error: 'changed on another device' });
          if (!id && T.list.length >= 20) return ok(409, { error: '20 templates is the most the printer keeps - delete one first' });
          const t = { id: id || T.next++, name: q.name, rev: id ? T.list[at].rev + 1 : 1, t: now(), data: new TextDecoder().decode(f) };
          if (id) T.list[at] = t; else T.list.push(t);
          return ok(200, { id: t.id, rev: t.rev });
        }
        const priv = Object.keys(T.share).filter(k => !+k && !T.share[k]);
        return ok(200, { gap: T.gap || 152, list: T.list.filter(t => !remote || sh(t.id)).map(t => Object.assign({ id: t.id, name: t.name, rev: t.rev, t: t.t }, remote ? {} : { s: sh(t.id) })), hidden: remote ? T.hidden.concat(priv) : T.hidden, starters: remote ? undefined : Object.fromEntries(priv.map(k => [k, 0])), max: 20, maxBytes: 96 * 1024, ver: opt.filesVer || '0' });
      }
      // Test bench feature (0.27.0-s5): home only; each print takes ~2.5 s here.
      if (p.startsWith('/api/bench')) {
        if (remote) return ok(403, { error: 'local only' });
        const b = st.bench = st.bench || { run: 0, results: [], job: null };
        const t = Date.now();
        if (b.job && (t >= b.job.end || (b.stop && t >= b.job.next))) {
          const j = b.job, q = j.p, done = b.stop ? Math.max(1, Math.ceil((t - j.start) / 2500)) : (q.repeats || 1);
          const w = Math.floor(576 * (q.width || 100) / 100 / 8) * 8, rows = (q.mm || 200) * 8, bytes = rows * w / 8;
          for (let i = 1; i <= Math.min(done, q.repeats || 1); i++) {
            const tooBig = q.route === 'memory' && !opt.pro && bytes > 120 * 1024;
            const stop = q.stopAfterKB > 0;
            b.results.unshift({ run: j.run, rep: i, pattern: q.pattern === 'grey' ? 'grey' : q.pattern === 'solid' ? 'solid' : 'ruled grey',
              coverage: q.pattern === 'solid' ? 100 : q.coverage, mm: q.mm, width: w, chunk: q.chunk || 1365, tail: q.tail,
              route: { direct: 'made as it prints', memory: 'held in memory', storage: 'stored in flash' }[q.route] || 'made as it prints',
              command: 'none', bytes: tooBig ? 0 : stop ? q.stopAfterKB * 1024 : bytes, prepMs: q.route === 'direct' ? 0 : 900,
              sendMs: Math.round(bytes / 88), kbps: tooBig ? 0 : q.route === 'storage' ? 86 : 89,
              longestMs: 42, longestAtMm: Math.round(q.mm / 2), printedMs: tooBig || stop ? 0 : Math.round(q.mm / 161.5 * 1000 + 559),
              ok: !tooBig && !stop, result: tooBig ? 'no room: held 120 of ' + Math.round(bytes / 1024) + ' KB'
                : stop ? 'stopped at ' + q.stopAfterKB + ' KB on purpose; printer answered again' : 'printed (preview)' });
            if (tooBig || stop) break;
          }
          b.results = b.results.slice(0, 12); b.job = null; b.stop = false;
        }
        if (p === '/api/bench/run' && r.method === 'POST') {
          if (b.job) return ok(409, { error: 'a test is already running' });
          const q = JSON.parse(r.text || '{}');
          if (q.stopAfterKB > 0 && !q.risk) return ok(400, { error: 'stopping part way needs the tick that says the printer may need switching off and on' });
          b.run++; b.job = { p: q, run: b.run, start: t, next: t + 2500, end: t + 2500 * (q.repeats || 1) };
          return ok(202, { run: b.run });
        }
        if (p === '/api/bench/stop') { b.stop = true; return ok(200, { stopping: true }); }
        if (p === '/api/bench/clear') { if (b.job) return ok(409, { error: 'a test is running' }); b.results = []; return ok(200, { cleared: true }); }
        const j = b.job, q = j ? j.p : {}, rep = j ? Math.min(q.repeats || 1, 1 + Math.floor((t - j.start) / 2500)) : 0;
        const total = j ? (q.mm || 200) * 8 * Math.floor(576 * (q.width || 100) / 100 / 8) : 0;
        return ok(200, { phase: j ? 'printing' : 'idle', running: !!j, run: b.run, rep, repeats: q.repeats || 1,
          sent: j ? Math.min(total, Math.round(total * ((t - j.start) % 2500) / 2500)) : 0, total,
          memory: opt.pro ? { free: 210000, largest: 110000, iram: 0, psramFree: 8300000, psramLargest: 8100000, storageFree: 3900000 }
                          : { free: 96000, largest: 64000, iram: 35000, storageFree: 1900000 },
          commands: ['none', 'GS ( K -6 (lighter)', 'GS ( K +6 (darker)', 'DC2 # 0', 'DC2 # 15', 'GS | 0'],
          results: b.results });
      }
      // Storage and reset (v0.26): home network only.
      if (p.startsWith('/api/system/')) {
        if (remote) return ok(403, { error: 'local only' });
        st.store = st.store || { total: 2228224, used: 190000 };
        if (p === '/api/system/storage/clear') { st.store.used = 20000; return ok(200, { cleared: true }); }
        // Signed updates (Pro, v0.27.0-s3): a pretend website with 0.27.1 on it.
        if (opt.pro && p.startsWith('/api/system/update')) {
          const u = pro.upd;
          if (p === '/api/system/update/check') { u.state = 'checking'; u.at = Date.now(); }
          else if (p === '/api/system/update/install') {
            if (!u.available) return ok(409, { error: 'no update to install - check first' });
            u.state = 'downloading'; u.progress = 0; u.at = Date.now();
          } else if (r.method === 'POST') {
            const name = (r.fileName || '');
            if (!/\.stu$/.test(name)) return ok(400, { error: 'not a SmartThermal update file' });
            u.state = 'installed'; u.installed = '0.27.1'; u.at = Date.now(); u.available = '';
          }
          return ok(200, updView());
        }
        if (p === '/api/system/reset') return ok(200, { reset: true });
        return ok(200, Object.assign({}, st.store, { free: st.store.total - st.store.used }));
      }
      if (p === '/api/clock') { if (r.method === 'POST') { if (remote) return ok(403, { error: 'local only' }); st.tz = JSON.parse(r.text).tz; } return ok(200, { ok: true, now: now(), tz: st.tz || 'AWST-8', local: clock() }); }

      if (p === '/api/items' && r.method === 'GET') return ok(200, [...st.items[q.kind]].reverse());
      if (p === '/api/items' && r.method === 'POST') {
        const k = q.kind, doc = JSON.parse(r.text);
        if (st.items[k].length >= LIM[k]) return ok(409, { error: 'full (' + LIM[k] + ' of ' + LIM[k] + ') - delete one first' });
        if (doc.pic && st.pic) return ok(409, { error: 'only one picture can be stored - delete the item that has one first' });
        doc.id = st.nextId++; doc.t = now(); st.ver++;
        if (k === 'd') { doc.rev = 1; doc.edits = 0; doc.by = doc.sess; doc.seen = [doc.sess]; delete doc.sess; }
        if (k === 'p') { doc.bytes = (doc.seq || []).reduce((a, e) => a + (e.r || 0) * doc.width / 8, 0); doc.ready = doc.bytes === 0; doc.next = now() + 3600; doc.tries = 0; doc.last = 0; }
        st.items[k].push(doc); return ok(200, { id: doc.id, next: doc.next || 0, rev: doc.rev || 0 });
      }
      if (p === '/api/items/one') { const it = st.items[q.kind].find(i => i.id === +q.id); return it ? ok(200, it) : ok(404, { error: 'no such item' }); }
      if (p === '/api/items/update') {
        const it = st.items.d.find(i => i.id === +q.id); if (!it) return ok(404, { error: 'this draft was deleted' });
        const b = JSON.parse(r.text); const conflict = b.base !== it.rev && it.by !== b.sess;
        if (!it.seen.includes(b.sess)) { it.seen.push(b.sess); it.edits++; }
        if (conflict) it.prev = it.src; else delete it.prev;
        it.src = b.src; it.title = b.title; it.style = b.src.style; it.rev++; it.by = b.sess; st.ver++;
        return ok(200, { rev: it.rev, edits: it.edits, conflict });
      }
      if (p === '/api/items/delete') { st.ver++; const k = q.kind, id = +q.id; st.items[k] = st.items[k].filter(i => i.id !== id); if (st.pic === k + id) { st.pic = ''; st.picData = null; } return ok(200, { ok: true }); }

      // Pieces: bytes = whole file, off = where this piece starts (as on the unit).
      const piece = (key, d) => {
        const off = +(q.off || 0); st.up = st.up || {};
        if (off === 0) st.up[key] = new Uint8Array(0);
        if (!st.up[key] || st.up[key].length !== off) return { err: 'pieces out of order - start again' };
        const a = new Uint8Array(st.up[key].length + d.length); a.set(st.up[key]); a.set(d, st.up[key].length);
        st.up[key] = a; st.pieces = (st.pieces || 0) + 1;
        return a.length < +q.bytes ? { next: a.length } : { done: a };
      };
      if (p === '/api/items/bin') {
        const it = st.items.p.find(i => i.id === +q.id);
        if (!it || +q.bytes !== it.bytes) return ok(400, { error: 'size does not match' });
        const x = piece('bin' + it.id, r.file || new Uint8Array(0));
        if (x.err) return ok(400, { error: x.err }); if (x.next) return ok(200, { ok: true, next: x.next });
        it.ready = true; st.bins[it.id] = x.done.length; return ok(200, { ok: true });
      }
      if (p === '/api/items/pic' && r.method === 'POST') {
        if (st.pic && st.pic !== q.owner) return ok(400, { error: 'only one picture can be stored' });
        const x = piece('pic', r.file || new Uint8Array(0));
        if (x.err) return ok(400, { error: x.err }); if (x.next) return ok(200, { ok: true, next: x.next });
        st.pic = q.owner; st.picData = x.done; st.picBytes = x.done.length; return ok(200, { ok: true });
      }
      if (p === '/api/items/pic') return st.picData ? { status: 200, bytes: st.picData, type: 'image/jpeg' } : ok(404, { error: 'no picture' });
      if (p === '/api/items/run') return ok(200, { ok: true });
      return ok(404, { error: 'not found' });
    }

    return { handle, tick, setPaperOut(v) { pro.paperOut = !!v; tick(); }, get paperOut() { return pro.paperOut; },
             setAskName(v) { pro.askName = !!v; }, get askName() { return !!pro.askName; },
             get pro() { return pro; }, get state() { return st; } };
  }

  if (typeof module !== 'undefined' && module.exports) module.exports = { createUnit };
  else root.FakeUnit = { createUnit };
})(typeof window !== 'undefined' ? window : globalThis);
