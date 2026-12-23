// DesignerPage.h - "Template" in the Text card's Style menu: pick a template,
// fill in what it asks for, print. The drawing engine and the designer are
// fetched (from the printer, once per version) when a template is first used,
// so the main page stays small. Hooks into the Style menu through
// window.STYLE_EXT (WebUITemplate.h).

#pragma once
#include <Arduino.h>

static const char DESIGNER_PAGE[] PROGMEM = R"HTML(
<script>
(() => {
  // Offered in the Style menu (before Preferences copies the menu).
  const menu = document.getElementById('tstyle');
  if (!menu || !window.STYLE_EXT) return;
  menu.add(new Option('Template', 'design'));
  const el = id => document.getElementById(id), toast = (m, b) => window.toast(m, b);
  const post = (p, o) => window.api(p, Object.assign({ method: 'POST' }, o));
  let info = { list: [], hidden: [] }, loading = null, box = null, cur = '', doc = null, shown = false, turn = 0;
  const vals = {};                                 // what was filled in, per template
  const isPic = v => /^data:image\//.test(v || '');
  const nums = () => { try { return JSON.parse(localStorage.getItem('dzNum') || '{}'); } catch (e) { return {}; } };

  window.addEventListener('dzgap', () => refresh().catch(() => {}));
  async function refresh(){ info = await window.api('/api/templates', { cache: 'no-store' }); }
  function load(){
    return loading || (loading = (async () => {
      await refresh(); window.DZ_VER = info.ver;
      if (!window.DecompressionStream) throw new Error('templates need a newer browser (iPhone: iOS 16.4 or later)');
      const r = await fetch('/api/templates/file?n=designer.js.gz&v=' + info.ver);
      if (!r.ok) throw new Error('could not load the templates');
      const t = await new Response(r.body.pipeThrough(new DecompressionStream('gzip'))).text();
      const s = document.createElement('script'); s.textContent = t; document.head.appendChild(s);
      if (!window.DZ) throw new Error('could not start the templates');
    })().catch(e => { loading = null; throw e; }));
  }
  // Keys: "s:coupon-movie" for a starter, "t:12" for one kept on the printer,
  // "o:<printer>/<id>" for one another printer has made Public.
  let others = [];
  // The website answers this for any approved printer (relay 0.28); at home the
  // page asks it through the printer's own link.
  async function gallery(p){
    const base = window.REMOTE ? '' : (window.ONLINE_URL || '').replace(/\/$/, '');
    if (!window.REMOTE && !base) throw new Error('turn on online printing in Settings to see other printers\u2019 templates');
    let r; try { r = await fetch(base + '/_r/templates' + (p ? '/' + p : ''), { cache: 'no-store' }); } catch (e) { throw new Error('could not reach the website - try again'); }
    if (r.status === 404 && p) throw new Error('that template is not shared any more');
    if (r.status === 404) throw new Error('the website can\u2019t share templates yet (it needs relay 0.28)');
    if (!r.ok) throw new Error(r.status === 503 ? 'that printer is offline right now' : 'the website is busy - try again');
    return r.json();
  }
  const starters = () => Object.keys(window.DZ_STARTERS).filter(k => !info.hidden.includes(k));
  const known = k => k[0] === 'o' ? /^o:[\w-]+\/\d+$/.test(k) : k[0] === 't' ? info.list.some(t => 't:' + t.id === k) : starters().includes(k.slice(2));
  const nameOf = k => k[0] === 'o' ? (others.find(t => 'o:' + t.ref === k) || {}).name || 'Shared template' : k[0] === 't' ? (info.list.find(t => 't:' + t.id === k) || {}).name || 'Template' : (window.DZ_STARTERS[k.slice(2)] || {}).name || 'Template';
  function options(){
    const s = el('dzPick'); s.textContent = '';
    const grp = (n, a) => { if (!a.length) return; const g = document.createElement('optgroup'); g.label = n; a.forEach(k => g.appendChild(new Option(nameOf(k), k))); s.appendChild(g); };
    grp('Yours', info.list.slice().sort((a, b) => String(a.name).localeCompare(b.name)).map(t => 't:' + t.id));
    grp('Starters', starters().map(k => 's:' + k));
    if (others.length) { const g = document.createElement('optgroup'); g.label = 'From other printers'; others.forEach(t => g.appendChild(new Option(t.name + (t.by ? ' (' + t.by + ')' : ''), 'o:' + t.ref))); s.appendChild(g); }
    el('dzCopy').textContent = cur[0] === 'o' ? 'Save a copy' : 'Copy';
    s.value = cur; el('dzBack').style.display = info.hidden.length ? '' : 'none';
    ['dzEdit', 'dzCopy', 'dzDel'].forEach(id => { el(id).disabled = !cur || (id === 'dzDel' && cur[0] === 'o'); });
  }
  async function choose(k){
    if (!k || !known(k)) k = info.list.length ? 't:' + info.list[0].id : starters().length ? 's:' + starters()[0] : '';
    const mine = ++turn, d = !k ? null : window.DZ.clean(k[0] === 'o' ? await gallery(k.slice(2)) : k[0] === 's' ? window.DZ_STARTERS[k.slice(2)] : await window.api('/api/templates/one?id=' + k.slice(2), { cache: 'no-store' }));
    if (mine !== turn) return;
    cur = k; doc = d; if (d) d.name = nameOf(k);
    if (k) { vals[k] = vals[k] || Object.assign({}, nums()[k]); try { if (k[0] !== 'o') localStorage.setItem('dzLast', k); } catch (e) {} }
    options(); fields(); await draw();
  }
  async function draw(){ if (!doc) { window.tplPreview(); return; } const d = doc; try { await window.DZ.prepare(d, vals[cur]); } catch (e) {} if (d === doc) window.tplPreview(); }
  let t = null; const soon = () => { clearTimeout(t); t = setTimeout(draw, 150); };

  // ---- What the template asks for --------------------------------------
  function fields(){
    const f = el('dzFields'); f.textContent = ''; if (!doc) return;
    const v = vals[cur], ask = doc.els.filter(e => e.k).sort((a, b) => a.y - b.y || a.x - b.x);
    for (const e of ask) {
      const w = document.createElement('div'), l = document.createElement('label'); l.textContent = e.k; l.htmlFor = 'dzf' + e.i; w.appendChild(l);
      w.style.cssText = 'flex:1 1 ' + (e.ft === 'long' ? '100%' : '180px');
      let i;
      if (e.t === 'pic') {
        i = document.createElement('button'); i.className = 'ghost'; i.style.width = '100%'; i.textContent = v[e.i] || e.d ? 'Change picture' : 'Choose picture';
        i.onclick = async () => { try { const p = await window.DZ_STYLE.open({ theme: doc.th }); if (!p) return; v[e.i] = window.DZ.packPic(p); i.textContent = 'Change picture'; draw(); } catch (x) { toast(x.message, true); } };
      } else {
        i = document.createElement(e.ft === 'long' ? 'textarea' : 'input'); const start = e.i in v ? v[e.i] : e.s || '';
        if (e.ft === 'long') { i.rows = Math.min(8, start.split('\n').length + 1); i.style.minHeight = '0'; }
        if (e.ft === 'date') { i.type = 'date'; i.value = window.DZ.dateIso(start); } else i.value = start;
        i.addEventListener('input', () => { v[e.i] = i.value; soon(); });
      }
      i.id = 'dzf' + e.i; w.appendChild(i); f.appendChild(w);
    }
  }
  // ---- Keeping templates on the printer -----------------------------------
  async function store(d, id, rev){
    const b = new Blob([JSON.stringify(d)], { type: 'application/json' }); if (b.size > info.maxBytes) throw new Error('this template is too big to store (' + Math.ceil(b.size / 1024) + ' of ' + info.maxBytes / 1024 + ' KB) - use fewer or smaller pictures');
    const f = new FormData(); f.append('data', b, 'template.json');
    return post('/api/templates?name=' + encodeURIComponent(d.name) + '&bytes=' + b.size + (id ? '&id=' + id + '&rev=' + rev : ''), { body: f });
  }
  // Opens the designer on a design. from: the key it came from, or '' for new.
  // src: what it is a copy of. Whatever is made from a Private one is Private too.
  function edit(d, from, src){
    src = src || from; const hush = src[0] === 't' ? (info.list.find(x => 't:' + x.id === src) || {}).s === 0 : !!info.starters && info.starters[src.slice(2)] === 0;
    const t = from[0] === 't' ? info.list.find(x => 't:' + x.id === from) : null;
    window.DZ_EDIT.open(d, async n => {
      let r; try { r = await store(n, t && t.id, t && t.rev); }
      catch (e) { if (!t || !/another device|was deleted/.test(e.message)) throw e;
        if (!confirm('This template was changed or deleted on another device since you opened it. Save yours as a new template?')) return false; r = await store(n); }
      if (hush && !(t && t.id === r.id)) await post('/api/templates/share?id=' + r.id + '&s=0');
      if (from[0] === 's') await post('/api/templates/starter?key=' + from.slice(2) + '&show=0').catch(() => {});   // your version takes its place
      await refresh(); if (from && from[0] !== 'o' && vals[from]) vals['t:' + r.id] = vals[from]; toast('Template saved \u2713'); await choose('t:' + r.id); return true;
    }, () => window.tplPreview());
  }
  const blank = () => ({ v: 1, name: '', w: window.PRINTER.printableDots, h: 320, border: { s: 'solid', t: 4, z: 24, g: 10, i: 8, sym: 'star' }, bg: {}, els: [] });
  async function remove(){
    if (!cur || !confirm('Delete the template \u201c' + nameOf(cur) + '\u201d?')) return;
    await post(cur[0] === 't' ? '/api/templates/delete?id=' + cur.slice(2) : '/api/templates/starter?key=' + cur.slice(2) + '&show=0'); toast('deleted'); await refresh(); await choose('');
  }
  function build(){
    box = document.createElement('div'); box.id = 'dzForm'; box.style.cssText = 'display:none;margin-top:4px';
    box.innerHTML = '<label for="dzPick">Template</label><select id="dzPick"></select><div class="row" style="margin-top:8px"><button type="button" class="ghost small" id="dzEdit">Edit design</button>'
      + '<button type="button" class="ghost small" id="dzNew">New</button><button type="button" class="ghost small" id="dzCopy">Copy</button><button type="button" class="ghost small" id="dzDel">Delete</button></div>'
      + '<div class="row" id="dzFields" style="align-items:flex-start;margin-top:4px"></div><button type="button" class="ghost small" id="dzMore" style="margin-top:10px">From other printers</button> <button type="button" class="ghost small" id="dzBack" style="display:none;margin-top:10px">Bring back the starters</button>';
    const hint = el('thint').parentElement; hint.parentElement.insertBefore(box, hint.nextSibling);
    const on = (id, f) => { el(id).onclick = () => Promise.resolve().then(f).catch(e => toast(e.message, true)); };
    el('dzPick').onchange = () => choose(el('dzPick').value).catch(e => toast(e.message, true));
    on('dzEdit', () => edit(doc, cur)); on('dzNew', () => edit(blank(), '')); on('dzDel', remove);
    // Another printer's template: yours to keep from here on.
    on('dzMore', async () => { others = ((await gallery('')) || []).filter(t => t && /^[\w-]+\/\d+$/.test(t.ref)).map(t => ({ ref: t.ref, name: String(t.name).slice(0, 40), by: String(t.by || '').slice(0, 40) })); options(); toast(others.length ? others.length + ' shared template' + (others.length > 1 ? 's' : '') + ' added to the list' : 'no other printer is sharing templates right now'); });
    on('dzCopy', async () => { if (cur[0] === 'o') { const r = await store(doc), v = vals[cur]; await refresh(); vals['t:' + r.id] = v; toast('Saved to this printer \u2713'); return choose('t:' + r.id); } edit(Object.assign({}, doc, { name: (doc.name + ' copy').slice(0, 40) }), '', cur); });
    on('dzBack', async () => { await post('/api/templates/starter?key=*&show=1'); await refresh(); await choose(cur); });
  }
  async function start(){ if (doc) return; await load(); let k = ''; try { k = localStorage.getItem('dzLast') || ''; } catch (e) {} if (!doc) await choose(k); }

  window.DZ_NAMES = [['coupon-movie', 'Coupon: Movie'], ['coupon-circus', 'Coupon: Circus'], ['coupon-kinky', 'Coupon: Kinky'], ['coupon-pizza', 'Coupon: Pizza'], ['coupon-2for1', 'Coupon: 2 for 1'], ['coupon-date', 'Coupon: Date night'], ['coupon-iou', 'Coupon: I O U'], ['reminder', 'Reminder'], ['recipe', 'Recipe'], ['photostrip', 'Photo strip']];
  window.STYLE_EXT.design = {
    hint: () => doc ? 'Fill in what you like below, then print. Edit design opens the designer.' : loading ? 'Loading the templates\u2026' : 'No templates left. Tap New, or bring back the starters.',
    show(on){ if (!box) build(); box.style.display = on ? '' : 'none'; if (on && !shown) { shown = true; start().catch(e => { shown = false; toast(e.message, true); }); } if (!on) shown = false; },
    render: () => { const r = doc && window.DZ ? window.DZ.print(doc, vals[cur], window.PRINTER.printableDots) : null; if (r && doc.nogap) r.trim = window.DZ.trimRow(r, info.gap || 152); return r; },
    ready: async () => { await start(); await draw(); },
    // Kept with a saved, drafted or scheduled print: which template, and the
    // words filled in. Filled-in pictures are too big to keep that way.
    capture(){ if (!doc) return null; const v = {}; let pics = 0; for (const k in vals[cur]) isPic(vals[cur][k]) ? pics++ : v[k] = vals[cur][k]; return { key: cur, name: nameOf(cur), vals: v, pics }; },
    title: s => { const v = Object.values((s && s.vals) || {}).filter(x => x && !/^\d{4}-|^\d+$/.test(x)); return [(s && s.name) || 'Template'].concat(v.slice(0, 1)).join(' \u00b7 ').replace(/\n/g, ' ').slice(0, 60); },
    lines: s => Object.values((s && s.vals) || {}).filter(Boolean).map(x => [String(x), '']),
    async restore(s){ await load(); await refresh(); if (!s || !known(s.key)) throw new Error('the template \u201c' + ((s && s.name) || '') + '\u201d was deleted or is private'); vals[s.key] = Object.assign({}, s.vals); await choose(s.key); },
    snap: () => ({ cur, doc, v: Object.assign({}, vals[cur]) }),
    unsnap(x){ turn++; cur = x.cur; doc = x.doc; if (cur) vals[cur] = x.v; if (box && window.DZ) { options(); fields(); draw(); } },
    // A coupon number goes up by one after each print, on this device.
    printed(){ if (!doc) return; const all = nums(); let hit = false; for (const e of doc.els) if (e.k && e.ft === 'num') { const v = String(e.i in vals[cur] ? vals[cur][e.i] : e.s), m = /^(.*?)(\d+)(\D*)$/.exec(v); if (!m) continue; vals[cur][e.i] = m[1] + String(+m[2] + 1).padStart(m[2].length, '0') + m[3]; (all[cur] = all[cur] || {})[e.i] = vals[cur][e.i]; hit = true; }
      if (hit) { try { localStorage.setItem('dzNum', JSON.stringify(all)); } catch (e) {} fields(); draw(); } }
  };
})();
</script>
<!--home-only-->
<script>
// Settings > Templates: who may see each one. The unit enforces it.
document.addEventListener('DOMContentLoaded', () => {
  const at = document.getElementById('featureSettings'); if (!at || window.REMOTE) return;
  const d = document.createElement('details'); d.id = 'dzSet'; d.style.marginTop = '16px';
  d.innerHTML = '<summary>Templates</summary><div class="meta"><b>Private:</b> only on your home network. <b>Visible:</b> everyone who opens this printer. '
    + '<b>Public:</b> also other printers, to view, print and copy, photos included, while this printer is online. Their changes never touch yours.</div><div id="dzSetList"></div><div class="row" style="margin-top:10px"><div><label for="dzGap">Blank paper above a print (mm)</label><input type="number" id="dzGap" min="8" max="40" step="0.5" inputmode="decimal"></div></div>'
    + '<div class="meta">For "No gaps" in the designer. Print anything, measure from the top edge of the paper to the first ink, and enter it here.</div>';
  at.appendChild(d); const L = d.querySelector('#dzSetList');
  async function fill(){
    const i = await window.api('/api/templates', { cache: 'no-store' }), gp = d.querySelector('#dzGap'); L.textContent = ''; gp.value = i.gap / 8;
    gp.onchange = async () => { try { await window.api('/api/templates/share?gap=' + Math.round(gp.value * 8), { method: 'POST' }); window.dispatchEvent(new Event('dzgap')); window.toast('saved \u2713'); } catch (e) { window.toast(e.message, true); } };
    const row = (name, q, v, own) => { const r = document.createElement('div'), n = document.createElement('span'), s = document.createElement('select'); r.style.cssText = 'display:flex;gap:10px;align-items:center;padding:6px 0;border-bottom:1px solid var(--line)';
      n.style.cssText = 'flex:1 1 auto;min-width:0;overflow:hidden;text-overflow:ellipsis'; n.textContent = name; s.style.cssText = 'flex:0 0 auto;width:auto'; s.setAttribute('aria-label', 'Who sees ' + name);
      [['0', 'Private'], ['1', 'Visible'], ['2', 'Public']].forEach(o => { if (own || o[0] !== '2') s.add(new Option(o[1], o[0])); }); s.value = String(v);
      s.onchange = async () => { const was = v; try { await window.api('/api/templates/share?' + q + '&s=' + s.value, { method: 'POST' }); v = s.value; window.toast('saved \u2713'); } catch (e) { s.value = String(was); window.toast(e.message, true); } };
      r.append(n, s); L.appendChild(r); };
    const head = t => { const h = document.createElement('label'); h.textContent = t; L.appendChild(h); };
    if (i.list.length) head('Yours'); i.list.sort((a, b) => String(a.name).localeCompare(b.name)).forEach(t => row(t.name, 'id=' + t.id, t.s, true));
    head('Starters (every printer already has these)'); window.DZ_NAMES.forEach(([k, n]) => { if (!i.hidden.includes(k)) row(n, 'key=' + k, k in i.starters ? i.starters[k] : 1, false); });
  }
  d.addEventListener('toggle', () => { if (d.open) fill().catch(e => window.toast(e.message, true)); });
});
</script>
<!--/home-only-->
)HTML";
