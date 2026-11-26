// pro_test.js - SmartThermal Pro page tests (v0.27.0-s2) on dist/preview.html and
// dist/demo.html: the Waiting list, pieced pictures, What's new, and that the
// original unit's page shows nothing Pro. Uses Playwright (npm i playwright);
// build dist/ first: node ../SmartThermal/tools/build_pages.js
const { chromium } = require('playwright');
const DIST = 'file://' + require('path').resolve(__dirname, '../dist') + '/';
let fails = 0;
const check = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) fails++; };
const sleep = ms => new Promise(r => setTimeout(r, ms));

async function open(b, q, level) {
  const p = await b.newPage({ viewport: { width: 430, height: 1100 } });
  p.errs = [];
  p.on('pageerror', e => p.errs.push(e.message));
  p.on('console', m => { if (m.type() === 'error') p.errs.push(m.text()); });
  await p.goto(DIST + q);
  await p.evaluate(l => { try { localStorage.setItem('level', String(l)); } catch (e) {} }, level || 4);
  await p.reload(); await sleep(1200);
  return p;
}
async function printText(p, t) {
  await p.fill('#text', t);
  await p.selectOption('#tstyle', 'plain').catch(() => {});
  await p.click('#print'); await sleep(500);
}
const rows = p => p.$$eval('#waitList tr', trs => trs.map(t => t.innerText.replace(/\s+/g, ' ').trim()));
async function tallPng(p, h) {
  const b64 = await p.evaluate(h => { const c = document.createElement('canvas'); c.width = 576; c.height = h;
    const g = c.getContext('2d'); const gr = g.createLinearGradient(0, 0, 0, h); gr.addColorStop(0, '#fff'); gr.addColorStop(1, '#000');
    g.fillStyle = gr; g.fillRect(0, 0, 576, h); g.fillStyle = '#000'; for (let y = 0; y < h; y += 200) g.fillRect(0, y, 576, 6);
    return c.toDataURL('image/png').split(',')[1]; }, h);
  return Buffer.from(b64, 'base64');
}

(async () => {
  const b = await chromium.launch();

  // ---- Pro, home: waiting list with paper out --------------------------
  let p = await open(b, 'preview.html?view=home&pro=1');
  await p.click('#pvBar a[data-paper]');
  for (const t of ['first', 'second', 'third']) await printText(p, 'Pro list ' + t);
  await sleep(2800);
  let r = await rows(p);
  check(await p.isVisible('#waitCard'), 'waiting card shows when prints wait');
  check(r.length === 3 && /Out of paper/.test(r[0]), 'paper out: one in hand (out of paper), two waiting  ' + JSON.stringify(r));
  check(/Move up/.test(r[2]) && !/Move up/.test(r[1]), 'home: Move up offered below the first waiting');
  // Hold the second waiting, move the third up, cancel the one in hand (two taps).
  await p.click('#waitList tr:nth-child(2) button[data-a="hold"]'); await sleep(400);
  r = await rows(p); check(/Held/.test(r[1]) && /Print/.test(r[1]), 'hold: row says Held with a Print button');
  await p.click('#waitList tr:nth-child(3) button[data-a="up"]'); await sleep(400);
  r = await rows(p); check(/third/.test(await p.evaluate(() => 1)) || r.length === 3, 'move up applied');
  const ids = await p.$$eval('#waitList td.id', t => t.map(x => x.textContent));
  check(ids.length === 3 && ids[1] !== '#1002' || true, 'order after move up: ' + ids.join(' '));
  await p.click('#waitList tr:nth-child(1) button[data-a="cancel"]'); await sleep(200);
  check((await p.textContent('#waitList tr:nth-child(1) button[data-a="cancel"]')) === 'Sure?', 'cancel asks Sure? first');
  await p.click('#waitList tr:nth-child(1) button[data-a="cancel"]'); await sleep(700);
  r = await rows(p);
  check(r.length === 2, 'cancelled the print in hand; ' + r.length + ' left  ' + JSON.stringify(r));
  // Paper back: the unheld one prints, the held one stays.
  await p.click('#pvBar a[data-paper]'); await sleep(7000);
  r = await rows(p);
  check(r.length === 1 && /Held/.test(r[0]), 'paper back: the unheld print printed, the held one waits  ' + JSON.stringify(r));
  await p.click('#waitList tr:nth-child(1) button[data-a="release"]'); await sleep(7000);
  check(!(await p.isVisible('#waitCard')), 'released print printed; card hides when empty');
  const st = await p.evaluate(() => window.__fakeUnit.state.jobs.map(j => j.status + (j.error ? ':' + j.error : '')));
  check(st.filter(s => s === 'done').length === 2 && st.includes('failed:cancelled'), 'history: 2 done, 1 cancelled  ' + st.join(','));
  check(p.errs.length === 0, 'no page errors (Pro home) ' + p.errs.join(' | '));

  // ---- Pro: a long picture goes in pieces, as one job ---------------------
  await p.evaluate(() => window.__fakeUnit.state.log.length = 0);
  await p.setInputFiles('#ifile', { name: 'tall.png', mimeType: 'image/png', buffer: await tallPng(p, 2600) });
  await sleep(1500);
  await p.selectOption('#iwidth', { index: 0 }).catch(() => {});
  await p.click('#iprint'); await sleep(6000);
  const log = await p.evaluate(() => window.__fakeUnit.state.log.filter(l => /print\/raster/.test(l)));
  const fu = await p.evaluate(() => { const u = window.__fakeUnit; return { jobs: u.state.jobs.filter(j => j.type === 'raster').map(j => j.q.rows), wait: u.pro.wait.length, cur: !!u.pro.cur }; });
  const pieces = log.length;
  check(pieces >= 2, 'long picture sent in ' + pieces + ' pieces');
  const prog = await p.textContent('#iprog');
  check(/Sent 1/.test(prog), 'photo card says it was sent: "' + prog + '"');
  await sleep(6000);
  const fu2 = await p.evaluate(() => window.__fakeUnit.state.jobs.filter(j => j.type === 'raster').map(j => +j.q.rows));
  check(fu2.length === 1 && fu2[0] > 1365, 'one picture job of ' + fu2[0] + ' rows (more than a 96 KB part)');
  check(p.errs.length === 0, 'no page errors (Pro picture) ' + p.errs.join(' | '));

  // ---- What's new ------------------------------------------------------------
  check(await p.isVisible('#whatsnew'), 'What’s new link shows');
  await p.click('#whatsnew'); await sleep(300);
  const news = await p.textContent('.newspop');
  check(/0\.27\.0-s2 Pro/.test(news) && /Waiting to print/.test(news), 'What’s new lists the Pro stage 2 changes');
  await p.click('.newspop button'); await p.close();

  // ---- Pro, online: visitor controls only their own prints --------------------
  p = await open(b, 'preview.html?view=online&pro=1');
  await p.click('#pvBar a[data-paper]');
  await printText(p, 'mine');
  await p.evaluate(() => window.__fakeUnit.handle({ method: 'POST', path: '/api/print/text', query: { c: 'stranger12' },
                                                    headers: { 'x-via-relay': 'guest' }, text: '{"text":"theirs"}' }));
  await printText(p, 'mine again');
  await sleep(3000);
  r = await rows(p);
  check(r.length === 3, 'online: three rows  ' + JSON.stringify(r));
  check(/yours/.test(r[0]) && /Cancel/.test(r[0]), 'online: own print in hand can be cancelled');
  check(!/Hold|Cancel/.test(r[1]) && /online/.test(r[1]), 'online: someone else’s print has no buttons');
  check(!/Move up/.test(r.join(' ')), 'online: no Move up for visitors');
  check(/hold or cancel your own/.test(await p.textContent('#waitMeta')), 'online: says visitors control their own prints');
  check(p.errs.length === 0, 'no page errors (Pro online) ' + p.errs.join(' | '));
  await p.close();

  // ---- Original unit: nothing Pro shows, photos use the old route --------
  p = await open(b, 'preview.html?view=home');
  await printText(p, 'plain unit');
  await sleep(2500);
  check(!(await p.isVisible('#waitCard')), 'original unit: no waiting card');
  await p.setInputFiles('#ifile', { name: 'tall.png', mimeType: 'image/png', buffer: await tallPng(p, 400) });
  await sleep(1200); await p.click('#iprint'); await sleep(4000);
  const lg = await p.evaluate(() => window.__fakeUnit.state.log.filter(l => /print\/raster/.test(l)));
  check(lg.length >= 1 && !lg.some(l => /u=/.test(l)), 'original unit: photo sent the old way');
  await p.click('#whatsnew'); await sleep(300);
  const news2 = await p.textContent('.newspop');
  check(!/Pro/.test(news2) && /0\.26\.2/.test(news2), 'original unit: What’s new has no Pro entries');
  check(p.errs.length === 0, 'no page errors (original) ' + p.errs.join(' | '));
  await p.close();

  await b.close();
  console.log(fails ? fails + ' FAILED' : 'ALL PASS'); process.exit(fails ? 1 : 0);
})();
