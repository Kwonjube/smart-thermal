// styler.js - turns a photo or screenshot into a picture for a template: trace
// round a face (or take an oval, a heart or the whole picture), pull the line
// where it is off, then choose a look. Nothing is made up: the looks only
// change how the photo's own light and dark become black and white.
window.DZ_STYLE = (() => {
  'use strict';
  const Z = window.DZ;
  const CSS = `
  #dzy{position:fixed;left:0;right:0;top:0;bottom:0;z-index:70;background:var(--bg);color:var(--ink);display:flex;flex-direction:column}
  #dzy .dzb{display:flex;gap:6px;align-items:center;padding:8px;background:var(--card);border-bottom:1px solid var(--line)}#dzy .dzb b{flex:1 1 auto;text-align:center;font-size:14px}#dzy .dzb button{min-height:40px;padding:8px 12px}
  #dzyb{flex:1 1 auto;overflow-y:auto;padding:12px;max-width:760px;width:100%;margin:0 auto;box-sizing:border-box}
  #dzyb .cv{position:relative;margin:8px auto;background:var(--line);touch-action:none}#dzyb .cv canvas{display:block;width:100%;height:100%}
  #dzyb .bs{display:flex;flex-wrap:wrap;gap:6px;margin:6px 0}#dzyb .bs button{flex:1 1 auto;width:auto;padding:8px 10px;font-size:13px;min-height:40px}#dzyb .on{outline:3px solid var(--accent);outline-offset:-3px}
  #dzyb .lk{display:grid;grid-template-columns:repeat(auto-fill,minmax(104px,1fr));gap:8px;margin:8px 0}#dzyb .lk button{background:#fff;color:#111;border:1px solid var(--line);padding:6px;font-size:12px;height:auto;font-weight:400}#dzyb .lk canvas{display:block;width:100%;height:96px;object-fit:contain;margin-bottom:4px}
  #dzyb label{margin:8px 0 3px}#dzyb input[type=range]{width:100%;accent-color:var(--accent)}`;
  const mk = (t, a, ...k) => { const e = Object.assign(document.createElement(t), a || {}); e.append(...k); return e; };
  let root = null;

  // Round shapes as a ring of points, 0..1 across the picture.
  const ring = (n, f) => Array.from({ length: n }, (_, i) => f(i / n * 2 * Math.PI));
  function evenly(p, n){           // the same line as n points, equally spaced
    const c = [0]; for (let i = 1; i <= p.length; i++) { const a = p[i - 1], b = p[i % p.length]; c.push(c[i - 1] + Math.hypot(b[0] - a[0], b[1] - a[1])); }
    const L = c[p.length], o = []; let j = 1; for (let i = 0; i < n; i++) { const s = L * i / n; while (j < p.length && c[j] < s) j++; const a = p[j - 1], b = p[j % p.length], f = (s - c[j - 1]) / (c[j] - c[j - 1] || 1); o.push([a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f]); } return o; }
  const smooth = (p, t) => { for (let k = 0; k < t; k++) p = p.map((q, i) => { const a = p[(i + p.length - 1) % p.length], b = p[(i + 1) % p.length]; return [(a[0] + 2 * q[0] + b[0]) / 4, (a[1] + 2 * q[1] + b[1]) / 4]; }); return p; };

  // Moves the line to the strongest edge near it. Every point may slide in or
  // out a little; neighbours may not differ much, so it stays one smooth line.
  function toEdge(p, g, w, h){
    const n = p.length, R = Math.max(5, Math.round(Math.min(w, h) * 0.035)), K = 2 * R + 1, at = (x, y) => g[Math.max(0, Math.min(h - 1, Math.round(y))) * w + Math.max(0, Math.min(w - 1, Math.round(x)))];
    const N = p.map((q, i) => { const a = p[(i + n - 1) % n], b = p[(i + 1) % n], dx = b[0] - a[0], dy = b[1] - a[1], l = Math.hypot(dx, dy) || 1; return [dy / l, -dx / l]; });
    const E = p.map((q, i) => Array.from({ length: K }, (_, k) => { const d = k - R, x = q[0] + N[i][0] * d, y = q[1] + N[i][1] * d; return -Math.min(70, Math.abs(at(x + N[i][0] * 2, y + N[i][1] * 2) - at(x - N[i][0] * 2, y - N[i][1] * 2))) + Math.abs(d) * 26 / R; }));
    let best = null; let C = E[0].slice(); const B = [];
    for (let i = 1; i < n; i++) { const D = new Array(K), b = new Array(K); for (let k = 0; k < K; k++) { let m = 1e9, w0 = k; for (let j = Math.max(0, k - 2); j <= Math.min(K - 1, k + 2); j++) { const v = C[j] + (j - k) * (j - k) * 5; if (v < m) { m = v; w0 = j; } } D[k] = m + E[i][k]; b[k] = w0; } B.push(b); C = D; }
    let k = C.indexOf(Math.min(...C)); const o = new Array(n); for (let i = n - 1; i >= 0; i--) { o[i] = [p[i][0] + N[i][0] * (k - R), p[i][1] + N[i][1] * (k - R)]; if (i) k = B[i - 1][k]; }
    return smooth(o, 2); }

  const choose = () => new Promise(ok => { const f = mk('input', { type: 'file', accept: 'image/*' }); f.onchange = () => ok(f.files[0] || null); f.oncancel = () => ok(null); f.click(); });
  // The part that is not see-through: a ready-made cut-out fills its space.
  function solid(b){ const k = Math.min(1, 300 / Math.max(b.width, b.height)), w = Math.max(1, b.width * k | 0), h = Math.max(1, b.height * k | 0), x = mk('canvas', { width: w, height: h }).getContext('2d', { willReadFrequently: true }); x.drawImage(b, 0, 0, w, h);
    const p = x.getImageData(0, 0, w, h).data; let l = w, r = 0, t = h, d = 0; for (let i = 0; i < w * h; i++) if (p[i * 4 + 3] > 20) { l = Math.min(l, i % w); r = Math.max(r, i % w + 1); t = Math.min(t, i / w | 0); d = Math.max(d, (i / w | 0) + 1); }
    return r - l < 4 || d - t < 4 ? [0, 0, b.width, b.height] : [l / w * b.width, t / h * b.height, (r - l) / w * b.width, (d - t) / h * b.height]; }
  async function load(src){ let b; if (src instanceof Blob) b = await createImageBitmap(src, { imageOrientation: 'from-image' }); else { b = new Image(); b.src = src; await b.decode(); }   // not fetch(): the website's page rules allow data: only for images
    const B = solid(b), k = Math.min(1, 1400 / Math.max(B[2], B[3])), c = mk('canvas', { width: Math.max(8, Math.round(B[2] * k)), height: Math.max(8, Math.round(B[3] * k)) }), x = c.getContext('2d', { willReadFrequently: true });
    x.fillStyle = '#fff'; x.fillRect(0, 0, c.width, c.height); x.imageSmoothingQuality = 'high'; x.drawImage(b, ...B, 0, 0, c.width, c.height); const im = x.getImageData(0, 0, c.width, c.height), p = im.data, g = new Float32Array(p.length / 4); let ends = 0, flips = 0;
    for (let i = 0; i < g.length; i++) { const o = i * 4, v = g[i] = 0.299 * p[o] + 0.587 * p[o + 1] + 0.114 * p[o + 2]; p[o] = p[o + 1] = p[o + 2] = v; if (v < 40 || v > 215) ends++; if (i && Math.abs(v - g[i - 1]) > 128) flips++; } x.putImageData(im, 0, 0); return { c, g, line: ends / g.length > 0.93 && flips / g.length < 0.12 }   /* many flips: a dithered photo */; }

  // open({ from, theme, max, bytes }) -> { d, w, h, m, br, co, ed, cut }, or null.
  // from: a picture styled before, to change it; otherwise a file is asked for.
  async function open(o){
    if (root) return null; const old = o.from && o.from.d ? o.from : null, file = old ? old.d : await choose(); if (!file) return null;
    let P; try { P = await load(file); } catch (e) { throw new Error('could not read that picture'); }
    const W = P.c.width, H = P.c.height, th = (window.DZ_THEMES || {})[o.theme];
    const S = Object.assign({ m: P.line ? 'line' : th ? th.pic : 'clean', br: 0, co: 0, ed: 'none' }, old ? { m: old.m, br: old.br, co: old.co, ed: old.ed } : {});
    let pts = old && old.cut.length > 5 ? Array.from({ length: old.cut.length / 2 | 0 }, (_, i) => [old.cut[i * 2] / 1000 * W, old.cut[i * 2 + 1] / 1000 * H]) : null, tool = pts ? 'line' : 'whole', drawn = null, drag = null;
    if (!document.getElementById('dzycss')) document.head.append(mk('style', { id: 'dzycss' }, CSS));
    return new Promise(ok => {
      const btn = (t, f, c) => mk('button', { type: 'button', className: c == null ? 'ghost' : c, onclick: f }, t);
      const cv = mk('canvas'), wrap = mk('div', { className: 'cv' }, cv), tools = mk('div', { className: 'bs' }), fix = mk('div', { className: 'bs' }), hint = mk('div', { className: 'meta' }), looks = mk('div', { className: 'lk' });
      const end = r => { root.remove(); root = null; window.removeEventListener('resize', show); ok(r); };
      const range = (k, t) => { const i = mk('input', { type: 'range', min: -100, max: 100, value: S[k], id: 'dzy_' + k }); i.oninput = () => { S[k] = +i.value; later(); }; return mk('div', { style: 'flex:1 1 160px' }, mk('label', { htmlFor: i.id }, t), i); };
      const ed = mk('select', { id: 'dzy_ed' }); for (const k in Z.EDGES) ed.add(new Option(Z.EDGES[k], k)); ed.value = S.ed; ed.onchange = () => { S.ed = ed.value; later(); };
      root = mk('div', { id: 'dzy' }, mk('div', { className: 'dzb' }, btn('Cancel', () => end(null)), mk('b', {}, 'Picture'), btn('Use', use, '')), mk('div', { id: 'dzyb' }, tools, hint, wrap, fix,
        mk('label', {}, th ? 'Look (' + Z.LOOKS[th.pic] + ' suits ' + th.n + ')' : 'Look'), looks, mk('div', { className: 'row' }, range('br', 'Brightness'), range('co', 'Contrast'), mk('div', { style: 'flex:1 1 130px' }, mk('label', { htmlFor: 'dzy_ed' }, 'Edge'), ed))));
      document.body.append(root); const pv = document.getElementById('pvBar'); if (pv) root.style.top = pv.offsetHeight + 'px'; window.addEventListener('resize', show);

      function set(t){ tool = t; drawn = null; const cx = W / 2, cy = H / 2, r = Math.min(W, H) * 0.42;
        if (t === 'whole' || t === 'trace') pts = null; else if (t === 'oval') pts = ring(72, a => [cx + r * 0.78 * Math.cos(a), cy + r * Math.sin(a)]);
        else if (t === 'heart') pts = ring(72, a => [cx + r * Math.pow(Math.sin(a), 3), cy - r * (13 * Math.cos(a) - 5 * Math.cos(2 * a) - 2 * Math.cos(3 * a) - Math.cos(4 * a)) / 16]); if (t !== 'whole' && t !== 'trace') tool = 'line'; bar(t); show(); later(); }
      function bar(t){ tools.textContent = ''; for (const [k, n] of [['trace', 'Trace round it'], ['oval', 'Oval'], ['heart', 'Heart'], ['whole', 'Whole picture']]) { const b = btn(n, () => set(k)); if (k === t) b.classList.add('on'); tools.append(b); }
        hint.textContent = tool === 'trace' ? 'Draw round the face with a finger. Close is good enough.' : pts ? 'Pull the line where it is off. Drag inside to move it.' : 'Trace round a face to lift it off its background.';
        fix.textContent = ''; if (pts) { const sz = f => () => { const c = mid(); pts = pts.map(q => [c[0] + (q[0] - c[0]) * f, c[1] + (q[1] - c[1]) * f]); show(); later(); };
          fix.append(btn('Snap to the edge', () => { pts = toEdge(evenly(pts, 96), P.g, W, H); show(); later(); }), btn('Smaller', sz(1 / 1.05)), btn('Bigger', sz(1.05)), btn('Trace again', () => set('trace'))); } }
      const mid = () => { let x = 0, y = 0; for (const q of pts) { x += q[0]; y += q[1]; } return [x / pts.length, y / pts.length]; };
      function show(){ const room = root.querySelector('#dzyb').clientWidth - 24, hh = Math.max(220, innerHeight * 0.46), k = Math.min(room / W, hh / H), dpr = devicePixelRatio || 1; wrap.style.width = W * k + 'px'; wrap.style.height = H * k + 'px'; cv.width = Math.round(W * k * dpr); cv.height = Math.round(H * k * dpr);
        const x = cv.getContext('2d'), s = cv.width / W, line = drawn || pts; x.drawImage(P.c, 0, 0, cv.width, cv.height); if (!line || line.length < 2) return; const path = () => { line.forEach((q, i) => i ? x.lineTo(q[0] * s, q[1] * s) : x.moveTo(q[0] * s, q[1] * s)); };
        if (!drawn) { x.fillStyle = 'rgba(255,255,255,.72)'; x.beginPath(); x.rect(0, 0, cv.width, cv.height); path(); x.closePath(); x.fill('evenodd'); }
        x.beginPath(); path(); if (!drawn) x.closePath(); x.strokeStyle = '#fff'; x.lineWidth = 5 * dpr; x.stroke(); x.strokeStyle = '#1a73e8'; x.lineWidth = 2.5 * dpr; x.stroke(); }
      const at = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * W, (e.clientY - r.top) / r.height * H]; };
      const inside = p => { let c = false; for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) if ((pts[i][1] > p[1]) !== (pts[j][1] > p[1]) && p[0] < (pts[j][0] - pts[i][0]) * (p[1] - pts[i][1]) / (pts[j][1] - pts[i][1]) + pts[i][0]) c = !c; return c; };
      cv.onpointerdown = e => { const p = at(e), dot = W / cv.clientWidth; if (tool === 'trace') { drawn = [p]; drag = { k: 'draw' }; } else if (pts) { let d = 1e9; for (const q of pts) d = Math.min(d, Math.hypot(q[0] - p[0], q[1] - p[1])); drag = d < 26 * dot ? { k: 'pull', p, from: pts, r: Math.max(26 * dot, Math.min(W, H) * 0.09) } : inside(p) ? { k: 'move', p, from: pts } : null; } if (drag) { cv.setPointerCapture(e.pointerId); e.preventDefault(); } };
      cv.onpointermove = e => { if (!drag) return; const p = at(e); if (drag.k === 'draw') { const l = drawn[drawn.length - 1]; if (Math.hypot(p[0] - l[0], p[1] - l[1]) > W / 250) drawn.push(p); }
        else { const dx = p[0] - drag.p[0], dy = p[1] - drag.p[1]; pts = drag.from.map(q => { const f = drag.k === 'move' ? 1 : Math.exp(-Math.pow(Math.hypot(q[0] - drag.p[0], q[1] - drag.p[1]) / drag.r, 2)); return [q[0] + dx * f, q[1] + dy * f]; }); } show(); };
      cv.onpointerup = cv.onpointercancel = () => { if (!drag) return; const k = drag.k; drag = null; if (k === 'draw') { const l = drawn; drawn = null; const xs = l.map(q => q[0]), ys = l.map(q => q[1]); if (l.length < 8 || Math.max(...xs) - Math.min(...xs) < W * 0.04 || Math.max(...ys) - Math.min(...ys) < H * 0.04) { show(); return; } pts = smooth(evenly(l, 96), 3); tool = 'line'; bar('trace'); } show(); later(); };

      // The part kept, cut down to size, with the line in thousandths of it.
      function part(max, q){ let x0 = 0, y0 = 0, x1 = W, y1 = H; if (pts) { const m = Math.min(W, H) * 0.01; x0 = Math.max(0, Math.floor(Math.min(...pts.map(q => q[0])) - m)); x1 = Math.min(W, Math.ceil(Math.max(...pts.map(q => q[0])) + m)); y0 = Math.max(0, Math.floor(Math.min(...pts.map(q => q[1])) - m)); y1 = Math.min(H, Math.ceil(Math.max(...pts.map(q => q[1])) + m)); }
        const w = Math.max(8, x1 - x0), h = Math.max(8, y1 - y0), k = Math.min(1, max / Math.max(w, h)), c = mk('canvas', { width: Math.max(8, Math.round(w * k)), height: Math.max(8, Math.round(h * k)) }), x = c.getContext('2d'); x.imageSmoothingQuality = 'high'; x.drawImage(P.c, x0, y0, w, h, 0, 0, c.width, c.height);
        return { c, w: c.width, h: c.height, cut: pts ? evenly(pts, 96).flatMap(q => [Math.round((q[0] - x0) / w * 1000), Math.round((q[1] - y0) / h * 1000)]) : [] }; }
      let t = 0; function later(){ clearTimeout(t); t = setTimeout(tiles, 60); }
      let n = 0; function tiles(){ if (!root) return; const p = part(420), k = Math.min(1, 210 / Math.max(p.w, p.h)); n++; looks.textContent = ''; for (const m in Z.LOOKS) { const c = Z.art(p.c, { d: 'tile' + n, m, br: S.br, co: S.co, ed: S.ed, cut: p.cut }, Math.round(p.w * k), Math.round(p.h * k), 0, true), b = btn('', () => { S.m = m; looks.querySelectorAll('.on').forEach(q => q.classList.remove('on')); b.classList.add('on'); }); b.append(c, Z.LOOKS[m]); b.dataset.look = m; if (m === S.m) b.classList.add('on'); looks.append(b); } }
      function use(){ const p = part(o.max || 576); let d = ''; for (const q of [0.82, 0.7, 0.55, 0.4, 0.3]) { d = p.c.toDataURL('image/jpeg', q); if (d.length < (o.bytes || 45000)) break; } end({ d, w: p.w, h: p.h, cut: p.cut, m: S.m, br: S.br, co: S.co, ed: S.ed }); }
      bar(pts ? 'trace' : 'whole'); show(); tiles();
    });
  }
  return { open, toEdge };
})();
