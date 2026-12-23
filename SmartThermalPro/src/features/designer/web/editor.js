// editor.js - the designer: a full-screen page over the main one. What you
// see is engine.js's own drawing in the printer's black and white; the
// handles and guides are a second canvas on top.
window.DZ_EDIT = (() => {
  'use strict';
  const Z = window.DZ, TH = window.DZ_THEMES, MM = 8;
  let root, doc, sel = 0, undo = [], redo = [], saved = '', stage, cv, ov, panel, bar, mode = '', zoom = 1, pinch = null, guides = [], out = null, done = null, lay = null, busy = false, coalesce = '', raf = 0;
  const G = { snap: 8, guide: 1 };
  try { Object.assign(G, JSON.parse(localStorage.getItem('dzGrid') || '{}')); } catch (e) {}
  const CSS = `
  body.dzon{overflow:hidden}body.dzon #pvTray{display:none}body.dzon .toast{z-index:80}
  #dz{position:fixed;left:0;right:0;top:0;bottom:0;z-index:60;background:var(--bg);color:var(--ink);display:flex;flex-direction:column}
  #dz .dzb{display:flex;gap:6px;align-items:center;padding:8px;background:var(--card);border-bottom:1px solid var(--line)}
  #dz .dzb input{flex:1 1 60px;min-width:0;padding:8px}#dz .dzb button{flex:0 0 auto;padding:8px 12px;min-height:40px}
  #dzm{flex:1 1 auto;display:flex;flex-direction:column;min-height:0}
  #dzv{flex:1 1 50%;min-height:0;position:relative;display:flex}#dzs{flex:1 1 auto;min-width:0;overflow:auto;padding:14px;background:var(--line);touch-action:pan-x pan-y}
  #dzz{position:absolute;right:10px;bottom:10px;display:flex;gap:4px;opacity:.94}#dzz button{padding:0 12px;min-height:40px;min-width:42px;background:var(--card);font-size:14px}
  #dzw{position:relative;margin:0 auto;box-shadow:0 1px 6px rgba(0,0,0,.25);background:#fff}
  #dzw.big canvas:first-child{image-rendering:pixelated}#dzw canvas{display:block;width:100%;height:100%}#dzw canvas+canvas{position:absolute;left:0;top:0;cursor:default}
  #dzp{flex:1 1 50%;overflow-y:auto;padding:10px 12px 28px;background:var(--card);border-top:1px solid var(--line);min-height:0}
  #dzp .g{display:grid;grid-template-columns:repeat(auto-fill,minmax(92px,1fr));gap:4px 8px}
  #dzp .g>.wide{grid-column:1/-1}#dzp label{margin:6px 0 3px}#dzp .chk{margin:6px 0;min-height:32px}
  #dzp textarea{min-height:64px}#dzp input,#dzp select{min-height:40px}#dzp input[type=range]{min-height:32px;accent-color:var(--accent)}
  #dzp .bs{display:flex;flex-wrap:wrap;gap:6px;margin:4px 0 8px}#dzp .bs button,#dzp .bs select{flex:1 1 auto;width:auto;padding:8px 10px;font-size:13px;min-height:40px}
  #dzp details{border-top:1px solid var(--line);padding:4px 0}#dzp summary{padding:9px 0}
  #dzp h3{font-size:14px;margin:2px 0 8px;display:flex;justify-content:space-between;align-items:center;gap:8px}
  #dzp .sy{display:grid;grid-template-columns:repeat(auto-fill,minmax(46px,1fr));gap:4px;max-height:190px;overflow-y:auto}
  #dzp .sy button{background:#fff;border:1px solid var(--line);padding:5px;height:46px}#dzp .sy button.on{outline:3px solid var(--accent);outline-offset:-3px}#dzp .sy canvas{width:100%;height:100%;object-fit:contain;display:block}
  #dzp .ly{display:flex;gap:6px;align-items:center;border-top:1px solid var(--line);padding:4px 0}#dzp .ly span{flex:1 1 auto;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;padding:8px 2px;cursor:pointer}
  #dzp .ly.on span{font-weight:700;box-shadow:inset 3px 0 0 var(--accent);padding-left:8px}#dzp .ly button{padding:6px 10px;min-height:36px;font-size:12px}
  @media(min-width:900px){#dzm{flex-direction:row}#dzp{flex:0 0 380px;border-top:0;border-left:1px solid var(--line)}#dzs{padding:28px}}`;
  const h = (tag, a, ...kids) => { const e = document.createElement(tag); for (const k in a || {}) { if (k === 'on') for (const n in a.on) e.addEventListener(n, a.on[n]); else if (k in e && k !== 'list') e[k] = a[k]; else e.setAttribute(k, a[k]); } e.append(...kids.filter(k => k != null)); return e; };
  const toast = (m, b) => window.toast && window.toast(m, b);
  const el = () => doc.els.find(e => e.i === sel);
  // Undo keeps copies of the design; pictures are shared, not copied.
  const snap = d => Object.assign({}, d, { border: Object.assign({}, d.border), bg: Object.assign({}, d.bg), imgs: d.imgs.slice(), els: d.els.map(e => Object.assign({}, e)) });
  function keep(what){ if (what && what === coalesce) return; coalesce = what || ''; undo.push(snap(doc)); if (undo.length > 80) undo.shift(); redo = []; paintBar(); }
  function step(from, to){ if (!from.length) return; to.push(snap(doc)); doc = from.pop(); coalesce = ''; if (!el()) sel = 0; refresh(true); }
  // Heights the drawing works out by itself are not a change.
  const sig = () => JSON.stringify(Object.assign({}, doc, { h: doc.auto ? 0 : doc.h, els: doc.els.map(e => e.t === 'text' ? Object.assign({}, e, { h: 0 }) : e) }));
  const dirty = () => sig() !== saved;

  // ---- Drawing --------------------------------------------------------------
  async function refresh(full){ if (full) paint(); paintBar(); draw(); try { await Z.prepare(doc, null); } catch (e) {} if (root) draw(); }
  function draw(){ cancelAnimationFrame(raf); raf = requestAnimationFrame(() => { if (!root) return;
    lay = Z.render(doc, null); for (const e of doc.els) { const q = lay.els.find(x => x.i === e.i); if (e.t === 'text') e.h = q.h; } if (doc.auto) doc.h = lay.h;
    const c = lay.canvas, x = c.getContext('2d'), im = x.getImageData(0, 0, c.width, c.height), p = im.data; for (let i = 0; i < p.length; i += 4) p[i] = p[i + 1] = p[i + 2] = p[i] < 150 ? 0 : 255;
    cv.width = c.width; cv.height = c.height; cv.getContext('2d').putImageData(im, 0, 0); size(); over(); }); }
  function size(){ const room = stage.clientWidth - (innerWidth >= 900 ? 56 : 28), w = Math.min(room, innerWidth >= 900 ? doc.w * 1.35 : room, 1000), wide = doc.w > 700 && innerWidth < 900 ? Math.max(room, doc.w * 0.6) : w;
    const W = wide * zoom, box = cv.parentNode; box.style.width = W + 'px'; box.style.height = W * lay.h / doc.w + 'px'; box.classList.toggle('big', W > doc.w * 1.6); zl.textContent = Math.round(zoom * 100) + '%';
    ov.width = Math.round(Math.min(W * (devicePixelRatio || 1), 2600)); ov.height = Math.round(ov.width * lay.h / doc.w); }
  // Zoom, keeping the point under the fingers (or the middle) where it is.
  let zl; function setZoom(z, cx, cy){ if (!lay) return; const r = stage.getBoundingClientRect(), b = cv.parentNode; if (cx == null) { cx = r.left + r.width / 2; cy = r.top + r.height / 2; } const q = b.getBoundingClientRect(), fx = (cx - q.left) / q.width, fy = (cy - q.top) / q.height;
    zoom = Math.max(0.5, Math.min(8, z)); if (Math.abs(zoom - 1) < 0.04) zoom = 1; size(); over(); const n = b.getBoundingClientRect(); stage.scrollLeft += n.left + fx * n.width - cx; stage.scrollTop += n.top + fy * n.height - cy; }
  const px = () => cv.clientWidth / doc.w || 1;                       // screen pixels per dot
  const rot = (x, y, a) => { a *= Math.PI / 180; return [x * Math.cos(a) - y * Math.sin(a), x * Math.sin(a) + y * Math.cos(a)]; };
  const at = (e, fx, fy, ox, oy) => { const q = rot((fx - 0.5) * e.w + (ox || 0), (fy - 0.5) * e.h + (oy || 0), e.r); return [e.x + e.w / 2 + q[0], e.y + e.h / 2 + q[1]]; };
  function handles(e){ if (e.lock) return {}; const o = 26 / px(), H = { se: at(e, 1, 1) }; if (e.t !== 'line' && e.t !== 'qr' && e.t !== 'sym') H.e = at(e, 1, 0.5); if (['box', 'tear', 'write', 'pic', 'sym'].includes(e.t)) H.s = at(e, 0.5, 1); if (e.t === 'sym') H.e = at(e, 1, 0.5);
    if (e.t !== 'tear') { let q = at(e, 0.5, 0, 0, -o); if (q[1] < 8 / px()) q = at(e, 0.5, 1, 0, o); H.rot = q; } return H; }
  function over(){ const c = ov.getContext('2d'), k = ov.width / doc.w, s = ov.width / (cv.clientWidth || ov.width); c.setTransform(1, 0, 0, 1, 0, 0); c.clearRect(0, 0, ov.width, ov.height);
    const A = '#1a73e8';
    if (G.snap > 0 && G.show) { c.fillStyle = 'rgba(26,115,232,.28)'; const g = Math.max(G.snap, 16); for (let x = g; x < doc.w; x += g) for (let y = g; y < lay.h; y += g) c.fillRect(x * k - s / 2, y * k - s / 2, s, s); }
    c.strokeStyle = '#d81b60'; c.lineWidth = s; for (const g of guides) { c.beginPath(); if (g[0] === 'x') { c.moveTo(g[1] * k, 0); c.lineTo(g[1] * k, ov.height); } else { c.moveTo(0, g[1] * k); c.lineTo(ov.width, g[1] * k); } c.stroke(); }
    if (mode && mode.x1 != null) { c.strokeStyle = A; c.setLineDash([6 * s, 4 * s]); c.lineWidth = 2 * s; c.strokeRect(Math.min(mode.x0, mode.x1) * k, Math.min(mode.y0, mode.y1) * k, Math.abs(mode.x1 - mode.x0) * k, Math.abs(mode.y1 - mode.y0) * k); c.setLineDash([]); }
    const e = el(); if (!e) return; const P = [[0, 0], [1, 0], [1, 1], [0, 1]].map(q => at(e, q[0], q[1]));
    c.strokeStyle = A; c.lineWidth = 1.5 * s; if (e.lock) c.setLineDash([4 * s, 4 * s]); c.beginPath(); P.forEach((q, i) => i ? c.lineTo(q[0] * k, q[1] * k) : c.moveTo(q[0] * k, q[1] * k)); c.closePath(); c.stroke(); c.setLineDash([]);
    const H = handles(e); for (const n in H) { const q = H[n]; c.beginPath(); if (n === 'rot') c.arc(q[0] * k, q[1] * k, 7 * s, 0, 7); else c.rect(q[0] * k - 6 * s, q[1] * k - 6 * s, 12 * s, 12 * s); c.fillStyle = '#fff'; c.fill(); c.lineWidth = 2 * s; c.stroke(); } }

  // ---- Touch and mouse --------------------------------------------------------
  const point = e => { const r = ov.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * doc.w, (e.clientY - r.top) / r.height * lay.h]; };
  function hit(p){ const m = 6 / px(); const inside = e => { const q = rot(p[0] - e.x - e.w / 2, p[1] - e.y - e.h / 2, -e.r); return Math.abs(q[0]) <= e.w / 2 + m && Math.abs(q[1]) <= Math.max(e.h / 2 + m, 10 / px()); };
    const s = el(); const all = doc.els.filter(inside).reverse(); if (s && all.includes(s) && s.t !== 'tear' && s.t !== 'box') return s;
    return all.find(e => e.t !== 'tear' && !(e.t === 'box' && e.w * e.h > doc.w * lay.h * 0.4) && !e.lock) || all.find(e => !e.lock) || all[0] || null; }
  function grab(p){ const e = el(); if (!e) return ''; const H = handles(e), R = 18 / px(); let best = '', bd = R; for (const n in H) { const d = Math.hypot(H[n][0] - p[0], H[n][1] - p[1]); if (d < bd) { bd = d; best = n; } } return best; }
  let drag = null;
  function down(ev){ if (ev.button || pinch || !ev.isPrimary) return; const p = point(ev);
    if (document.activeElement && document.activeElement !== document.body && panel.contains(document.activeElement)) document.activeElement.blur();
    if (mode) { mode = { t: 'tear', x0: p[0], y0: p[1], x1: p[0], y1: p[1] }; drag = { k: 'draw' }; ov.setPointerCapture(ev.pointerId); ev.preventDefault(); return; }
    const n = grab(p), e = n ? el() : hit(p), was = sel; if (!e) { if (sel) { sel = 0; paint(); over(); } return; }
    sel = e.i; if (was !== sel) paint(); over(); if (e.lock) return;
    drag = { k: n || 'move', p, e0: Object.assign({}, e), moved: false }; ov.setPointerCapture(ev.pointerId); ev.preventDefault(); }
  function lines(e){ const X = [0, doc.w / 2, doc.w], Y = [0, lay.h / 2, lay.h], i = Z.inner(doc); if (i) { X.push(i + 16, doc.w - i - 16); Y.push(i + 16, lay.h - i - 16); }
    for (const o of doc.els) { if (o.i === e.i) continue; const b = Z.bounds(o); X.push(b.x0, (b.x0 + b.x1) / 2, b.x1); Y.push(b.y0, (b.y0 + b.y1) / 2, b.y1); } return [X, Y]; }
  function near(vals, L){ let best = null; const tol = 5 / px(); for (const v of vals) for (const g of L) { const d = g - v; if (Math.abs(d) <= tol && (!best || Math.abs(d) < Math.abs(best[0]))) best = [d, g]; } return best; }
  const grid = v => G.snap > 0 ? Math.round(v / G.snap) * G.snap : Math.round(v);
  function move(ev){ if (!drag) { ov.style.cursor = mode ? 'crosshair' : grab(point(ev)) ? 'pointer' : hit(point(ev)) ? 'move' : 'default'; return; }
    const p = point(ev); if (drag.k === 'draw') { mode.x1 = Math.max(0, Math.min(doc.w, p[0])); mode.y1 = Math.max(0, Math.min(lay.h, p[1])); over(); return; }
    const e = el(), o = drag.e0; if (!e) return; const dx = p[0] - drag.p[0], dy = p[1] - drag.p[1];
    if (!drag.moved) { if (Math.hypot(dx, dy) * px() < 4) return; drag.moved = true; coalesce = ''; keep(); }
    guides = [];
    if (drag.k === 'move') { e.x = o.x + dx; e.y = o.y + dy; const b = Z.bounds(e), ox = b.x0 - e.x, oy = b.y0 - e.y; let sx = null, sy = null;
      if (G.guide) { const L = lines(e); sx = near([b.x0, (b.x0 + b.x1) / 2, b.x1], L[0]); sy = near([b.y0, (b.y0 + b.y1) / 2, b.y1], L[1]); }
      if (sx) { e.x += sx[0]; guides.push(['x', sx[1]]); } else e.x = grid(b.x0) - ox; if (sy) { e.y += sy[0]; guides.push(['y', sy[1]]); } else e.y = grid(b.y0) - oy;
      e.x = Math.max(-e.w / 2, Math.min(doc.w - e.w / 2, e.x)); e.y = Math.max(-e.h / 2, Math.min((doc.auto ? 4000 : lay.h) - e.h / 2, e.y)); }
    else if (drag.k === 'rot') { const a0 = Math.atan2(drag.p[1] - o.y - o.h / 2, drag.p[0] - o.x - o.w / 2), a1 = Math.atan2(p[1] - o.y - o.h / 2, p[0] - o.x - o.w / 2); let r = o.r + (a1 - a0) * 180 / Math.PI; r = ((r + 540) % 360) - 180; for (const s of [-180, -135, -90, -45, 0, 45, 90, 135, 180]) if (Math.abs(r - s) < 4) r = s; e.r = Math.round(r === 180 ? -180 : r); }
    else { const tl = at(o, 0, 0), q = rot(p[0] - tl[0], p[1] - tl[1], -o.r); let w = Math.max(16, q[0]), hh = Math.max(8, q[1]); if (!o.r) { w = Math.max(16, grid(o.x + w) - o.x); hh = Math.max(8, grid(o.y + hh) - o.y); }
      if (drag.k === 'e') e.w = w; else if (drag.k === 's') e.h = hh;
      else if (e.t === 'line') e.w = w; else if (['box', 'tear', 'write'].includes(e.t)) { e.w = w; e.h = hh; }
      else { const f = Math.max(0.1, (q[0] * o.w + q[1] * o.h) / (o.w * o.w + o.h * o.h)); e.w = Math.max(16, Math.round(o.w * f)); if (e.t === 'text') { e.z = Math.max(10, Math.min(400, Math.round(o.z * e.w / o.w))); e.h = o.h * e.w / o.w; } else e.h = Math.max(8, Math.round(o.h * e.w / o.w)); }
      const c = rot(e.w / 2, e.h / 2, e.r); e.x = tl[0] + c[0] - e.w / 2; e.y = tl[1] + c[1] - e.h / 2; }
    draw(); }
  // A second finger turns a drag into a zoom: whatever moved goes back.
  function undrag(){ if (!drag) return; const e = el(); if (drag.moved && e) { Object.assign(e, drag.e0); undo.pop(); } if (drag.k === 'draw') mode = 'tear'; drag = null; guides = []; paintBar(); draw(); }
  const two = t => ({ d: Math.hypot(t[0].clientX - t[1].clientX, t[0].clientY - t[1].clientY), x: (t[0].clientX + t[1].clientX) / 2, y: (t[0].clientY + t[1].clientY) / 2 });
  function up(){ if (!drag) return; const d = drag; drag = null; guides = [];
    if (d.k === 'draw') { const m = mode; mode = ''; let x0 = Math.min(m.x0, m.x1), x1 = Math.max(m.x0, m.x1), y0 = Math.min(m.y0, m.y1), y1 = Math.max(m.y0, m.y1); const s = 24;
      if (x1 - x0 < 30 && y1 - y0 < 30) { x0 = doc.w * 0.72; x1 = doc.w; y0 = 0; y1 = lay.h; }               // a tap: a stub on the right
      x0 = x0 < s ? 0 : grid(x0); y0 = y0 < s ? 0 : grid(y0); x1 = x1 > doc.w - s ? doc.w : grid(x1); y1 = y1 > lay.h - s ? lay.h : grid(y1); add('tear', { x: x0, y: y0, w: Math.max(30, x1 - x0), h: Math.max(30, y1 - y0) }); return; }
    if (d.moved) { const e = el(); for (const k of ['x', 'y', 'w', 'h']) e[k] = Math.round(e[k]); refresh(true); } else over(); }
  function keys(ev){ if (!root || document.getElementById('dzy')) return; const typing = /INPUT|TEXTAREA|SELECT/.test((document.activeElement || {}).tagName || ''), c = ev.ctrlKey || ev.metaKey, k = ev.key.toLowerCase();
    if (c && k === 's') { ev.preventDefault(); save(); return; } if (typing) return; const e = el();
    if (c && k === 'z') { ev.preventDefault(); ev.shiftKey ? step(redo, undo) : step(undo, redo); } else if (c && k === 'y') { ev.preventDefault(); step(redo, undo); }
    else if (e && c && k === 'd') { ev.preventDefault(); dup(); } else if (e && !e.lock && (k === 'delete' || k === 'backspace')) { ev.preventDefault(); del(); } else if (k === 'escape') { mode = ''; sel = 0; paint(); over(); }
    else if (e && !e.lock && /^arrow/.test(k)) { ev.preventDefault(); keep('nudge' + e.i); const s = ev.shiftKey ? 8 : 1; if (k === 'arrowleft') e.x -= s; if (k === 'arrowright') e.x += s; if (k === 'arrowup') e.y -= s; if (k === 'arrowdown') e.y += s; draw(); } }

  // ---- Changing things ----------------------------------------------------------
  function add(t, o){ if (doc.els.length >= 80) { toast('80 elements is the most a template can hold', true); return; } keep(); const n = Z.NEW[t], e = Object.assign({ t, i: Math.max(0, ...doc.els.map(q => q.i)) + 1, x: 0, y: 0, r: 0, lock: 0 }, n, o); const m = Z.inner(doc) + 20;
    e.w = Math.min(e.w, doc.w - 2 * m); if (!o || o.x == null) { e.x = Math.round((doc.w - e.w) / 2);                   // below everything so far, like a stack
      const low = Math.max(m - 12, ...doc.els.filter(q => q.t !== 'tear').map(q => Z.bounds(q).y1)); e.y = Math.round(low + 12); if (!doc.auto && e.y + e.h > lay.h - m) e.y = Math.max(m, Math.round((lay.h - e.h) / 2)); }
    doc = Z.clean(Object.assign({}, doc, { els: doc.els.concat([e]) })); sel = e.i; refresh(true); panel.scrollTop = 0; }
  function del(){ keep(); doc.els = doc.els.filter(e => e.i !== sel); sel = 0; refresh(true); }
  function dup(){ const e = el(); keep(); const c = Object.assign({}, e, { i: Math.max(...doc.els.map(q => q.i)) + 1, x: e.x + 16, y: e.y + 16, lock: 0 }); if (c.k) c.k = (c.k + ' 2').slice(0, 40); doc.els.push(c); sel = c.i; refresh(true); }
  function layer(e, d){ const a = doc.els, i = a.indexOf(e), j = i + d; if (j < 0 || j >= a.length) return; keep(); a.splice(i, 1); a.splice(j, 0, e); refresh(true); }
  // The styler, for a new picture or (from) one already here. small: used as a symbol.
  async function pickPic(cb, from, small){ try { const p = await window.DZ_STYLE.open(Object.assign({ from, theme: doc.th }, small ? { max: 360, bytes: 20000 } : {})); if (p && root) cb(p); } catch (e) { toast(e.message, true); } }
  const LOOK = p => ({ d: p.d, m: p.m, br: p.br, co: p.co, ed: p.ed, cut: p.cut });
  const imgOf = k => /^p:/.test(k) ? doc.imgs.find(q => 'p:' + q.i === k) : null;
  // Pictures no longer used by anything are not worth the printer's storage.
  function tidy(d){ const s = JSON.stringify([d.border.s === 'sym' && d.border.sym, d.bg.p === 'sym' && d.bg.sym, d.els.map(e => e.t === 'sym' ? e.s : e.st === 'sym' ? e.sym : '')]); d.imgs = d.imgs.filter(q => s.includes('"p:' + q.i + '"')); return d; }
  function theme(k){ const t = TH[k]; if (!t) return; keep(); doc.th = k; doc.imgs = doc.imgs.map(q => Object.assign({}, q, { m: t.pic })); doc.els.forEach(e => { if (e.t === 'pic' && e.m !== 'line') e.m = t.pic; }); if (doc.shape === 'rect') { doc.corner = t.corner; doc.cr = t.cr; } doc.border = Object.assign({}, t.border); doc.bg = Object.assign({}, t.bg); const tx = doc.els.filter(e => e.t === 'text'), big = Math.max(0, ...tx.map(e => e.z)); for (const e of tx) { if (e.z >= big * 0.7 && !e.k) { e.f = t.head; e.b = 0; } else e.f = t.body; } doc.els.filter(e => e.t === 'sym' && !/^p:/.test(e.s)).forEach((e, i) => { e.s = t.syms[i % t.syms.length]; }); refresh(true); }

  // ---- The panel ------------------------------------------------------------------
  // One control: reads and writes one value, with undo.
  function ctl(o, k, label, type, a){ a = a || {}; const id = 'dz_' + (o === doc ? 'd' : o === doc.border ? 'b' : o === doc.bg ? 'g' : 'e') + '_' + k; let i; const mm = a.mm ? MM : 1;
    const put = v => { keep(id + sel); o[k] = v; if (a.then) a.then(v); if (a.re) refresh(true); else { paintBar(); draw(); if (['s', 'f', 'k'].includes(k)) refresh(); } };
    if (type === 'check') { i = h('input', { type: 'checkbox', id, checked: !!o[k] }); i.onchange = () => put(i.checked ? 1 : 0); return h('label', { className: 'chk' + (a.wide ? ' wide' : '') }, i, ' ' + label); }
    if (type === 'select') { i = h('select', { id }); for (const v in a.o) i.add(new Option(a.o[v], v)); i.value = o[k]; i.onchange = () => put(i.value); }
    else if (type === 'area') { i = h('textarea', { id, value: o[k], rows: 2 }); i.oninput = () => put(i.value); }
    else if (type === 'range') { i = h('input', { type: 'range', id, min: a.lo, max: a.hi, step: a.st || 1, value: o[k] }); i.oninput = () => put(+i.value); }
    else if (type === 'num') { i = h('input', { type: 'number', id, inputMode: 'decimal', min: a.lo / mm, max: a.hi / mm, step: a.st || (mm > 1 ? 0.5 : 1), value: Math.round(o[k] / mm * 10) / 10 }); i.oninput = () => { const v = parseFloat(i.value); if (isFinite(v)) put(Math.min(a.hi, Math.max(a.lo, v * mm))); }; }
    else { i = h('input', { type: type || 'text', id, value: o[k] || '' }); i.maxLength = a.max || 200; i.oninput = () => put(i.value); }
    return h('div', { className: a.wide ? 'wide' : '' }, h('label', { htmlFor: id }, label), i); }
  const btn = (t, f, c) => h('button', { type: 'button', className: c == null ? 'ghost' : c, on: { click: f } }, t);
  const sec = (name, open, ...k) => { const d = h('details', { className: 'wide', open: open || opened.has(name) }, h('summary', {}, name), ...k); d.ontoggle = () => d.open ? opened.add(name) : opened.delete(name); return d; };
  const opened = new Set();
  function symPick(o, k){ const b = h('div', { className: 'sy' }); Z.use(doc);
    const fit = q => { const im = q && Z.ready(q.d); if (o.t !== 'sym' || !im) return; const cx = o.x + o.w / 2, cy = o.y + o.h / 2, r = im.height / im.width, most = Math.min(doc.w, doc.h / r) * 0.9;
      if (o.w > most) o.w = Math.round(most); o.h = Math.max(16, Math.round(o.w * r)); o.x = Math.round(Math.max(0, Math.min(doc.w - o.w, cx - o.w / 2))); o.y = Math.round(Math.max(0, Math.min(doc.h - o.h, cy - o.h / 2))); };
    const styled = async (p, i) => { keep(); let q; if (i) { q = Object.assign({}, i, LOOK(p)); doc.imgs = doc.imgs.map(z => z.i === i.i ? q : z); } else { q = Object.assign({ i: Math.max(0, ...doc.imgs.map(z => z.i)) + 1 }, LOOK(p)); doc.imgs = doc.imgs.concat([q]); if (o.t === 'sym') { const c = o.x + o.w / 2; o.w = Math.max(o.w, 130); o.x = c - o.w / 2; } }
      o[k] = 'p:' + q.i; await Z.loadImg(q.d, q.d); fit(q); refresh(true); };
    const plus = btn('+ Photo', () => { if (doc.imgs.length >= 12) { toast('12 pictures is the most a template can hold', true); return; } pickPic(p => styled(p), null, true); }); plus.style.cssText = 'grid-column:span 2;font-size:12px;color:#111'; plus.title = 'Use a photo or screenshot as a symbol'; b.append(plus);
    for (const s of doc.imgs.map(q => 'p:' + q.i).concat(Object.keys(Z.SYM))) { const c = h('canvas', { width: 64, height: 64 }), x = c.getContext('2d'); Z.symbol(x, s, 32, 32, 60, 60); const q = btn(c, () => { keep(); const was = imgOf(o[k]); o[k] = s; fit(imgOf(s)); if (was && !imgOf(s) && o.t === 'sym') o.h = o.w; if (was || imgOf(s)) { refresh(true); return; } b.querySelectorAll('.on').forEach(n => n.classList.remove('on')); q.classList.add('on'); draw(); }); q.title = imgOf(s) ? 'your photo' : s.replace(/-/g, ' '); q.setAttribute('aria-label', q.title); if (o[k] === s) q.className = 'on'; b.append(q); }
    const t = h('input', { type: 'text', placeholder: 'or type any emoji or character', value: /^x:/.test(o[k]) ? o[k].slice(2) : '' }); t.oninput = () => { const v = t.value.trim(); if (!v) return; keep('sy' + k + sel); o[k] = 'x:' + v.slice(0, 12); draw(); }; const mine = imgOf(o[k]); return h('div', { className: 'wide' }, b, mine ? h('div', { className: 'bs', style: 'margin-top:6px' }, btn('Change look or outline', () => pickPic(p => styled(p, mine), mine, true))) : null, t); }
  // The settings of a line or border, only those its style uses.
  function styleCtl(o, K, set){ const s = o[K.s], g = [ctl(o, K.s, 'Style', 'select', { o: set || Z.BORDERS, re: 1 })];
    if (['solid', 'double', 'dash', 'dot', 'wave', 'zig', 'lace'].includes(s)) g.push(ctl(o, K.t, 'Thickness', 'num', { lo: 1, hi: 24 }));
    if (['wave', 'zig', 'sym', 'film', 'bulbs', 'check', 'rope', 'lace'].includes(s)) g.push(ctl(o, K.z, s === 'sym' ? 'Symbol size' : 'Size', 'num', { lo: 6, hi: 96 })); if (s === 'dash') g.push(ctl(o, K.z, 'Dash length', 'num', { lo: 6, hi: 96 }));
    if (['dash', 'dot', 'double', 'sym'].includes(s)) g.push(ctl(o, K.g, 'Spacing', 'num', { lo: 0, hi: 96 })); if (s === 'sym') g.push(symPick(o, 'sym')); return g; }
  const FIELDS = { 'Expiry date': { pre: 'Expires', s: '+90', ft: 'date', e: 'hide', z: 22, w: 230, al: 'left' }, 'Coupon number': { pre: 'No.', s: '0001', ft: 'num', e: 'hide', z: 22, w: 140, al: 'right' }, 'To': { pre: 'To:', s: '', b: 1, z: 28, al: 'left' }, 'From': { pre: 'From:', s: '', b: 1, z: 28, al: 'left' },
    'Redeemed box': { k: '', s: 'Redeemed', tick: 1, z: 24, w: 170, al: 'left' }, 'Message': { s: 'Good for one\u2026', ft: 'long', b: 1, z: 28, w: 360 }, 'Terms': { s: 'One use only. Not redeemable for cash.', ft: 'long', z: 17, w: 400, e: 'hide' }, 'Date printed': { k: '', s: '{date}', z: 22, w: 220 }, 'Space to write': 0 };
  const NAME = { text: 'Text', sym: 'Symbol', pic: 'Picture', line: 'Line', box: 'Box', write: 'Space to write', tear: 'Tear-off section', qr: 'QR code' };
  const nameOf = e => e.t === 'text' ? '\u201c' + ((e.pre ? e.pre + ' ' : '') + (e.k && !e.s ? '(' + e.k + ')' : e.s)).replace(/\n/g, ' ').slice(0, 28) + '\u201d' : imgOf(e.s || '') ? 'Your photo' : e.t === 'sym' ? 'Symbol: ' + e.s.replace(/^x:/, '').replace(/-/g, ' ') : NAME[e.t];
  function paint(){ const y = panel.scrollTop; panel.textContent = ''; const e = el(); e ? paintEl(e) : paintDoc(); panel.scrollTop = e ? 0 : y; }
  function paintDoc(){ const ad = h('div', { className: 'bs' }), b = (t, f) => ad.append(btn(t, f));
    b('Text', () => add('text')); b('Symbol', () => add('sym')); b('Picture', () => pickPic(p => { const w = Math.min(320, p.w), k = w / p.w; add('pic', Object.assign(LOOK(p), { w, h: Math.round(p.h * k) })); }));
    b('Line', () => add('line', { w: Math.min(400, doc.w - 60) })); b('Box', () => add('box')); b('Tear-off', () => { mode = 'tear'; toast('Drag across the part that tears off, or tap for a stub'); }); b('QR code', () => add('qr'));
    const f = h('select', { 'aria-label': 'Add a field' }); f.add(new Option('Field\u2026', '')); for (const k in FIELDS) f.add(new Option(k, k)); f.onchange = () => { const k = f.value, v = FIELDS[k]; if (v) add('text', Object.assign({ k, w: 280 }, v)); else if (k) add('write'); }; ad.append(f);
    const th = h('select', { id: 'dz_theme' }); th.add(new Option('Choose a look\u2026', '')); for (const k in TH) th.add(new Option(TH[k].n, k)); th.onchange = () => theme(th.value);
    const maxA = window.PRINTER.printableDots, sh = [];
    sh.push(ctl(doc, 'shape', 'Shape', 'select', { o: Z.SHAPES, re: 1 })); if (doc.shape === 'rect') { sh.push(ctl(doc, 'corner', 'Corners', 'select', { o: Z.CORNERS, re: 1 })); if (doc.corner !== 'square') sh.push(ctl(doc, 'cr', 'Corner size', 'num', { lo: 4, hi: 160 })); }
    const W = ctl(doc, 'w', 'Width mm', 'num', { mm: 1, lo: 80, hi: doc.side ? 3200 : maxA }), H = ctl(doc, 'h', 'Height mm', 'num', { mm: 1, lo: 80, hi: doc.side && !doc.fill ? maxA : 4000 }); if (doc.auto) H.querySelector('input').disabled = true;
    const sq = btn('Make it square', () => { keep(); const s = Math.min(doc.w, maxA, Math.max(doc.h, 240)); doc.w = doc.h = s; doc.auto = 0; refresh(true); });
    panel.append(h('h3', {}, 'Add'), ad,
      sec('Size and shape', innerHeight > 700, h('div', { className: 'g' }, W, H, ...sh, ctl(doc, 'auto', 'Length grows to fit what is in it', 'check', { wide: 1, re: 1 }), h('div', { className: 'wide' }, ctl(doc, 'side', 'Direction on the paper', 'select', { o: { 0: 'Landscape: across the paper', 1: 'Portrait: turned, along the paper' }, re: 1, then: v => { doc.side = +v; doc.fill = doc.side; if (!doc.side && doc.w > maxA) doc.w = maxA; } })), doc.side ? ctl(doc, 'fill', 'Fill the width of the paper', 'check', { wide: 1, re: 1, then: v => { if (!v) { doc.auto = 0; if (doc.h > maxA) doc.h = maxA; } } }) : null, ctl(doc, 'nogap', 'No gaps', 'check', { wide: 1, re: 1 }), h('div', { className: 'meta wide' }, prints()), ctl(doc, 'cut', 'Cut-out line with scissors', 'check', { wide: 1 })), h('div', { className: 'bs' }, sq)),
      sec('Border', false, h('div', { className: 'g' }, ...styleCtl(doc.border, { s: 's', t: 't', z: 'z', g: 'g' }), doc.border.s !== 'none' ? ctl(doc.border, 'i', 'From the edge', 'num', { lo: 0, hi: 96 }) : null)),
      sec('Background', false, h('div', { className: 'g' }, ctl(doc.bg, 'p', 'Pattern', 'select', { o: Z.PATTERNS, re: 1 }), ...(doc.bg.p === 'none' ? [] : [ctl(doc.bg, 'z', 'Spacing', 'num', { lo: 8, hi: 160 }), ctl(doc.bg, 'd', 'Weight', 'num', { lo: 1, hi: 16 }), ctl(doc.bg, 'halo', 'Keep it clear of text and symbols', 'check', { wide: 1 }), doc.bg.p === 'sym' ? symPick(doc.bg, 'sym') : null]))),
      sec('Theme', false, h('div', {}, th, h('div', { className: 'meta' }, 'Changes the border, background, fonts, symbols and the look of your photos. Undo brings the old look back.'))),
      layers(), sec('Grid and guides', false, gridCtl())); }
  function prints(){ const k = Z.scaleOf(doc, null, window.PRINTER.printableDots), mm = v => Math.round(v * k / MM), H = Z.arrange(doc, null).h;
    return 'Prints ' + (doc.side ? mm(H) + ' mm wide and ' + mm(doc.w) : mm(doc.w) + ' mm wide and ' + mm(H)) + ' mm long. ' + (doc.nogap ? 'No gaps: the blank strip above it is cut off first and drops away.' : 'No gaps cuts off the blank strip above it.'); }
  function layers(){ const b = h('div', {}); if (!doc.els.length) b.append(h('div', { className: 'meta' }, 'Nothing added yet.')); [...doc.els].reverse().forEach(e => { const n = h('span', {}, nameOf(e)); n.onclick = () => { sel = e.i; paint(); over(); }; const up = btn('\u2191', () => layer(e, 1)), dn = btn('\u2193', () => layer(e, -1)); up.title = 'Bring forward'; dn.title = 'Send back'; b.append(h('div', { className: 'ly' + (e.i === sel ? ' on' : '') }, n, up, dn, btn(e.lock ? 'Unlock' : 'Lock', () => { keep(); e.lock = e.lock ? 0 : 1; refresh(true); }))); }); return sec('Layers (front first)', false, b); }
  function gridCtl(){ const s = h('select', { id: 'dz_snap' }); for (const [v, t] of [[0, 'Off'], [4, '0.5 mm'], [8, '1 mm'], [16, '2 mm'], [40, '5 mm']]) s.add(new Option(t, v)); s.value = G.snap; const store = () => { try { localStorage.setItem('dzGrid', JSON.stringify(G)); } catch (e) {} over(); }; s.onchange = () => { G.snap = +s.value; store(); };
    const c = (k, t) => { const i = h('input', { type: 'checkbox', checked: !!G[k] }); i.onchange = () => { G[k] = i.checked ? 1 : 0; store(); }; return h('label', { className: 'chk wide' }, i, ' ' + t); }; return h('div', { className: 'g' }, h('div', {}, h('label', { htmlFor: 'dz_snap' }, 'Snap to grid'), s), c('show', 'Show the grid'), c('guide', 'Line up with other elements and the centre')); }
  function paintEl(e){ const g = h('div', { className: 'g' }), L = e.lock;
    panel.append(h('h3', {}, NAME[e.t], btn('Done', () => { sel = 0; paint(); over(); }, 'small')),
      h('div', { className: 'bs' }, btn('Duplicate', dup), btn('Forward', () => layer(e, 1)), btn('Back', () => layer(e, -1)), btn(L ? 'Unlock' : 'Lock', () => { keep(); e.lock = L ? 0 : 1; refresh(true); }), btn('Delete', del)), g);
    const c = (...a) => g.append(ctl(e, ...a));
    if (e.t === 'text') {
      if (e.ft === 'date') { const r = /^\+/.test(e.s), i = h('input', { type: 'text', value: e.s, id: 'dz_e_s' }); i.oninput = () => { keep('ds' + sel); e.s = i.value; draw(); }; g.append(h('div', { className: 'wide' }, h('label', { htmlFor: 'dz_e_s' }, 'Date to start with: +90 is 90 days from printing'), i)); }
      else c('s', e.k ? 'Text to start with' : 'Text', 'area', { wide: 1 });
      const fo = {}; for (const k in Z.FONTS) fo[k] = Z.FONTS[k][0]; c('f', 'Font', 'select', { o: fo }); c('z', 'Size', 'num', { lo: 10, hi: 400 }); c('al', 'Align', 'select', { o: { left: 'Left', center: 'Centre', right: 'Right' } });
      c('b', 'Bold', 'check'); c('it', 'Italic', 'check'); c('u', 'Underline', 'check'); c('tick', 'Tick boxes', 'check'); c('fit', 'Fit on one line', 'check');
      g.append(sec('Spacing, curve and background', false, h('div', { className: 'g' }, ctl(e, 'ls', 'Letter spacing', 'range', { lo: -4, hi: 30, wide: 1 }), ctl(e, 'cv', 'Curve (left: down, right: up)', 'range', { lo: -100, hi: 100, st: 2, wide: 1 }), ctl(e, 'lb', 'Behind the text', 'select', { o: { none: 'Nothing', white: 'White', black: 'Black, white text' }, wide: 1 }))),
        sec('Ask for this when printing', !!e.k, h('div', { className: 'g' }, ctl(e, 'k', 'Question (empty: always print it as it is)', 'text', { wide: 1, max: 40 }), ctl(e, 'pre', 'Words in front', 'text', { max: 60 }), ctl(e, 'ft', 'Kind', 'select', { o: { text: 'One line', long: 'Several lines', date: 'Date', num: 'Number, counts up' }, re: 1 }), ctl(e, 'e', 'If left empty', 'select', { o: { line: 'A line to write on', hide: 'Leave it out' } }))));
    } else if (e.t === 'sym') g.append(symPick(e, 's'));
    else if (e.t === 'pic') { const got = p => { keep(); Object.assign(e, LOOK(p)); e.h = Math.round(e.w * p.h / p.w); refresh(true); };
      g.append(h('div', { className: 'wide bs' }, e.d ? btn('Cut out or trace', () => pickPic(got, e)) : null, btn(e.d ? 'Another picture' : 'Choose picture', () => pickPic(got)))); c('m', 'Look', 'select', { o: Z.LOOKS }); c('ed', 'Edge', 'select', { o: Z.EDGES }); c('br', 'Brightness', 'range', { lo: -100, hi: 100 }); c('co', 'Contrast', 'range', { lo: -100, hi: 100 }); c('k', 'Ask for a picture when printing (its name; empty: no)', 'text', { wide: 1, max: 40 }); }
    else if (e.t === 'line') g.append(...styleCtl(e, { s: 'st', t: 'th', z: 'zz', g: 'g' }));
    else if (e.t === 'box') { c('sh', 'Shape', 'select', { o: { square: 'Square corners', round: 'Rounded', oval: 'Oval' } }); c('f', 'Fill', 'select', { o: { none: 'None', white: 'White', grey: 'Grey', black: 'Black' } }); g.append(...styleCtl(e, { s: 'st', t: 'th', z: 'zz', g: 'g' })); }
    else if (e.t === 'write') { c('n', 'Lines', 'num', { lo: 1, hi: 30 }); c('th', 'Thickness', 'num', { lo: 1, hi: 12 }); }
    else if (e.t === 'tear') { c('st', 'Perforation', 'select', { o: { dash: 'Dashes', dot: 'Dots' } }); c('th', 'Thickness', 'num', { lo: 1, hi: 12 }); c('nt', 'Notches at the edge', 'check'); c('sc', 'Scissors', 'check'); }
    else if (e.t === 'qr') { c('s', 'Link or words', 'text', { wide: 1 }); c('k', 'Ask for it when printing (question; empty: no)', 'text', { wide: 1, max: 40 }); }
    const num = [ctl(e, 'x', 'From left mm', 'num', { mm: 1, lo: -400, hi: 4000 }), ctl(e, 'y', 'From top mm', 'num', { mm: 1, lo: -400, hi: 4000 }), ctl(e, 'w', 'Width mm', 'num', { mm: 1, lo: 16, hi: 4000 })]; if (e.t !== 'text' && e.t !== 'line') num.push(ctl(e, 'h', 'Height mm', 'num', { mm: 1, lo: 8, hi: 4000 })); if (e.t !== 'tear') num.push(ctl(e, 'r', 'Turn \u00b0', 'num', { lo: -360, hi: 360 }));
    panel.append(sec('Position and size', innerWidth >= 900, h('div', { className: 'g' }, ...num), h('div', { className: 'bs' }, btn('Centre across', () => { keep(); e.x = Math.round((doc.w - e.w) / 2); refresh(true); }), btn('Centre down', () => { keep(); e.y = Math.round((lay.h - e.h) / 2); refresh(true); }))), layers());
    if (L) panel.querySelectorAll('.g input,.g select,.g textarea').forEach(i => { i.disabled = true; }); }

  // ---- Top bar, open, save, close --------------------------------------------------
  let bu, br, bs, nm;
  function paintBar(){ if (!root) return; bu.disabled = !undo.length; br.disabled = !redo.length; bs.disabled = busy; }
  async function save(){ if (busy) return; const n = nm.value.trim(); if (!n) { toast('give the template a name first', true); nm.focus(); return; } doc.name = n; busy = true; paintBar(); try { if (await done(tidy(snap(doc)))) close(true); } catch (e) { toast(e.message, true); } busy = false; paintBar(); }
  function close(force){ if (!root) return; if (!force && dirty() && !confirm('Leave without saving your changes?')) return; root.remove(); root = null; document.body.classList.remove('dzon'); window.removeEventListener('keydown', keys); window.removeEventListener('resize', draw); window.removeEventListener('beforeunload', warn); if (out) out(); }
  const warn = e => { if (dirty()) { e.preventDefault(); e.returnValue = ''; } };
  // open(design, save(design) -> true when stored, closed())
  function open(d, onSave, onClose){ if (root) return; doc = Z.clean(d); done = onSave; out = onClose; sel = 0; undo = []; redo = []; mode = ''; zoom = 1; pinch = null; coalesce = ''; opened.clear();
    if (!document.getElementById('dzcss')) document.head.append(h('style', { id: 'dzcss' }, CSS));
    nm = h('input', { value: doc.name, maxLength: 40, placeholder: 'Template name', 'aria-label': 'Template name' }); nm.oninput = () => { doc.name = nm.value; };
    bar = h('div', { className: 'dzb' }, btn('Close', () => close()), nm, bu = btn('\u21b6', () => step(undo, redo)), br = btn('\u21b7', () => step(redo, undo)), bs = btn('Save', save, '')); bu.title = 'Undo'; br.title = 'Redo'; bu.setAttribute('aria-label', 'Undo'); br.setAttribute('aria-label', 'Redo');
    cv = h('canvas', {}); ov = h('canvas', {}); stage = h('div', { id: 'dzs' }, h('div', { id: 'dzw' }, cv, ov)); panel = h('div', { id: 'dzp' });
    root = h('div', { id: 'dz', role: 'dialog', 'aria-label': 'Template designer' }, bar, h('div', { id: 'dzm' }, h('div', { id: 'dzv' }, stage, h('div', { id: 'dzz' }, btn('\u2212', () => setZoom(zoom / 1.4)), zl = btn('100%', () => { zoom = 1; size(); over(); }), btn('+', () => setZoom(zoom * 1.4)))), panel)); zl.title = 'Back to the whole template'; zl.previousSibling.setAttribute('aria-label', 'Zoom out'); zl.nextSibling.setAttribute('aria-label', 'Zoom in'); const pv = document.getElementById('pvBar'); if (pv) root.style.top = pv.offsetHeight + 'px';
    document.body.append(root); document.body.classList.add('dzon');
    ov.addEventListener('pointerdown', down); ov.addEventListener('pointermove', move); ov.addEventListener('pointerup', up); ov.addEventListener('pointercancel', up);
    stage.addEventListener('wheel', e => { if (!e.ctrlKey && !e.metaKey) return; e.preventDefault(); setZoom(zoom * Math.exp(-e.deltaY / 300), e.clientX, e.clientY); }, { passive: false });
    // Two fingers zoom and move the paper.
    stage.addEventListener('touchstart', e => { if (e.touches.length === 2) { e.preventDefault(); undrag(); pinch = Object.assign(two(e.touches), { z: zoom }); } }, { passive: false });
    stage.addEventListener('touchmove', e => { if (!pinch || e.touches.length !== 2) return; e.preventDefault(); const t = two(e.touches); stage.scrollLeft -= t.x - pinch.x; stage.scrollTop -= t.y - pinch.y; pinch.x = t.x; pinch.y = t.y; setZoom(pinch.z * t.d / Math.max(20, pinch.d), t.x, t.y); }, { passive: false });
    for (const n of ['touchend', 'touchcancel']) stage.addEventListener(n, e => { if (e.touches.length < 2) pinch = null; });
    // A finger on an element moves it; a finger on empty paper scrolls.
    ov.addEventListener('touchstart', e => { if (e.touches.length !== 1) return; const p = point(e.touches[0]), q = grab(p) || hit(p); if (mode || (q && (q === true || typeof q === 'string' || !q.lock))) e.preventDefault(); }, { passive: false });
    window.addEventListener('keydown', keys); window.addEventListener('resize', draw); window.addEventListener('beforeunload', warn);
    lay = Z.render(doc, null); if (doc.auto) doc.h = lay.h; for (const e of doc.els) if (e.t === 'text') e.h = lay.els.find(x => x.i === e.i).h; refresh(true); saved = sig(); }
  return { open, close, get doc(){ return doc; }, get sel(){ return sel; }, select(i){ sel = i; paint(); over(); } };
})();
