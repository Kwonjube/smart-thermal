// "Try anyway" (0.27.0-s6): a photo the page guesses too long online is
// refused once with the tick on offer; ticked, the unit decides. One print only.
const puppeteer = require('puppeteer-core'); const sleep = ms => new Promise(r => setTimeout(r, ms));
const path = require('path'), fs = require('fs');
const { build, version } = require('../SmartThermal/tools/build_pages.js');
let fails = 0; const check = (ok, m) => { console.log((ok ? 'ok   ' : 'FAIL ') + m); if (!ok) fails++; };
const OUT = path.join(__dirname, 'out'); fs.mkdirSync(OUT, { recursive: true });
fs.writeFileSync(path.join(OUT, 'try_anyway.html'), build({ version: version(), demo: false }));
(async () => {
  const b = await puppeteer.launch({ executablePath: require('./chrome'), args: ['--no-sandbox'] });
  const p = await b.newPage(); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto(require('url').pathToFileURL(path.join(OUT, 'try_anyway.html')).href + '?view=online');
  // A long chart, made here: noise compresses badly, so it lands over the page's guess.
  const chart = await p.evaluate(() => { const c = document.createElement('canvas'); c.width = 576; c.height = 6800; const x = c.getContext('2d'); x.fillStyle = '#fff'; x.fillRect(0, 0, 576, 6800); let s = 5; const r = () => (s = s * 16807 % 2147483647) / 2147483647; for (let i = 0; i < 5200; i++) { const v = r() * 255 | 0; x.fillStyle = 'rgb(' + v + ',' + v + ',' + v + ')'; x.fillRect(r() * 576, r() * 6800, 6 + r() * 30, 6 + r() * 30); } return c.toDataURL('image/png').split(',')[1]; });
  const CHART = path.join(OUT, 'chart.png'); fs.writeFileSync(CHART, Buffer.from(chart, 'base64'));
  await p.evaluate(() => { localStorage.clear(); localStorage.setItem('prefs', '{}'); }); await p.reload(); await sleep(1500);
  check(await p.$eval('#iforceRow', e => getComputedStyle(e).display === 'none'), 'no Try anyway before a refusal');
  await (await p.$('#ifile')).uploadFile(CHART); await sleep(3000);
  const prog = () => p.$eval('#iprog', e => e.textContent);
  const waitEnd = async () => { for (let i = 0; i < 120; i++) { await sleep(500); const t = await prog(); if (/printed|failed/.test(t)) return t; } return prog(); };
  await p.$eval('#iprint', e => e.click()); let t = await waitEnd();
  check(/0 printed, 1 failed \(too long for the printer \(\d+ KB, room for about \d+ KB\).*tick Try anyway/.test(t), 'refused at once: ' + t);
  check(await p.$eval('#iforceRow', e => getComputedStyle(e).display !== 'none'), 'Try anyway shown after the refusal');
  await p.$eval('#iforce', e => e.click()); await p.$eval('#iprint', e => e.click()); await sleep(300); t = await waitEnd();
  check(/^1 printed$/.test(t.trim()), 'with Try anyway the unit takes it: ' + t);
  check(await p.$eval('#iforce', e => !e.checked), 'tick cleared after the print (one print only)');
  check(!errs.length, 'no page errors ' + (errs[0] || ''));
  await b.close(); console.log(fails ? fails + ' failed' : 'all passed'); process.exit(fails ? 1 : 0);
})();
