// pro_names_test.js - SmartThermal Pro (v0.27.0-s3) preview tests: names on online prints, Show my name, the local-address note. Playwright; build dist/ first.
const { chromium } = require('playwright');
const DIST = 'file://' + require('path').resolve(__dirname, '../dist') + '/';
let fails = 0; const check = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) fails++; };
const sleep = ms => new Promise(r => setTimeout(r, ms));
async function open(b, q, level) {
  const p = await b.newPage({ viewport: { width: 430, height: 1000 } }); p.errs = [];
  p.on('pageerror', e => p.errs.push(e.message));
  await p.goto(DIST + q); await p.evaluate(l => localStorage.setItem('level', String(l)), level); await p.reload(); await sleep(1200); return p;
}
(async () => {
  const b = await chromium.launch();
  // Online, Pro, names required, Basic level
  let p = await open(b, 'preview.html?view=online&pro=1', 1);
  check(await p.isVisible('#myName'), 'online Pro: name box shows (even at Basic)');
  check(/printed small/.test(await p.getAttribute('#myName', 'placeholder')), 'not required: placeholder says printed small');
  await p.click('#pvBar a[data-names]'); await sleep(16000);   // next status poll (15 s online)
  check(/needed/.test(await p.getAttribute('#myName', 'placeholder')), 'required: placeholder says needed');
  await p.fill('#text', 'Hello from the web'); await p.click('#print'); await sleep(800);
  const toast = await p.evaluate(() => document.body.innerText);
  const jobs0 = await p.evaluate(() => window.__fakeUnit.state.jobs.length + window.__fakeUnit.pro.wait.length + (window.__fakeUnit.pro.cur ? 1 : 0));
  check(jobs0 === 0 && /Enter your name to print/.test(toast), 'required + empty: nothing sent, "Enter your name to print"');
  check(await p.evaluate(() => document.getElementById('myName').classList.contains('need')), 'name box is highlighted');
  await p.fill('#myName', 'Zoë  Smith'); await p.click('#print'); await sleep(6000);
  const pr = await p.evaluate(() => window.__fakeUnit.state.jobs.map(j => ({ from: j.from, src: j.src })));
  check(pr.length === 1 && pr[0].from === 'Zoe Smith' && pr[0].src === 'Zoe Smith, online', 'text print carries the name (accents dropped): ' + JSON.stringify(pr));
  const paper = await p.evaluate(() => Array.from(document.querySelectorAll('.pvText')).map(d => d.textContent + '|' + d.style.textAlign));
  check(paper.some(t => t === 'from Zoe Smith|right'), 'virtual paper: "from Zoe Smith" at the right');
  check(await p.evaluate(() => localStorage.getItem('myName')) === 'Zoë  Smith', 'name remembered on this device');
  // Preferences: ticked and greyed out while required
  await p.evaluate(() => { document.querySelectorAll('details').forEach(d => d.open = true); localStorage.setItem('level', '4'); });
  check(await p.evaluate(() => { const c = document.getElementById('pShowName'); return c.checked && c.disabled; }), 'required: "Show my name" ticked and greyed out');
  const more = await p.evaluate(() => { const m = document.getElementById('pMore'); return getComputedStyle(m).display + ' ' + m.textContent + ' ' + (m.querySelector('a') || {}).href; });
  check(/More settings/.test(more) && /http:\/\/print\.local\//.test(more), 'online: "More settings" points to the local address: ' + more);
  // Not required: untick -> name not sent
  await p.click('#pvBar a[data-names]'); await sleep(16000);
  check(await p.evaluate(() => { const c = document.getElementById('pShowName'); return !c.disabled; }), 'not required: "Show my name" can be changed');
  await p.evaluate(() => { const c = document.getElementById('pShowName'); c.checked = false; c.dispatchEvent(new Event('change')); });
  await p.fill('#text', 'No name please'); await p.click('#print'); await sleep(6000);
  const last = await p.evaluate(() => { const j = window.__fakeUnit.state.jobs; return j[j.length - 1]; });
  check(last && !last.from && /not printed/.test(await p.getAttribute('#myName', 'placeholder')), 'unticked: printed without the name');
  check(p.errs.length === 0, 'no page errors ' + p.errs.join('|'));
  await p.close();
  // Home, Pro: no name box; Settings shows the tick box
  p = await open(b, 'preview.html?view=home&pro=1', 4);
  check(!(await p.isVisible('#myName')), 'home: no name box');
  await p.evaluate(() => { const d = document.getElementById('settings') || document.querySelector('details#online'); });
  const hasRow = await p.evaluate(async () => { const d = document.getElementById('online'); if (!d) return 'no online section';
    let x = d; while (x) { if (x.tagName === 'DETAILS') x.open = true; x = x.parentElement; }
    d.dispatchEvent(new Event('toggle')); await new Promise(r => setTimeout(r, 800));
    return getComputedStyle(document.getElementById('oNamesRow')).display; });
  check(hasRow !== 'none' && hasRow !== 'no online section', 'home Settings: "Visitors must enter a name" shown (' + hasRow + ')');
  await p.close();
  // Original unit online: no name box
  p = await open(b, 'preview.html?view=online', 4);
  check(!(await p.isVisible('#myName')), 'original unit online: no name box');
  await p.evaluate(() => document.querySelectorAll('details').forEach(d => d.open = true));
  check(await p.evaluate(() => getComputedStyle(document.getElementById('pShowNameRow')).display === 'none'), 'original unit online: no "Show my name"');
  await p.close();
  await b.close(); console.log(fails ? fails + ' FAILED' : 'ALL PASS'); process.exit(fails ? 1 : 0);
})();
