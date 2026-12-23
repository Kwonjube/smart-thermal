// The templates and the designer under the page rules (Content-Security-Policy)
// of the real website: the relay's for printer pages, read from its source,
// and the public demo's, read from docs/DEMO-HOSTING.md.
const puppeteer = require('puppeteer-core'), http = require('http'), fs = require('fs'), path = require('path'), sleep = ms => new Promise(r => setTimeout(r, ms));
const { build, version } = require('../SmartThermal/tools/build_pages.js'), read = f => fs.readFileSync(path.join(__dirname, '..', f), 'utf8');
let fails = 0; const check = (ok, m) => { console.log((ok ? 'ok   ' : 'FAIL ') + m); if (!ok) fails++; };
const CSP = { online: read('relay/src/index.js').match(/PRINTER_CSP = "([^"]+)"/)[1], demo: read('docs/DEMO-HOSTING.md').match(/Content-Security-Policy: (.+)/)[1] };
const PAGE = { online: build({ version: version(), demo: false }), demo: build({ version: version(), demo: true }) };
(async () => {
  const srv = http.createServer((q, r) => { const k = q.url.slice(1).split('?')[0]; if (!PAGE[k]) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': 'text/html; charset=utf-8', 'content-security-policy': CSP[k] }); r.end(PAGE[k]); });
  await new Promise(r => srv.listen(0, '127.0.0.1', r)); const b = await puppeteer.launch({ executablePath: require('./chrome'), args: ['--no-sandbox', '--no-proxy-server'] });
  for (const k of ['online', 'demo']) {
    const p = await b.newPage(), bad = []; p.on('pageerror', e => bad.push(e.message)); p.on('console', m => { if (/Content Security Policy/i.test(m.text())) bad.push(m.text().slice(0, 160)); }); p.on('dialog', d => d.accept()); await p.setViewport({ width: 1280, height: 900 });
    const at = `http://127.0.0.1:${srv.address().port}/${k}?view=online`; await p.goto(at); await p.evaluate(() => { localStorage.clear(); localStorage.setItem('prefs', '{}'); localStorage.level = '4'; }); await p.reload(); await sleep(900); bad.length = 0;
    const press = (root, t) => p.evaluate((root, t) => { const x = [...document.querySelectorAll(root + ' button')].find(q => q.textContent === t); if (!x) throw new Error('no button ' + t); x.click(); }, root, t);
    await p.select('#tstyle', 'design'); await p.waitForFunction(() => document.querySelectorAll('#dzPick option').length > 0 && document.getElementById('tcv').height > 50, { timeout: 15000 }); await p.select('#dzPick', 's:coupon-circus'); await sleep(700);
    check(await p.evaluate(() => [...document.fonts].some(f => /^ST /.test(f.family.replace(/"/g, '')) && f.status === 'loaded')), k + ': the script and the fonts load');
    await p.$eval('#dzEdit', e => e.click()); await sleep(600); await p.evaluate(() => DZ_EDIT.select(DZ_EDIT.doc.els.find(e => e.t === 'sym').i)); await sleep(200);
    const [ch] = await Promise.all([p.waitForFileChooser(), press('#dzp', '+ Photo')]); await ch.accept([path.join(__dirname, 'photo.jpg')]); await sleep(1500); await press('#dzy', 'Use'); await sleep(900);
    check(await p.evaluate(() => DZ_EDIT.doc.imgs.length === 1), k + ': a photo becomes a symbol');
    await press('#dzp', 'Change look or outline'); await sleep(1200); check(await p.$('#dzy') !== null, k + ': and can be opened again to change its look'); if (await p.$('#dzy')) { await press('#dzy', 'Use'); await sleep(600); }
    await press('#dz', 'Save'); await sleep(1000); check(await p.evaluate(() => window.__fakeUnit.state.tpl.list.length === 1), k + ': saved'); await p.$eval('#print', e => e.click()); await sleep(3000); check(await p.evaluate(() => window.__fakeUnit.state.jobs.length > 0), k + ': printed');
    check(!bad.length, k + ': nothing blocked, no errors ' + bad.slice(0, 2).join(' | ')); await p.close();
  }
  await b.close(); srv.close(); console.log(fails ? fails + ' failed' : 'all passed'); process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
