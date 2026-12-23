// Feature folders (v0.27.0-s4): what is in src/features/ is on the page and
// in the status; what is in feature-ignore/ is not, until built --with it.
const puppeteer = require('puppeteer-core'); const sleep = ms => new Promise(r => setTimeout(r, ms));
const path = require('path'), fs = require('fs');
const { build, version, features } = require('../SmartThermal/tools/build_pages.js');
let fails = 0; const check = (ok, m) => { console.log((ok ? 'ok   ' : 'FAIL ') + m); if (!ok) fails++; };
const OUT = path.join(__dirname, 'out'); fs.mkdirSync(OUT, { recursive: true });
const v = version();
fs.writeFileSync(path.join(OUT, 'feat_default.html'), build({ version: v, demo: false }));
fs.writeFileSync(path.join(OUT, 'feat_kiosk.html'), build({ version: v, demo: false, with: ['kiosk'] }));
fs.writeFileSync(path.join(OUT, 'feat_bench.html'), build({ version: v, demo: false, with: ['test-bench'] }));
fs.writeFileSync(path.join(OUT, 'feat_demo_kiosk.html'), build({ version: v, demo: true, with: ['kiosk', 'test-bench'] }));

check(features().map(f => f.name).join() === 'designer,parking-fine', 'built in by default: designer, parking-fine');
check(features(['kiosk']).some(f => f.name === 'kiosk'), 'kiosk found in feature-ignore/');

(async () => {
  const b = await puppeteer.launch({ executablePath: require('./chrome'), args: ['--no-sandbox'] });
  const open = async (file, q) => {
    const p = await b.newPage(); const errs = []; p.on('pageerror', e => errs.push(e.message));
    await p.goto(require('url').pathToFileURL(path.join(OUT, file)).href + (q || '?view=home'));
    await p.evaluate(() => { localStorage.clear(); localStorage.setItem('prefs', '{}'); }); await p.reload(); await sleep(1200);
    return { p, errs };
  };
  // Default build: Parking fine offered, no kiosk anywhere.
  let { p, errs } = await open('feat_default.html');
  const styles = await p.$$eval('#tstyle option', o => o.map(x => x.value));
  check(styles.includes('fine'), 'default: Parking fine in the Style menu');
  check(await p.$('#kiosk') === null && await p.$('#featureSettings') !== null, 'default: no Kiosk section, slot present');
  const st = await p.evaluate(async () => (await (await fetch('/api/printer/status')).json()).system.features);
  check(JSON.stringify(st) === '["designer","parking-fine"]', 'default: status lists the features built in ' + JSON.stringify(st));
  check(await p.$('#testbench') === null, 'default: no Test bench');
  const pref = await p.$$eval('#prefRow select', s => s.length ? [...s[0].options].map(o => o.value) : []);
  check(pref.includes('fine'), 'default: Preferences Style offers Parking fine too');
  check(!errs.length, 'default: no page errors ' + (errs[0] || ''));
  await p.close();

  // Built with the Test bench: it runs a test (the preview's pretend printer) and lists it.
  ({ p, errs } = await open('feat_bench.html'));
  check(await p.$('#featureSettings #testbench') !== null, 'with test-bench: Settings > Test bench is there');
  await p.evaluate(() => { const d = document.getElementById('testbench');
    for (let x = d; x; x = x.parentElement) if (x.tagName === 'DETAILS') x.open = true;
    d.dispatchEvent(new Event('toggle')); });
  await sleep(600);
  await p.select('#tbPreset', 'P2'); await p.$eval('#tbRun', e => e.click()); await sleep(4000);
  check(await p.$eval('#tbResults', t => /printed \(preview\)/.test(t.textContent) && /400 mm/.test(t.textContent)),
        'Test bench: P2 runs and its result is listed');
  await p.select('#tbPreset', 'X2'); await p.$eval('#tbRun', e => e.click()); await sleep(4000);
  check(await p.$eval('#tbResults', t => /no room: held 120 of/.test(t.textContent)),
        'Test bench: 1 m held in memory is refused on the original unit, with how much fitted');
  check(!errs.length, 'with test-bench: no page errors ' + (errs[0] || ''));
  await p.close();

  // Built with the kiosk: its Settings section appears and saves.
  ({ p, errs } = await open('feat_kiosk.html'));
  check(await p.$('#featureSettings #kiosk') !== null, 'with kiosk: Settings > Kiosk is there');
  await p.evaluate(() => { document.querySelector('#kiosk').open = true; document.getElementById('kTitle').value = 'Party'; });
  await p.$eval('#kSave', e => e.click()); await sleep(400);
  check(await p.evaluate(() => [...document.querySelectorAll('.toast,#toast')].some(t => /kiosk saved/.test(t.textContent))), 'with kiosk: Save kiosk works');
  const st2 = await p.evaluate(async () => (await (await fetch('/api/printer/status')).json()).system.features);
  check(st2.includes('kiosk'), 'with kiosk: status lists kiosk');
  check(!errs.length, 'with kiosk: no page errors ' + (errs[0] || ''));
  await p.close();

  // Online view: no kiosk set-up for visitors even when built in.
  ({ p, errs } = await open('feat_kiosk.html', '?view=online'));
  check(await p.$('#kiosk') === null, 'with kiosk, online: no Kiosk section');
  await p.close();
  ({ p, errs } = await open('feat_bench.html', '?view=online'));
  check(await p.$('#testbench') === null, 'with test-bench, online: no Test bench');
  await p.close();
  // The public demo leaves the kiosk's (home-only) part out entirely.
  check(!/kSave/.test(fs.readFileSync(path.join(OUT, 'feat_demo_kiosk.html'), 'utf8')), 'demo: kiosk set-up left out');
  check(!/tbRun/.test(fs.readFileSync(path.join(OUT, 'feat_demo_kiosk.html'), 'utf8')), 'demo: Test bench left out');

  await b.close(); console.log(fails ? fails + ' failed' : 'all passed'); process.exit(fails ? 1 : 0);
})();
