// Templates and the designer (0.27.0-s7), in the preview page: every starter
// prints; the designer's tools are used with a real mouse and finger; saving,
// editing, copying, deleting; drafts and saved prints; hostile designs.
const puppeteer = require('puppeteer-core'); const sleep = ms => new Promise(r => setTimeout(r, ms));
const path = require('path'), fs = require('fs'), zlib = require('zlib');
const { build, version } = require('../SmartThermal/tools/build_pages.js');
const W = '../SmartThermal/src/features/designer/';
let fails = 0; const check = (ok, m) => { console.log((ok ? 'ok   ' : 'FAIL ') + m); if (!ok) fails++; };
const OUT = path.join(__dirname, 'out'); fs.mkdirSync(OUT, { recursive: true });
fs.writeFileSync(path.join(OUT, 'dz.html'), build({ version: version(), demo: false }));
fs.writeFileSync(path.join(OUT, 'dz_demo.html'), build({ version: version(), demo: true }));

// The header the firmware is built from matches the files in web/.
{ const w = require(W + 'web/build.js'), h = fs.readFileSync(path.join(__dirname, W, 'DesignerFiles.h'), 'utf8');
  const got = n => Buffer.from(h.split('DZF_' + n.replace(/\W/g, '_') + '[] PROGMEM = {')[1].split('}')[0].replace(/\s/g, '').split(',').filter(Boolean).map(Number));
  check(h.includes('"' + w.ver() + '"') && zlib.gunzipSync(got('designer.js.gz')).toString() === w.script() && Object.entries(w.files()).every(([n, b]) => n.endsWith('.gz') || got(n).equals(b)),
        'DesignerFiles.h is up to date with web/'); }

(async () => {
  const b = await puppeteer.launch({ executablePath: require('./chrome'), args: ['--no-sandbox'] });
  const errs = []; let answer = true;
  const open = async (file, q, vp) => { const p = await b.newPage(); p.on('pageerror', e => errs.push(e.message)); p.on('dialog', d => answer ? d.accept() : d.dismiss()); await p.setViewport(vp || { width: 1280, height: 900 });
    await p.goto(require('url').pathToFileURL(path.join(OUT, file)).href + q); await p.evaluate(() => { localStorage.clear(); localStorage.setItem('prefs', '{}'); }); await p.reload(); await sleep(900); return p; };
  const tap = (p, s) => p.$eval(s, e => e.click());
  const btn = (p, t) => p.evaluate(t => { const x = [...document.querySelectorAll('#dz button')].find(q => q.textContent === t && !q.disabled); if (!x) throw new Error('no button ' + t); x.click(); }, t);
  const sty = (p, t) => p.evaluate(t => { const x = [...document.querySelectorAll('#dzy button')].find(q => q.textContent === t && !q.disabled); if (!x) throw new Error('no styler button ' + t); x.click(); }, t);
  const jobs = p => p.evaluate(() => window.__fakeUnit.state.jobs.map(j => ({ type: j.type, q: j.q })));
  const tpl = p => p.evaluate(() => { const T = window.__fakeUnit.state.tpl; return { list: T.list.map(t => ({ id: t.id, name: t.name, rev: t.rev })), hidden: T.hidden }; });
  const doc = p => p.evaluate(() => JSON.parse(JSON.stringify(DZ_EDIT.doc)));
  const style = async p => { await p.select('#tstyle', 'design'); await p.waitForFunction(() => document.querySelectorAll('#dzPick option').length > 0 && document.getElementById('tcv').height > 50, { timeout: 15000 }); await sleep(300); };
  // A point of the design, in dots, to a point on the screen.
  const scr = (p, x, y) => p.evaluate((x, y) => { const c = document.querySelectorAll('#dzw canvas')[1], r = c.getBoundingClientRect(), k = r.width / DZ_EDIT.doc.w; return [r.left + x * k, r.top + y * k]; }, x, y);
  const dragTo = async (p, a, z) => { const [x0, y0] = await scr(p, ...a), [x1, y1] = await scr(p, ...z); await p.mouse.move(x0, y0); await p.mouse.down(); for (let i = 1; i <= 8; i++) await p.mouse.move(x0 + (x1 - x0) * i / 8, y0 + (y1 - y0) * i / 8); await p.mouse.up(); await sleep(150); };

  let p = await open('dz.html', '?view=home');
  check(!(await p.evaluate(() => !!window.DZ)), 'the designer is not fetched until a template is used');
  await style(p);
  const names = await p.$$eval('#dzPick option', o => o.map(x => x.textContent));
  check(['Movie', 'Circus', 'Kinky', 'Pizza', '2 for 1', 'Date night', 'I O U'].every(n => names.includes('Coupon: ' + n)), 'seven coupon starters: ' + names.join(', '));
  check(await p.$eval('#print', e => e.textContent) === 'Print template' && await p.$eval('#text', e => getComputedStyle(e).display === 'none'), 'the text box makes way for the form');
  const keys = await p.$$eval('#dzPick option', o => o.map(x => x.value));
  let sharp = true; for (const k of keys) { await p.select('#dzPick', k); await sleep(500); const ink = await p.evaluate(() => { const c = document.getElementById('tcv'), d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data; let n = 0; for (let i = 0; i < d.length; i += 4) if (d[i] === 0) n++; return n / (d.length / 4); }); if (!(ink > 0.004 && ink < 0.5)) { sharp = false; console.log(k, ink); } }
  check(sharp, 'every starter draws something, none is mostly ink');
  check(await p.evaluate(() => ['ST Clear', 'ST Narrow', 'ST Western', 'ST Script', 'ST Comic'].every(f => [...document.fonts].some(x => x.family.replace(/"/g, '') === f && x.status === 'loaded'))), 'the printer\u2019s own fonts are used');

  // Fill in and print; the number goes up; whole and compressed.
  await p.select('#dzPick', 's:coupon-circus'); await sleep(500);
  const field = l => p.evaluate(l => [...document.querySelectorAll('#dzFields label')].find(x => x.textContent === l).htmlFor, l);
  const before = await p.evaluate(() => document.getElementById('tcv').toDataURL());
  await p.type('#' + await field('To'), 'Alex'); await sleep(600);
  check(await p.evaluate(() => document.getElementById('tcv').toDataURL()) !== before, 'a filled-in name shows in the preview');
  check(/^\d{4}-\d\d-\d\d$/.test(await p.$eval('#' + await field('Expiry date'), e => e.value)), 'expiry starts 90 days from today');
  await tap(p, '#print'); await sleep(3000);
  let j = await jobs(p); check(j.length === 1 && j[0].q.cut === '1', 'printed as one job with a cut');
  check(await p.$eval('#' + await field('Coupon number'), e => e.value) === '0002', 'coupon number went up to 0002');
  await p.select('#dzPick', 's:photostrip'); await sleep(500); await tap(p, '#print'); await sleep(3500);
  j = await jobs(p); check(j.length === 2 && +j[1].q.rows > 1000, 'a long template goes whole, compressed (' + j[1].q.rows + ' rows in one job)');

  // Save it (words only) and as a draft, change the card, bring it back.
  await p.select('#dzPick', 's:coupon-circus'); await sleep(400); await tap(p, '#tsave'); await sleep(500);
  await p.select('#dzPick', 's:coupon-pizza'); await sleep(400);
  const it = await p.evaluate(() => window.__fakeUnit.state.items.s[0]);
  check(/^Coupon: Circus/.test(it.title) && it.src.ext.key === 's:coupon-circus' && Object.values(it.src.ext.vals).includes('Alex'), 'saved print keeps the template and the words: ' + it.title);
  await tap(p, '#dhTitle'); await sleep(500); await p.$eval('#dbList .it', e => e.click()); await sleep(900);
  check(await p.$eval('#dzPick', e => e.value) === 's:coupon-circus' && await p.$eval('#' + await field('To'), e => e.value) === 'Alex', 'opening it brings both back');
  await p.select('#dzPick', 's:coupon-pizza'); await sleep(400);
  if (!await p.$eval('#drawer', e => e.classList.contains('open'))) { await tap(p, '#dhTitle'); await sleep(400); } await p.$eval('#dbList button', e => e.click()); await sleep(3500);
  j = await jobs(p); check(j.length === 3 && await p.$eval('#dzPick', e => e.value) === 's:coupon-pizza', 'Print in Saved prints it and leaves the card alone');
  await tap(p, '#tsched'); await sleep(200); await tap(p, '#sGo'); await sleep(900);
  check(await p.evaluate(() => window.__fakeUnit.state.items.p.length === 1 && window.__fakeUnit.state.items.p[0].ready), 'a template can be scheduled');

  // ---- The designer, new design, real mouse ------------------------------
  await tap(p, '#dzNew'); await sleep(500);
  check(await p.$('#dz') !== null, 'New opens the designer');
  await btn(p, 'Save'); await sleep(200); check(await p.$('#dz') !== null, 'a template needs a name to be saved');
  await p.type('#dz .dzb input', 'My coupon');
  await btn(p, 'Text'); await sleep(200); await p.$eval('#dz_e_s', e => { e.value = 'Hello'; e.dispatchEvent(new Event('input')); }); await sleep(200);
  let d = await doc(p), e = d.els[0]; check(e.s === 'Hello' && Math.abs(e.x + e.w / 2 - d.w / 2) < 2, 'text added, centred');
  const mid = e => [e.x + e.w / 2, e.y + e.h / 2];
  await dragTo(p, mid(e), [mid(e)[0] + 63, mid(e)[1] + 141]); let d2 = await doc(p), f = d2.els[0];
  check(f.x > e.x + 40 && f.y > e.y + 60 && f.x % 8 === 0 && f.y % 8 === 0, 'dragging moves it and snaps to the 1 mm grid (' + f.x + ', ' + f.y + ')');
  await dragTo(p, mid(f), [d.w / 2 + 3, mid(f)[1]]); f = (await doc(p)).els[0]; check(Math.abs(f.x + f.w / 2 - d.w / 2) <= 1, 'near the centre it lines up with the centre');
  await dragTo(p, [f.x + f.w, f.y + f.h], [f.x + f.w * 1.4, f.y + f.h * 1.4]); let g = (await doc(p)).els[0]; check(g.z > f.z * 1.2 && g.w > f.w * 1.2, 'the corner handle makes it bigger (' + f.z + ' to ' + g.z + ')');
  const rh = await p.evaluate(() => 26 / (document.querySelector('#dzw').clientWidth / DZ_EDIT.doc.w)); await dragTo(p, [g.x + g.w / 2, g.y - rh], [g.x + g.w / 2 + 200, g.y + g.h / 2]); g = (await doc(p)).els[0]; check(g.r === 90, 'the round handle turns it, catching at 90 (' + g.r + ')');
  await btn(p, 'Duplicate'); await sleep(200); check((await doc(p)).els.length === 2, 'Duplicate');
  await btn(p, 'Back'); await sleep(200); d = await doc(p); check(d.els[0].i === 2, 'Back puts it behind');
  await btn(p, 'Lock'); await sleep(200); e = (await doc(p)).els[0]; await dragTo(p, mid(e), [mid(e)[0] - 80, mid(e)[1]]); d = await doc(p); check(d.els.find(x => x.i === 2).x === e.x && d.els.find(x => x.i === 2).lock === 1, 'a locked element stays put');
  await tap(p, '#dz [title=Undo]'); await sleep(150); for (let i = 0; i < 40; i++) await tap(p, '#dz [title=Undo]'); await sleep(200); check((await doc(p)).els.length === 0, 'Undo goes all the way back');
  for (let i = 0; i < 40; i++) await tap(p, '#dz [title=Redo]'); await sleep(200); check((await doc(p)).els.length === 2, 'Redo brings it all back');
  await p.evaluate(() => DZ_EDIT.select(0));
  await btn(p, 'Tear-off'); await dragTo(p, [430, 5], [574, 318]); d = await doc(p); e = d.els.find(x => x.t === 'tear'); check(e && e.y === 0 && e.x + e.w === 576 && e.h === d.h && Math.abs(e.x - 432) <= 8, 'tear-off drawn by dragging, fitted to the edges');
  await p.evaluate(() => DZ_EDIT.select(0)); await btn(p, 'Tear-off'); await dragTo(p, [4, 200], [420, 316]); check((await doc(p)).els.filter(x => x.t === 'tear').length === 2, 'a second, separate tear-off');
  await p.evaluate(() => DZ_EDIT.select(0)); for (const k of ['Expiry date', 'Coupon number', 'To', 'From', 'Redeemed box', 'Message', 'Terms', 'Space to write']) { await p.select('#dz select[aria-label="Add a field"]', k); await sleep(80); await p.evaluate(() => DZ_EDIT.select(0)); }
  d = await doc(p); check(d.els.length === 12 && d.els.filter(x => x.k).length === 6 && d.els.some(x => x.t === 'write') && d.els.some(x => x.s === 'Redeemed' && x.tick), 'every optional field can be added');
  await btn(p, 'Symbol'); await btn(p, 'Done'); await btn(p, 'Line'); await btn(p, 'Done'); await btn(p, 'Box'); await btn(p, 'Done'); await btn(p, 'QR code'); await btn(p, 'Done');
  const [ch] = await Promise.all([p.waitForFileChooser(), btn(p, 'Picture')]); await ch.accept([path.join(__dirname, 'photo.jpg')]); await sleep(1500); await sty(p, 'Use'); await sleep(900);
  d = await doc(p); e = d.els.find(x => x.t === 'pic'); check(e && e.d.length > 1000 && e.d.length < 60000, 'picture added, shrunk to ' + (e ? Math.round(e.d.length / 1024) : 0) + ' KB');
  await p.evaluate(() => DZ_EDIT.select(0)); await p.evaluate(() => document.querySelectorAll('#dzp details').forEach(x => x.open = true));
  await p.select('#dz_theme', 'pizza'); await sleep(300); d = await doc(p); check(d.border.s === 'check' && d.els.find(x => x.t === 'sym').s === 'pizza', 'a theme changes the border and symbols');
  for (const [s, k] of [['#dz_b_s', 'BORDERS'], ['#dz_g_p', 'PATTERNS'], ['#dz_d_shape', 'SHAPES'], ['#dz_d_corner', 'CORNERS']]) { const vs = await p.evaluate(k => Object.keys(DZ[k]), k); for (const v of vs) { await p.evaluate((s, v) => { const x = document.querySelector(s); if (x) { x.value = v; x.dispatchEvent(new Event('change')); } }, s, v); await sleep(60); } if (k === 'SHAPES') await p.evaluate(() => { const x = document.querySelector('#dz_d_shape'); x.value = 'rect'; x.dispatchEvent(new Event('change')); }); }
  check(!errs.length, 'every border, pattern, shape and corner draws ' + (errs[0] || ''));
  await btn(p, 'Save'); await sleep(900); let T = await tpl(p); check(await p.$('#dz') === null && T.list.length === 1 && T.list[0].name === 'My coupon' && await p.$eval('#dzPick', e => e.selectedOptions[0].textContent) === 'My coupon', 'saved on the printer and chosen');

  // Edit again; another device got in first; leaving with changes asks.
  await tap(p, '#dzEdit'); await sleep(500); answer = false; await btn(p, 'Close'); await sleep(200); check(await p.$('#dz') === null, 'closing without changes does not ask');
  await tap(p, '#dzEdit'); await sleep(500); await btn(p, 'Text'); await sleep(200); await btn(p, 'Close'); await sleep(200); check(await p.$('#dz') !== null, 'closing with changes asks first'); answer = true;
  await btn(p, 'Save'); await sleep(900); T = await tpl(p); check(T.list.length === 1 && T.list[0].rev === 2, 'saving again replaces it');
  await tap(p, '#dzEdit'); await sleep(500); await p.evaluate(() => { window.__fakeUnit.state.tpl.list[0].rev++; }); await btn(p, 'Text'); await sleep(200); await btn(p, 'Save'); await sleep(900); T = await tpl(p); check(T.list.length === 2, 'changed on another device meanwhile: yours is kept as a new one');
  await tap(p, '#dzDel'); await sleep(600); await tap(p, '#dzDel'); await sleep(600); check((await tpl(p)).list.length < 2, 'a template can be deleted');

  // Starters behave like your own: edit, delete, bring back.
  await p.select('#dzPick', 's:coupon-iou'); await sleep(400); await tap(p, '#dzEdit'); await sleep(500); await btn(p, 'Text'); await sleep(200); await btn(p, 'Save'); await sleep(900); T = await tpl(p);
  check(T.hidden.includes('coupon-iou') && T.list.some(t => t.name === 'Coupon: I O U'), 'an edited starter becomes yours');
  await p.select('#dzPick', 's:coupon-movie'); await sleep(300); await tap(p, '#dzDel'); await sleep(600); check((await tpl(p)).hidden.includes('coupon-movie') && !(await p.$$eval('#dzPick option', o => o.map(x => x.value))).includes('s:coupon-movie'), 'a starter can be deleted');
  await tap(p, '#dzBack'); await sleep(600); check((await p.$$eval('#dzPick option', o => o.map(x => x.value))).includes('s:coupon-movie'), 'Bring back the starters');

  // Lengthening strips push down; fixed coupons shrink the text; sideways turns.
  const m = await p.evaluate(async () => { const r = DZ.clean(DZ_STARTERS.recipe), c = DZ.clean(DZ_STARTERS['coupon-movie']); await DZ.prepare(r); const i = r.els.find(e => e.k === 'Ingredients').i, long = Array.from({ length: 12 }, (_, k) => 'Thing ' + k).join('\n'), a = DZ.arrange(r, null), b = DZ.arrange(r, { [i]: long });
    const g = c.els.find(e => e.k === 'Good for').i, x = DZ.arrange(c, { [g]: 'A much longer promise than there is room for, going on and on about popcorn' }), s = DZ.clean({ w: 1200, h: 400, side: 1, border: { s: 'solid' }, els: [] }), q = DZ.print(s, null, 576), n = DZ.print(DZ.clean({ w: 576, h: 300, els: [] }), null, 384);
    return { grew: b.h - a.h, moved: b.els.find(e => e.k === 'Method').y - a.els.find(e => e.k === 'Method').y, ch: x.h === c.h, z: x.T[g].z, z0: c.els.find(e => e.i === g).z, side: [q.width, q.rows], narrow: [n.width, n.rows] }; });
  check(m.grew > 200 && Math.abs(m.grew - m.moved) < 2, 'recipe: more ingredients push the method down ' + m.moved + ' dots');
  check(m.ch && m.z < m.z0, 'coupon: long words shrink to fit (' + m.z0 + ' to ' + m.z + '), size unchanged');
  check(m.side.join() === '576,1200' && m.narrow.join() === '384,200', 'sideways and narrow paper: ' + JSON.stringify([m.side, m.narrow]));

  // A design made to do harm is only ever data.
  const bad = await p.evaluate(() => { const c = DZ.clean({ name: '<img src=x onerror=alert(1)>', w: 1e9, h: 'x', border: { s: 'constructor', sym: '__proto__' }, els: [{ t: 'pic', d: 'https://evil.example/x.png' }, { t: 'text', f: '__proto__', s: { a: 1 }, z: -5, k: '<b>hi</b>', evil: 1 }, { t: 'constructor' }, null, { t: 'sym', s: 'toString' }], imgs: [{ i: 1, d: 'https://evil.example/y.png' }, { i: '__proto__', d: 7 }] }); DZ.render(c, null, 0.2); return { w: c.w, h: c.h, s: c.border.s, y: c.border.sym, n: c.els.length, d: c.els[0].d, f: c.els[1].f, ev: 'evil' in c.els[1], sy: c.els[2].s }; });
  check(bad.w === 4000 && bad.h === 320 && bad.s === 'none' && bad.y === 'star' && bad.n === 3 && bad.d === '' && bad.f === 'clear' && !bad.ev && bad.sy === 'star', 'a hostile design is reduced to known, safe values');
  await p.close();

  // ---- Photos as symbols, looks, zoom (0.27.0-s8) ---------------------------
  p = await open('dz.html', '?view=home'); await style(p); await p.select('#dzPick', 's:coupon-date'); await sleep(500); await tap(p, '#dzEdit'); await sleep(600);
  const sid = (await doc(p)).els.find(x => x.t === 'sym').i; await p.evaluate(i => DZ_EDIT.select(i), sid); await sleep(200);
  const [c2] = await Promise.all([p.waitForFileChooser(), btn(p, '+ Photo')]); await c2.accept([path.join(__dirname, 'photo.jpg')]); await sleep(1500);
  const looks = await p.$$eval('#dzy [data-look]', q => q.map(x => x.dataset.look)); check(looks.length === 8 && await p.$eval('#dzy [data-look].on', q => q.dataset.look) === 'clean', 'eight looks, the one for this theme chosen: ' + looks);
  await sty(p, 'Trace round it'); await sleep(300); let R = await p.$eval('#dzyb .cv canvas', q => { const r = q.getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; }); const at = a => [R[0] + R[2] * (0.5 + 0.3 * Math.cos(a)), R[1] + R[3] * (0.5 + 0.4 * Math.sin(a))];
  await p.mouse.move(...at(0)); await p.mouse.down(); for (let i = 1; i <= 40; i++) await p.mouse.move(...at(i / 40 * 6.2)); await p.mouse.up(); await sleep(400); await sty(p, 'Snap to the edge'); await sleep(400); await sty(p, 'Use'); await sleep(900);
  d = await doc(p); e = d.els.find(x => x.i === sid); const im = d.imgs[0]; check(e.s === 'p:1' && d.imgs.length === 1 && im.cut.length > 20 && im.m === 'clean' && im.d.length < 28000, 'a traced photo stands where the symbol was (' + Math.round(im.d.length / 1024) + ' KB)');
  check(e.x >= 0 && e.y >= 0 && e.x + e.w <= d.w && e.y + e.h <= d.h, 'and stays on the paper'); check(await p.$$eval('#dzp .sy button', q => q.filter(x => x.title === 'your photo').length) === 1, 'it is among the symbols from now on');
  await p.evaluate(() => DZ_EDIT.select(0)); await p.evaluate(() => document.querySelectorAll('#dzp details').forEach(x => x.open = true)); await p.select('#dz_theme', 'pizza'); await sleep(400); d = await doc(p); check(d.imgs[0].m === 'comic' && d.els.find(x => x.i === sid).s === 'p:1', 'a theme restyles the photo and keeps it');
  await p.evaluate(i => DZ_EDIT.select(i), sid); await btn(p, 'Change look or outline'); await sleep(900); check(await p.$eval('#dzy [data-look].on', q => q.dataset.look) === 'comic', 'the look can be changed later, outline kept'); await p.$eval('#dzy [data-look=dots]', q => q.click()); await sty(p, 'Use'); await sleep(700); d = await doc(p); check(d.imgs.length === 1 && d.imgs[0].m === 'dots' && d.imgs[0].cut.length > 20, 'changed in place');
  const w1 = await p.$eval('#dzw', q => q.clientWidth); await btn(p, '+'); await btn(p, '+'); await sleep(200); const w2 = await p.$eval('#dzw', q => q.clientWidth); check(Math.abs(w2 / w1 - 1.96) < 0.03, 'zoom in (' + w1 + ' to ' + w2 + ')');
  await p.evaluate(i => DZ_EDIT.select(i), sid); await p.evaluate(() => { const e = DZ_EDIT.doc.els.find(x => /^p:/.test(x.s || '')), s = document.querySelector('#dzs'), k = document.querySelector('#dzw').clientWidth / DZ_EDIT.doc.w; s.scrollLeft = (e.x + e.w / 2) * k - s.clientWidth / 2; s.scrollTop = (e.y + e.h / 2) * k - s.clientHeight / 2; }); await sleep(200);
  e = (await doc(p)).els.find(x => x.i === sid); await dragTo(p, mid(e), [mid(e)[0] - 46, mid(e)[1]]); f = (await doc(p)).els.find(x => x.i === sid); check(Math.abs(e.x - 46 - f.x) < 14, 'dragging is right when zoomed in (' + e.x + ' to ' + f.x + ')');
  await btn(p, '196%'); await sleep(200); check(await p.$eval('#dzw', q => q.clientWidth) === w1, 'and back to the whole template');
  await btn(p, 'Save'); await sleep(900); check((await tpl(p)).list.length === 1 && (await p.evaluate(() => JSON.parse(window.__fakeUnit.state.tpl.list[0].data).imgs.length)) === 1, 'saved with its photo'); await tap(p, '#print'); await sleep(3000); check((await jobs(p)).length === 1, 'and printed');
  await tap(p, '#dzEdit'); await sleep(600); await p.evaluate(i => DZ_EDIT.select(i), sid); await btn(p, 'Delete'); await btn(p, 'Save'); await sleep(900); check((await p.evaluate(() => JSON.parse(window.__fakeUnit.state.tpl.list[0].data).imgs.length)) === 0, 'a photo no longer used is not kept');

  // ---- Settings > Templates; other printers ---------------------------------
  await p.evaluate(() => { document.getElementById('dzSet').open = true; }); await sleep(600);
  const rows = await p.$$eval('#dzSetList select', q => q.map(s => [s.getAttribute('aria-label').slice(9), s.value, s.options.length])); check(rows.length === 10 && rows[0].join() === 'Coupon: Date night,1,3' && rows[1][2] === 2, 'every template listed; new ones Visible: ' + rows.length);
  const setTo = async (n, v) => { await p.evaluate((n, v) => { const s = document.querySelector('#dzSetList select[aria-label="Who sees ' + n + '"]'); s.value = v; s.dispatchEvent(new Event('change')); }, n, v); await sleep(400); };
  await setTo('Coupon: Date night', '2'); await setTo('Coupon: Kinky', '0'); check(await p.evaluate(() => { const T = window.__fakeUnit.state.tpl.share; return T[1] === 2 && T['coupon-kinky'] === 0; }), 'Public and Private are saved');
  await p.evaluate(() => document.querySelector('#dzPick').dispatchEvent(new Event('focus'))); await tap(p, '#dzBack'); await sleep(500); await p.select('#dzPick', 's:coupon-kinky'); await sleep(500); await tap(p, '#dzCopy'); await sleep(600); await btn(p, 'Save'); await sleep(900); check(await p.evaluate(() => { const T = window.__fakeUnit.state.tpl, t = T.list.find(x => x.name === 'Coupon: Kinky copy'); return t && T.share[t.id] === 0; }), 'a copy of a Private one is Private');
  check(await p.evaluate(async () => { const g = async q => (await (await fetch('/api/templates' + q)).json()), i = await g('/public'); return i.list.length === 1 && (await g('/public?id=1')).els.length > 3; }), 'the Public one can be fetched');
  await tap(p, '#dzMore'); await sleep(900); check((await p.$$eval('#dzPick optgroup', g => g.map(x => x.label))).includes('From other printers'), 'other printers\u2019 templates are listed');
  await p.select('#dzPick', 'o:PretendPrinter01/3'); await sleep(900); check(await p.$eval('#dzDel', q => q.disabled) && await p.$eval('#dzCopy', q => q.textContent) === 'Save a copy', 'one is opened: it cannot be deleted, only copied');
  await p.$eval('#dzFields input, #dzFields textarea', q => { q.value = 'One wash'; q.dispatchEvent(new Event('input', { bubbles: true })); }); await tap(p, '#print'); await sleep(2500); check((await jobs(p)).length === 2, 'and printed from here');
  await tap(p, '#dzCopy'); await sleep(900); T = await tpl(p); check(T.list.some(t => t.name === 'Coupon: Car wash') && (await p.$eval('#dzPick', q => q.value)).startsWith('t:') && await p.$eval('#dzFields input, #dzFields textarea', q => q.value) === 'One wash', 'Save a copy makes it yours, your words kept'); await p.close();
  p = await open('dz.html', '?view=online'); check(await p.$('#dzSet') === null, 'online: no such settings'); await p.close();

  // ---- No gaps, direction on the paper (0.27.0-s10) --------------------------
  p = await open('dz.html', '?view=home'); await style(p); await p.select('#dzPick', 's:coupon-movie'); await sleep(500); await tap(p, '#print'); await sleep(2500); let J = await jobs(p); check(J.length === 1 && !('trim' in J[0].q), 'without No gaps a coupon prints as before'); const r0 = +J[0].q.rows;
  await tap(p, '#dzEdit'); await sleep(600); await p.evaluate(() => document.querySelectorAll('#dzp details').forEach(x => x.open = true)); await p.$eval('#dz_d_nogap', q => q.click()); await sleep(200); await btn(p, 'Save'); await sleep(900); await tap(p, '#print'); await sleep(2500); J = await jobs(p);
  check(J.length === 2 && +J[1].q.trim >= 124 && +J[1].q.trim <= 140 && +J[1].q.rows === r0 && J[1].q.cut === '1', 'No gaps: the same print with the extra cut after ' + J[1].q.trim + ' rows');
  await p.select('#cut', '0'); await tap(p, '#print'); await sleep(2500); J = await jobs(p); check(!('trim' in J[2].q), 'Cut off: no extra cut either'); await p.select('#cut', '1');
  await p.evaluate(() => { document.getElementById('dzSet').open = true; }); await sleep(600); await p.$eval('#dzGap', q => { q.value = '14'; q.dispatchEvent(new Event('change')); }); await sleep(600); await tap(p, '#print'); await sleep(2500); J = await jobs(p); check(+J[3].q.trim >= 84 && +J[3].q.trim <= 100, 'Settings: a printer with a 14 mm gap cuts after ' + J[3].q.trim + ' rows');
  const plain0 = JSON.stringify(await p.evaluate(() => JSON.parse(window.__fakeUnit.state.tpl.list[0].data)));
  await tap(p, '#dzEdit'); await sleep(600); await p.evaluate(() => document.querySelectorAll('#dzp details').forEach(x => x.open = true)); await p.select('#dz_d_side', '1'); await sleep(300); d = await doc(p); check(d.side === 1 && d.fill === 1 && d.w === 576, 'Portrait: turned to fill the paper, the design itself unchanged');
  const T3 = await p.evaluate(() => { const r = DZ.print(DZ_EDIT.doc, null, 576); let l = 576, x1 = 0; for (let y = 0; y < r.rows; y++) for (let x = 0; x < 72; x++) if (r.data[y * 72 + x]) { l = Math.min(l, x); x1 = Math.max(x1, x); } return [r.rows, l, x1]; }); check(T3[0] > r0 * 1.9 && T3[1] === 0 && T3[2] === 71, 'it reaches both sides and is ' + Math.round(T3[0] / 8) + ' mm long');
  await p.select('#dz_d_side', '0'); await sleep(200); d = await doc(p); check(JSON.stringify(Object.assign({}, d)) === JSON.stringify(await p.evaluate(b => DZ.clean(JSON.parse(b)), plain0)), 'back to Landscape: exactly as it was');
  await p.select('#dz_d_side', '1'); await btn(p, 'Save'); await sleep(900); await tap(p, '#print'); await sleep(3500); J = await jobs(p); check(J.slice(4).length === 1 && +J[4].q.rows === T3[0] && +J[4].q.trim > 80, 'turned and No gaps: still one print');
  check(await p.evaluate(() => { const r = { width: 576, rows: 60, data: new Uint8Array(72 * 60) }; return DZ.trimRow(r, 152) === 0; }), 'a print shorter than the gap is left alone'); await p.close();
  p = await open('dz.html', '?view=home&pro=1'); await style(p); await p.select('#dzPick', 's:coupon-movie'); await sleep(500); await tap(p, '#dzEdit'); await sleep(600); await p.evaluate(() => document.querySelectorAll('#dzp details').forEach(x => x.open = true)); await p.$eval('#dz_d_nogap', q => q.click()); await btn(p, 'Save'); await sleep(900);
  check(await p.evaluate(async () => { const f = window.fetch; let u = ''; window.fetch = (a, b) => { if (/print\/raster/.test(a)) u = String(a); return f(a, b); }; document.getElementById('print').click(); await new Promise(r => setTimeout(r, 2000)); window.fetch = f; return /&trim=1[23]\d/.test(u); }), 'Pro: sent with the extra cut'); await p.close();

  // Two fingers on the phone zoom; the element under them does not move.
  p = await open('dz.html', '?view=home', { width: 390, height: 844, isMobile: true, hasTouch: true, deviceScaleFactor: 2 }); await style(p); await p.select('#dzPick', 's:coupon-pizza'); await sleep(500); await p.$eval('#dzEdit', q => q.click()); await sleep(600);
  { const cdp = await p.createCDPSession(), z0 = await p.$eval('#dzw', q => q.clientWidth), b0 = JSON.stringify((await doc(p)).els), q = mid((await doc(p)).els.find(x => x.t === 'sym')), [tx, ty] = await scr(p, ...q), T2 = d => [{ x: tx, y: ty, id: 1 }, { x: tx + 60 + d, y: ty + 30, id: 2 }];
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [T2(0)[0]] }); await cdp.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x: tx + 9, y: ty + 9, id: 1 }] }); await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: T2(0) }); for (let i = 1; i <= 8; i++) await cdp.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: T2(i * 12) }); await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] }); await sleep(300);
    const z1 = await p.$eval('#dzw', q => q.clientWidth); check(z1 > z0 * 1.8 && JSON.stringify((await doc(p)).els) === b0, 'phone: two fingers zoom (' + z0 + ' to ' + z1 + ') and nothing is moved by it'); } await p.close();

  // ---- A phone, a finger, through the website ------------------------------
  p = await open('dz.html', '?view=online', { width: 390, height: 844, isMobile: true, hasTouch: true, deviceScaleFactor: 2 });
  await style(p); await p.select('#dzPick', 's:coupon-pizza'); await sleep(500); await p.$eval('#dzEdit', e => e.click()); await sleep(600);
  e = (await doc(p)).els.find(x => x.t === 'sym'); let [x0, y0] = await scr(p, ...mid(e)); await p.touchscreen.touchStart(x0, y0); for (let i = 1; i <= 6; i++) await p.touchscreen.touchMove(x0 + 8 * i, y0 + 4 * i); await p.touchscreen.touchEnd(); await sleep(300);
  f = (await doc(p)).els.find(x => x.i === e.i); check(f.x > e.x + 30, 'phone: a finger drags an element (' + e.x + ' to ' + f.x + ')');
  check(await p.evaluate(() => document.querySelector('#dz').scrollWidth <= innerWidth && document.querySelector('#dzp').scrollWidth <= document.querySelector('#dzp').clientWidth + 1), 'phone: nothing runs off the side');
  await btn(p, 'Save'); await sleep(900); check((await tpl(p)).list.length === 1, 'online visitors can save a template'); await tap(p, '#print'); await sleep(3000); check((await jobs(p)).length === 1, 'online: prints as one job'); await p.close();

  p = await open('dz.html', '?view=home&pro=1'); await style(p); await tap(p, '#print'); await sleep(1500); check(await p.evaluate(() => window.__fakeUnit.pro.cur || window.__fakeUnit.pro.wait.length || window.__fakeUnit.state.jobs.length) , 'Pro: goes to the Waiting list'); await p.close();
  p = await open('dz_demo.html', ''); await p.evaluate(() => { localStorage.level = '4'; }); await p.reload(); await sleep(800); await style(p); const dn = await p.$$eval('#dzPick option', o => o.map(x => x.textContent)); check(dn.includes('Coupon: Pizza') && !dn.includes('Coupon: Kinky'), 'public demo: templates work, Kinky left out'); await p.close();
  check(!errs.length, 'no page errors ' + errs.slice(0, 3).join(' | '));
  await b.close(); console.log(fails ? fails + ' failed' : 'all passed'); process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
