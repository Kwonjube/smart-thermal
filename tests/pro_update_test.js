// pro_update_test.js - SmartThermal Pro (v0.27.0-s3) preview tests: Settings > Updates and the update banner. Playwright; build dist/ first.
const { chromium } = require('playwright');
const DIST = 'file://' + require('path').resolve(__dirname, '../dist') + '/';
let fails = 0; const check = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) fails++; };
const sleep = ms => new Promise(r => setTimeout(r, ms));
async function open(b, q, level) {
  const p = await b.newPage({ viewport: { width: 430, height: 1000 } }); p.errs = [];
  p.on('pageerror', e => p.errs.push(e.message));
  await p.goto(DIST + q); await p.evaluate(l => localStorage.setItem('level', String(l)), level); await p.reload(); await sleep(1500); return p;
}
const openUpdates = p => p.evaluate(async () => { const d = document.getElementById('updates'); let x = d; while (x) { if (x.tagName === 'DETAILS') x.open = true; x = x.parentElement; }
  d.dispatchEvent(new Event('toggle')); await new Promise(r => setTimeout(r, 600)); });
(async () => {
  const b = await chromium.launch();
  let p = await open(b, 'preview.html?view=home&pro=1', 4);
  check(await p.evaluate(() => getComputedStyle(document.getElementById('updates')).display !== 'none'), 'Pro home: Settings has Updates');
  await openUpdates(p);
  const V = require('../SmartThermal/tools/build_pages.js').version();
  check((await p.textContent('#uState')).includes('This printer: v' + V + ' Pro'), 'Updates shows the version: ' + await p.textContent('#uState'));
  await p.click('#uCheck'); await sleep(2600);
  check(/0\.27\.1 is available/.test(await p.textContent('#uState')) && await p.isVisible('#uInstall'), 'Check now finds 0.27.1 and offers Install');
  check(await p.isVisible('#updCard') && /Update available: v0\.27\.1 Pro/.test(await p.textContent('#updCard')), 'banner at the top: Update available');
  // Upload of a wrong file
  await p.setInputFiles('#uFile', { name: 'photo.jpg', mimeType: 'image/jpeg', buffer: Buffer.from('xx') }); await sleep(800);
  check(/Not installed: not a SmartThermal update file/.test(await p.textContent('#uProg')), 'a wrong file is refused: ' + await p.textContent('#uProg'));
  await p.click('#updGo'); await sleep(1600);
  check(/Installing \d+%/.test(await p.textContent('#uState')) || /installed/.test(await p.textContent('#uState')), 'Install shows progress: ' + await p.textContent('#uState'));
  await sleep(4000);
  check(/0\.27\.1 is installed\. The printer restarts/.test(await p.textContent('#uState')), 'installed, restarts when idle: ' + await p.textContent('#uState'));
  const reloaded = await p.waitForEvent('load', { timeout: 15000 }).then(() => true).catch(() => false);
  check(reloaded, 'page reloads itself on the new version');
  check(p.errs.length === 0, 'no page errors ' + p.errs.join('|'));
  await p.close();
  // Later hides the banner for this session
  p = await open(b, 'preview.html?view=home&pro=1', 1);
  await p.evaluate(() => window.api('/api/system/update/check', { method: 'POST' })); await sleep(17000);
  check(await p.isVisible('#updCard'), 'banner shows at Basic level too (after the next status)');
  await p.click('#updLater'); await sleep(300);
  check(!(await p.isVisible('#updCard')), 'Later hides it');
  await p.close();
  p = await open(b, 'preview.html?view=online&pro=1', 4);
  check(!(await p.isVisible('#updates')) && !(await p.isVisible('#updCard')), 'online: no updates anywhere');
  await p.close();
  p = await open(b, 'preview.html?view=home', 4);
  check(await p.evaluate(() => getComputedStyle(document.getElementById('updates')).display === 'none'), 'original unit: no Updates section');
  await p.close();
  await b.close(); console.log(fails ? fails + ' FAILED' : 'ALL PASS'); process.exit(fails ? 1 : 0);
})();
