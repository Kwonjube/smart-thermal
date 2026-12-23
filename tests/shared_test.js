// Public templates between printers (relay 0.28), against the REAL relay code
// under wrangler dev (see liverelay/README.md, steps 1; no unit harness needed):
// pretend printers built from tools/fakeunit.js connect to it here.
//   RELAY=http://localhost:8787 node shared_test.js
const { WebSocket } = globalThis, { webcrypto: { subtle } } = require('crypto');
const { createUnit } = require('../SmartThermal/tools/fakeunit.js');
const R = process.env.RELAY || 'http://localhost:8787', sleep = ms => new Promise(r => setTimeout(r, ms));
let fails = 0; const check = (ok, m) => { console.log((ok ? 'ok   ' : 'FAIL ') + m); if (!ok) fails++; };
const b64 = b => Buffer.from(b).toString('base64url');
async function printer(name, o){
  const k = await subtle.generateKey({ name: 'ECDSA', namedCurve: 'P-256' }, true, ['sign', 'verify']), pub = b64(await subtle.exportKey('raw', k.publicKey));
  const unit = createUnit({ features: ['designer'], files: {}, filesVer: 'x' }), P = { unit, name, asked: [], id: b64(await subtle.digest('SHA-256', Buffer.from(pub, 'base64url'))).slice(0, 16) };
  unit.handle({ method: 'GET', path: '/api/templates', query: {}, headers: {} });
  P.save = (n, s, extra) => { const d = JSON.stringify(Object.assign({ v: 1, name: n, els: [] }, extra)), r = unit.handle({ method: 'POST', path: '/api/templates', query: { name: n, bytes: String(d.length) }, headers: {}, file: new Uint8Array(Buffer.from(d)) }); unit.handle({ method: 'POST', path: '/api/templates/share', query: { id: String(r.json.id), s: String(s) }, headers: {} }); return r.json.id; };
  const ws = P.ws = new WebSocket(R.replace('http', 'ws') + '/relay/connect');
  ws.onmessage = async e => { if (typeof e.data !== 'string' || e.data === 'pong') return; const m = JSON.parse(e.data);
    if (m.t === 'challenge') { const sig = b64(await subtle.sign({ name: 'ECDSA', hash: 'SHA-256' }, k.privateKey, Buffer.from('smartthermal-relay-v1:' + m.n))); ws.send(JSON.stringify(Object.assign({ t: 'hello', v: 1, fw: '0.27.0', key: pub, sig, name, visible: true, secure: false }, o))); }
    else if (m.t === 'state') P.code = m.code;
    else if (m.t === 'req') { P.asked.push(m.p); if (P.dead) return; if (P.slow) await sleep(P.slow); const u = new URL(m.p, 'http://x'), r = P.old ? { status: 404, json: { error: 'Not found' } } : unit.handle({ method: m.m, path: u.pathname, query: Object.fromEntries(u.searchParams), headers: { 'x-via-relay': 'guest' } }), b = Buffer.from(JSON.stringify(r.json));
      ws.send(JSON.stringify({ t: 'res', id: m.id, s: r.status, ct: 'application/json' })); for (let i = 0; i < b.length; i += 2048) ws.send(b.subarray(i, i + 2048)); ws.send(JSON.stringify({ t: 'end', id: m.id })); } };
  await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = no; }); await sleep(500); return P; }
const get = async (p, path) => { const r = await fetch(R + '/p/' + p.code + '/_r/templates' + (path || '')); const t = await r.text(); let j = null; try { j = JSON.parse(t); } catch (e) {} return { s: r.status, j, t, cors: r.headers.get('access-control-allow-origin') }; };
(async () => {
  await fetch(R + '/__test/forget');
  const A = await printer('Kitchen'), B = await printer('Garage'), C = await printer('Hidden one', { visible: false }); await fetch(R + '/__test/approve');
  const D = await printer('Old firmware'); D.old = true; const E = await printer('Extra secure', { secure: true }); await fetch(R + '/__test/approve'); const F = await printer('Never approved'); await sleep(600);
  A.save('Mine only', 2); const priv = B.save('Secret', 0), vis = B.save('Local', 1), pub = B.save('Car wash', 2, { pad: 'p'.repeat(60000) }); C.save('From nowhere', 2); E.save('Safe <b>one</b>', 2); F.save('Not yet', 2);
  let r = await get(A); const names = r.j.map(t => t.name).sort().join();
  check(r.s === 200 && r.cors === '*' && names === 'Car wash,From nowhere,Safe <b>one</b>', 'lists the Public templates of the other approved printers: ' + names);
  check(r.j.find(t => t.name === 'Car wash').by === 'Garage' && r.j.find(t => t.name === 'From nowhere').by === '' && !r.t.includes('Hidden one'), 'a printer that hides itself is not named');
  check(!/Secret|Local|Mine only|Not yet/.test(r.t) && !F.asked.length, 'nothing private, visible, its own, or from a printer still waiting');
  r = await get(A, '/' + B.id + '/' + pub); check(r.s === 200 && r.cors === '*' && r.j.name === 'Car wash' && r.j.pad.length === 60000, 'a Public design arrives whole (60 KB)');
  for (const [w, i] of [['private', priv], ['visible', vis]]) { r = await get(A, '/' + B.id + '/' + i); check(r.s === 404 && !/Secret|Local/.test(r.t), 'a ' + w + ' one is refused, even by number'); }
  for (const x of ['/' + F.id + '/1', '/' + B.id + '/1?id=9', '/' + B.id + '/../1', '/nope/1', '/' + B.id + '/abc']) { r = await get(A, x); check(r.s === 404, 'refused: ' + x.replace(F.id, '<waiting>').replace(B.id, '<garage>')); }
  check((await fetch(R + '/p/' + A.code + '/_r/templates', { method: 'POST' })).status === 405 && (await fetch(R + '/p/zzzzzz/_r/templates')).status === 404, 'GET only, and only at a real link');
  check((await get(E)).j.some(t => t.name === 'Car wash'), 'an extra-secure printer\u2019s page may ask too'); r = await fetch(R + '/p/' + E.code + '/api/templates'); check(r.status !== 200 || !(await r.text()).includes('Safe'), '... which opens nothing of that printer');
  const n = B.asked.length, d = D.asked.length; for (let i = 0; i < 5; i++) await get(A); check(B.asked.length === n && D.asked.length === d && d === 1, 'printers are not asked again within the minute');
  check([A, B, C, D, E].every(p => p.asked.every(q => q.startsWith('/api/templates/public'))), 'a printer is only ever asked for its Public templates');
  B.unit.handle({ method: 'POST', path: '/api/templates/share', query: { id: String(pub), s: '0' }, headers: {} }); check((await get(A, '/' + B.id + '/' + pub)).s === 404, 'made Private: gone at once');
  // Many template requests through A's link must not stop Garage's own visitors.
  B.slow = 300; const flood = Array.from({ length: 20 }, () => get(A, '/' + B.id + '/' + pub)); await sleep(150); const own = await fetch(R + '/p/' + B.code + '/api/templates'); const fl = (await Promise.all(flood)).map(x => x.s); B.slow = 0;
  check(own.status === 200 && fl.filter(s => s === 503).length === 18, 'a flood of template requests does not lock out a printer\u2019s own visitors');
  const G = await printer('Stuck'); await fetch(R + '/__test/approve'); await sleep(300); G.dead = true; const t0 = Date.now(); r = await get(A); check(r.s === 200 && Date.now() - t0 < 8000 && r.j.length >= 2, 'one stuck printer does not hold up the rest (' + (Date.now() - t0) + ' ms)');
  B.ws.close(); await sleep(500); r = await get(A, '/' + B.id + '/' + pub); check(r.s === 503 && !(await get(A)).t.includes('Car wash'), 'offline: not listed, and says so');
  const ev = await (await fetch(R + '/__test/events')).text(); check(!/Car wash|templates\/public.*404/.test(ev), 'no template names and no noise in the activity log');
  console.log(fails ? fails + ' failed' : 'all passed'); process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
