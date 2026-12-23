// engine.js - draws a template exactly as it will print. Used by the preview,
// the print button and the designer (editor.js) alike, so all three agree.
//
// A design is a small JSON document. Every length is in printer dots
// (8 dots = 1 mm):
//   { v, name, w, h, auto, side, fill, nogap, shape, corner, cr, cut,
//     border:{ s, t, z, g, i, sym }, bg:{ p, z, d, sym, halo },
//     th (its theme), imgs:[{ i, d, m, br, co, cut, ed }] (pictures used as symbols), els:[...] }
// Elements are drawn first to last (later ones are in front):
//   text   s f z b i u al ls cv fit tick lb pre | k ft e  (k = asked at print)
//   sym    s          one built-in symbol, any character ("x:" + character), or
//                     one of the design's own pictures ("p:" + its number in imgs)
//   pic    d m br co cut ed   a picture (data: URL) and its look (see LOOKS)
//   line   st t zz g sym        a rule in any border style
//   box    sh f st t zz g sym   a frame or filled shape
//   write  n t        ruled lines to write on
//   tear   st t sc nt a section to tear off
//   qr     s
// All have i (id), x y w h (before rotation), r (degrees), lock.
window.DZ = (() => {
  'use strict';
  const MM = 8, SANS = 'Helvetica, Arial, sans-serif';
  // Stored on the printer, so a template looks the same on every device.
  // They are cut-down copies of open fonts under names of our own, as their
  // licence asks (LICENSES.txt).
  const FONTS = {
    clear:   ['Clear',      '"ST Clear", ' + SANS,   [['clear', '400'], ['clearb', '700']]],
    narrow:  ['Narrow',     '"ST Narrow", "Arial Narrow", ' + SANS, [['narrow', '400']]],
    comic:   ['Comic',      '"ST Comic", ' + SANS,   [['comic', '400']]],
    western: ['Western',    '"ST Western", Georgia, serif', [['western', '400']]],
    script:  ['Script',     '"ST Script", cursive',  [['script', '400']]],
    serif:   ['Serif',      'Georgia, "Times New Roman", serif', []],
    mono:    ['Typewriter', '"Courier New", Courier, "Liberation Mono", monospace', []]
  };
  const SYM = window.DZ_SYMBOLS || {};
  const BORDERS = { none: 'None', solid: 'Straight', double: 'Double', dash: 'Dashed', dot: 'Dotted',
    wave: 'Squiggly', zig: 'Zigzag', sym: 'Symbols', film: 'Film strip', bulbs: 'Light bulbs',
    check: 'Checks', rope: 'Rope', lace: 'Lace' };
  const PATTERNS = { none: 'None', dots: 'Dots', lines: 'Stripes', grid: 'Grid', checks: 'Checks',
    waves: 'Waves', rays: 'Sunburst', confetti: 'Confetti', sym: 'Symbols' };
  const SHAPES = { rect: 'Rectangle', oval: 'Oval', heart: 'Heart', tag: 'Gift tag', burst: 'Starburst' };
  const CORNERS = { square: 'Square', round: 'Rounded', scallop: 'Scalloped', ticket: 'Ticket notches' };

  // ---- Reading a design safely --------------------------------------------
  // Anyone with the printer's link can save a template, so what comes back is
  // treated as untrusted: known fields only, numbers in range, no addresses.
  const num = (v, d, lo, hi) => { v = +v; return isFinite(v) && v !== null ? Math.min(hi, Math.max(lo, v)) : d; };
  const pick = (v, set, d) => Object.prototype.hasOwnProperty.call(set, v) ? v : d;
  const str = (v, n) => typeof v === 'string' ? v.slice(0, n) : '';
  const symOk = v => typeof v === 'string' && (/^x:/.test(v) ? v.slice(0, 14) : /^p:\d{1,4}$/.test(v) ? v : pick(v, SYM, 'star')) || 'star';
  const NEW = {
    text: { w: 300, h: 40, s: 'Text', f: 'clear', z: 32, al: 'center' },
    sym: { w: 96, h: 96, s: 'star' }, pic: { w: 240, h: 180, m: 'photo', br: 0 },
    line: { w: 300, h: 12, st: 'solid', th: 3, zz: 20, g: 8, sym: 'star' },
    box: { w: 240, h: 120, sh: 'square', f: 'none', st: 'solid', th: 3, zz: 20, g: 8, sym: 'star' },
    write: { w: 320, h: 96, n: 2, th: 2 }, tear: { w: 140, h: 200, st: 'dash', th: 3, sc: 1, nt: 1 },
    qr: { w: 168, h: 168, s: 'https://' }
  };
  // The look of a picture, and the picture itself: nothing but a data: URL.
  const isImg = v => typeof v === 'string' && /^data:image\/(jpeg|png|webp);base64,[A-Za-z0-9+/=]+$/.test(v);
  const pic = e => ({ d: isImg(e.d) ? e.d : '', m: pick(e.m, LOOKS, 'photo'), br: num(e.br, 0, -100, 100), co: num(e.co, 0, -100, 100), ed: pick(e.ed, EDGES, 'none'),
    cut: Array.isArray(e.cut) && e.cut.length > 5 ? e.cut.slice(0, 400).map(q => Math.round(num(q, 0, -100, 1100))) : [] });
  function clean(d){
    d = d && typeof d === 'object' ? d : {};
    const b = d.border || {}, g = d.bg || {};
    const o = { v: 1, name: str(d.name, 40), w: num(d.w, 576, 80, 4000), h: num(d.h, 320, 80, 4000),
      auto: d.auto ? 1 : 0, side: d.side ? 1 : 0, fill: d.fill ? 1 : 0, nogap: d.nogap ? 1 : 0, shape: pick(d.shape, SHAPES, 'rect'),
      corner: pick(d.corner, CORNERS, 'square'), cr: num(d.cr, 28, 4, 160), cut: d.cut ? 1 : 0, th: /^[a-z]{1,8}$/.test(d.th || '') ? d.th : '',
      imgs: (Array.isArray(d.imgs) ? d.imgs.slice(0, 12) : []).filter(q => q && isImg(q.d)).map(q => Object.assign({ i: num(q.i, 1, 1, 9999) | 0 }, pic(q))),
      border: { s: pick(b.s, BORDERS, 'none'), t: num(b.t, 4, 1, 24), z: num(b.z, 24, 6, 96), g: num(b.g, 10, 0, 96),
                i: num(b.i, 8, 0, 96), sym: symOk(b.sym) },
      bg: { p: pick(g.p, PATTERNS, 'none'), z: num(g.z, 28, 8, 160), d: num(g.d, 3, 1, 16), sym: symOk(g.sym), halo: g.halo === 0 ? 0 : 1 },
      els: [] };
    const ids = new Set(); let top = 0;
    for (const e of Array.isArray(d.els) ? d.els.slice(0, 80) : []) {
      const n = e && Object.prototype.hasOwnProperty.call(NEW, e.t) && NEW[e.t]; if (!n) continue;
      const x = { t: e.t, i: num(e.i, 0, 0, 9999) | 0, x: num(e.x, 0, -4000, 4000), y: num(e.y, 0, -4000, 4000),
                  w: num(e.w, n.w, 8, 4000), h: num(e.h, n.h, 4, 4000), r: num(e.r, 0, -360, 360), lock: e.lock ? 1 : 0 };
      if (!x.i || ids.has(x.i)) x.i = Math.max(0, top, ...(d.els.map(q => (q && +q.i) || 0))) + 1;
      ids.add(x.i); top = Math.max(top, x.i);
      if (e.t === 'text') {
        Object.assign(x, { s: str(e.s, 2000), f: pick(e.f, FONTS, 'clear'), z: num(e.z, 32, 10, 400), b: e.b ? 1 : 0, it: e.it ? 1 : 0, u: e.u ? 1 : 0,
          al: ['left', 'center', 'right'].includes(e.al) ? e.al : 'left', ls: num(e.ls, 0, -10, 60), cv: num(e.cv, 0, -100, 100),
          fit: e.fit ? 1 : 0, tick: e.tick ? 1 : 0, lb: ['none', 'white', 'black'].includes(e.lb) ? e.lb : 'none', pre: str(e.pre, 60),
          k: str(e.k, 40), ft: ['text', 'long', 'date', 'num'].includes(e.ft) ? e.ft : 'text', e: e.e === 'hide' ? 'hide' : 'line' });
      } else if (e.t === 'sym') x.s = symOk(e.s);
      else if (e.t === 'pic') Object.assign(x, pic(e), { k: str(e.k, 40) });
      else if (e.t === 'qr') Object.assign(x, { s: str(e.s, 200), k: str(e.k, 40) });
      else if (e.t === 'write') x.n = num(e.n, 2, 1, 30) | 0;
      if (e.t === 'line' || e.t === 'box' || e.t === 'tear' || e.t === 'write') x.th = num(e.th, e.t === 'write' ? 2 : 3, 1, 24);
      if (e.t === 'line' || e.t === 'box') Object.assign(x, { st: pick(e.st, BORDERS, 'solid'), zz: num(e.zz, 20, 6, 96), g: num(e.g, 8, 0, 96), sym: symOk(e.sym) });
      if (e.t === 'box') Object.assign(x, { sh: ['square', 'round', 'oval'].includes(e.sh) ? e.sh : 'square', f: ['none', 'white', 'black', 'grey'].includes(e.f) ? e.f : 'none' });
      if (e.t === 'tear') Object.assign(x, { st: e.st === 'dot' ? 'dot' : 'dash', sc: e.sc ? 1 : 0, nt: e.nt ? 1 : 0 });
      o.els.push(x);
    }
    return o;
  }

  // ---- Outlines: every shape as a closed run of points ----------------------
  const arc = (cx, cy, r, a0, a1, out) => {
    const n = Math.max(2, Math.ceil(Math.abs(a1 - a0) * r / 5));
    for (let k = 0; k <= n; k++) { const a = a0 + (a1 - a0) * k / n; out.push([cx + r * Math.cos(a), cy + r * Math.sin(a)]); }
  };
  function outline(d, W, H, i){          // i: how far inside the edge
    const p = [], PI = Math.PI, w = W - i, h = H - i, m = Math.min(W, H) / 2;
    if (d.shape === 'oval') { const n = 160; for (let k = 0; k < n; k++) { const a = 2 * PI * k / n - PI / 2;
      p.push([W / 2 + (W / 2 - i) * Math.cos(a), H / 2 + (H / 2 - i) * Math.sin(a)]); } return p; }
    if (d.shape === 'heart' || d.shape === 'burst') {
      const raw = [];
      if (d.shape === 'heart') for (let k = 0; k < 160; k++) { const a = 2 * PI * k / 160;
        raw.push([Math.pow(Math.sin(a), 3), -(13 * Math.cos(a) - 5 * Math.cos(2 * a) - 2 * Math.cos(3 * a) - Math.cos(4 * a)) / 16]); }
      else { const n = 22; for (let k = 0; k < n * 2; k++) { const a = PI * k / n - PI / 2, r = k % 2 ? 0.86 : 1; raw.push([r * Math.cos(a), r * Math.sin(a)]); } }
      const xs = raw.map(q => q[0]), ys = raw.map(q => q[1]), x0 = Math.min(...xs), x1 = Math.max(...xs), y0 = Math.min(...ys), y1 = Math.max(...ys);
      return raw.map(q => [i + (q[0] - x0) / (x1 - x0) * (W - 2 * i), i + (q[1] - y0) / (y1 - y0) * (H - 2 * i)]);
    }
    if (d.shape === 'tag') { const c = Math.min(H * 0.3, W * 0.25), t = i * 0.42;
      return [[c + t, i], [w, i], [w, h], [c + t, h], [i, H - c - t], [i, c + t]]; }
    const r = Math.min(d.cr, m - 2);
    if (d.corner === 'round') { const q = Math.max(1, r - i), c = Math.max(r, i + 1);
      arc(c, c, q, PI, 1.5 * PI, p); arc(W - c, c, q, 1.5 * PI, 2 * PI, p); arc(W - c, H - c, q, 0, PI / 2, p); arc(c, H - c, q, PI / 2, PI, p); return p; }
    if (d.corner === 'scallop') { const R = r + i, a = Math.asin(Math.min(1, i / R));   // bites centred on the outer corners
      arc(0, 0, R, PI / 2 - a, a, p); arc(W, 0, R, PI - a, PI / 2 + a, p); arc(W, H, R, 1.5 * PI - a, PI + a, p); arc(0, H, R, 2 * PI - a, 1.5 * PI + a, p); return p; }
    if (d.corner === 'ticket') { const q = Math.min(r, H / 2 - 12), R = q + i, a = Math.asin(Math.min(1, i / R));
      p.push([i, i], [w, i]); arc(W, H / 2, R, 1.5 * PI - a, PI / 2 + a, p); p.push([w, h], [i, h]); arc(0, H / 2, R, PI / 2 - a, -PI / 2 + a, p); return p; }
    return [[i, i], [w, i], [w, h], [i, h]];
  }
  const trace = (cx, p, closed) => { cx.beginPath(); p.forEach((q, k) => k ? cx.lineTo(q[0], q[1]) : cx.moveTo(q[0], q[1])); if (closed) cx.closePath(); };

  // Splits a line at its sharp corners, so a pattern can start and end neatly
  // at each one, and walks each piece by distance.
  function runs(p, closed){
    const q = closed ? p.concat([p[0]]) : p, cum = [0];
    for (let k = 1; k < q.length; k++) cum.push(cum[k - 1] + Math.hypot(q[k][0] - q[k - 1][0], q[k][1] - q[k - 1][1]));
    const dir = k => Math.atan2(q[k][1] - q[k - 1][1], q[k][0] - q[k - 1][0]);
    const cuts = [0];
    for (let k = 1; k < q.length - 1; k++) { let t = Math.abs(dir(k + 1) - dir(k)); if (t > Math.PI) t = 2 * Math.PI - t; if (t > 0.6) cuts.push(k); }
    cuts.push(q.length - 1);
    const at = s => { let k = 1; while (k < q.length - 1 && cum[k] < s) k++;
      const l = cum[k] - cum[k - 1] || 1, f = (s - cum[k - 1]) / l, a = dir(k);
      return { x: q[k - 1][0] + (q[k][0] - q[k - 1][0]) * f, y: q[k - 1][1] + (q[k][1] - q[k - 1][1]) * f, a }; };
    const out = [];
    for (let c = 1; c < cuts.length; c++) { const s0 = cum[cuts[c - 1]], L = cum[cuts[c]] - s0; if (L > 1) out.push({ s0, L, at: s => at(s0 + s) }); }
    return out;
  }

  const paths = {};
  const symPath = k => paths[k] || (paths[k] = new Path2D((SYM[k] || SYM.star || '').replace(/^e/, '')));
  let own = [];                                // the pictures of the design being drawn
  function symbol(cx, k, x, y, w, h, halo){   // centred on x, y
    if (/^p:/.test(k)) { const s = own.find(q => 'p:' + q.i === k), im = s && ready(s.d); if (im) place(cx, im, s, x, y, w, h, true); if (s) return; }
    if (/^x:/.test(k)) {                       // any character, e.g. an emoji: drawn, then dithered like a photo
      const c = charArt(k.slice(2), Math.round(w), Math.round(h)); cx.drawImage(c, Math.round(x - w / 2), Math.round(y - h / 2), w, h); return; }
    const p = symPath(k), sw = w / 32, sh = h / 32;
    cx.save(); cx.translate(x - w / 2, y - h / 2); cx.scale(sw, sh);
    if (halo) { cx.strokeStyle = '#fff'; cx.lineJoin = 'round'; cx.lineWidth = halo * 2 / Math.max(0.1, (sw + sh) / 2); cx.stroke(p); }
    cx.fill(p, (SYM[k] || '')[0] === 'e' ? 'evenodd' : 'nonzero'); cx.restore();
  }

  // Any line, open or closed, in any border style. Its middle runs along p.
  function strokeStyle(cx, p, closed, o){
    const t = o.t, z = o.z, g = o.g;
    cx.save(); cx.lineWidth = t; cx.lineJoin = 'miter'; cx.lineCap = 'butt';
    const line = () => { trace(cx, p, closed); cx.stroke(); };
    const R = runs(p, closed);
    const path = (fn, n0) => { cx.beginPath(); let first = true;       // fn(phase) -> how far off the line
      for (const r of R) { const n = Math.max(n0 || 1, Math.round(r.L / z)), steps = n * 12;
        for (let k = 0; k <= steps; k++) { const q = r.at(r.L * k / steps), v = fn(k / 12);
          const x = q.x - Math.sin(q.a) * v, y = q.y + Math.cos(q.a) * v; first ? cx.moveTo(x, y) : cx.lineTo(x, y); first = false; } }
      if (closed) cx.closePath(); cx.lineJoin = 'round'; cx.stroke(); };
    if (o.s === 'solid') line();
    else if (o.s === 'dash' || o.s === 'dot') {
      const on = o.s === 'dot' ? 0 : Math.max(t * 2, z * 0.7), off = o.s === 'dot' ? t * 2 + g * 0.6 : Math.max(4, g);
      if (o.s === 'dot') cx.lineCap = 'round';
      for (const r of R) {                     // whole dashes on every side
        const n = Math.max(1, Math.round((r.L + (on ? off : 0)) / (on + off))), k = on ? r.L / (n * on + (n - 1) * off) : 1;
        cx.setLineDash(on ? [on * k, off * k] : [0, r.L / n]); cx.beginPath();
        const st = Math.max(1, Math.ceil(r.L / 4)); for (let j = 0; j <= st; j++) { const q = r.at(r.L * j / st); j ? cx.lineTo(q.x, q.y) : cx.moveTo(q.x, q.y); }
        cx.stroke(); }
    }
    else if (o.s === 'wave') path(k => Math.sin(k * 2 * Math.PI) * z * 0.28);
    else if (o.s === 'zig') path(k => { const f = k % 1; return (f < 0.25 ? f * 4 : f < 0.75 ? 2 - f * 4 : f * 4 - 4) * z * 0.32; });
    else if (o.s === 'lace') { line(); if (closed) { trace(cx, p, true); cx.clip(); } for (const r of R) { const n = Math.max(1, Math.round(r.L / z)), s = r.L / n;
      for (let k = 0; k < n; k++) { const q = r.at((k + 0.5) * s); cx.beginPath(); cx.arc(q.x, q.y, s / 2, q.a, q.a + Math.PI); cx.stroke();
        cx.beginPath(); cx.arc(q.x - Math.sin(q.a) * s * 0.22, q.y + Math.cos(q.a) * s * 0.22, Math.max(1.5, s * 0.09), 0, 7); cx.fill(); } } }
    else if (o.s === 'sym') { const sharp = R.length > 1 || !closed; for (const r of R) { const n = Math.max(1, Math.round(r.L / (z + g)));
      for (let k = 0; k < n + (closed ? 0 : 1); k++) { const q = r.at(r.L * k / n); symbol(cx, o.sym, q.x, q.y, z, z); } } if (!sharp) return cx.restore(); }
    else if (o.s === 'film') { cx.lineWidth = z; line(); cx.fillStyle = '#fff'; const s = z * 0.44;
      for (const r of R) { const n = Math.max(1, Math.round(r.L / (z * 0.95))); for (let k = 0; k < n; k++) { const q = r.at(r.L * (k + 0.5) / n);
        cx.save(); cx.translate(q.x, q.y); cx.rotate(q.a); rrect(cx, -s * 0.42, -s * 0.55, s * 0.84, s * 1.1, 2); cx.fill(); cx.restore(); } } }
    else if (o.s === 'bulbs') { cx.lineWidth = z; line(); cx.fillStyle = '#fff'; for (const r of R) { const n = Math.max(1, Math.round(r.L / z));
      for (let k = 0; k < n; k++) { const q = r.at(r.L * (k + 0.5) / n); cx.beginPath(); cx.arc(q.x, q.y, z * 0.31, 0, 7); cx.fill(); } } }
    else if (o.s === 'check') { const c = z / 2; cx.fillStyle = '#000'; for (const r of R) { const n = Math.max(2, Math.round(r.L / c / 2) * 2), s = r.L / n;
      for (let k = 0; k < n; k++) { const q = r.at((k + 0.5) * s); cx.save(); cx.translate(q.x, q.y); cx.rotate(q.a); cx.fillRect(-s / 2, k % 2 ? 0 : -c, s, c); cx.restore(); } } }
    else if (o.s === 'rope') { for (const r of R) { const s0 = Math.max(6, z * 0.5), n = Math.max(1, Math.round(r.L / s0)); cx.lineWidth = Math.max(2, s0 * 0.55); cx.lineCap = 'round';
      for (let k = 0; k < n; k++) { const q = r.at(r.L * (k + 0.5) / n); cx.save(); cx.translate(q.x, q.y); cx.rotate(q.a); cx.beginPath(); cx.moveTo(-s0 * 0.35, z * 0.24); cx.bezierCurveTo(-s0 * 0.1, z * 0.1, s0 * 0.1, -z * 0.1, s0 * 0.35, -z * 0.24); cx.stroke(); cx.restore(); } } }
    cx.restore();
  }
  const rrect = (cx, x, y, w, h, r) => { r = Math.min(r, w / 2, h / 2); cx.beginPath(); cx.moveTo(x + r, y); cx.arcTo(x + w, y, x + w, y + h, r); cx.arcTo(x + w, y + h, x, y + h, r);
    cx.arcTo(x, y + h, x, y, r); cx.arcTo(x, y, x + w, y, r); cx.closePath(); };
  // How deep a border style is, so it can sit just inside the edge.
  const depth = b => ({ none: 0, solid: b.t, dash: b.t, dot: b.t, wave: b.z * 0.56 + b.t, zig: b.z * 0.64 + b.t, sym: b.z, film: b.z, bulbs: b.z, check: b.z, rope: b.z * 0.7, lace: b.t }[b.s] || 0);
  function border(cx, d, W, H){
    const b = d.border; if (b.s === 'none') return;
    if (b.s === 'double') { for (const i of [b.i + b.t / 2, b.i + b.t * 1.5 + Math.max(2, b.g)]) strokeStyle(cx, outline(d, W, H, i), true, { s: 'solid', t: b.t }); return; }
    strokeStyle(cx, outline(d, W, H, b.i + depth(b) / 2), true, b);
  }
  const inner = d => d.border.s === 'none' ? 0 : d.border.i + (d.border.s === 'double' ? d.border.t * 2 + d.border.g : d.border.s === 'lace' ? d.border.z / 2 + d.border.t : depth(d.border));

  function pattern(cx, d, W, H){
    const b = d.bg; if (b.p === 'none') return;
    const z = b.z, t = b.d; cx.save(); trace(cx, outline(d, W, H, Math.max(0, inner(d))), true); cx.clip(); cx.lineWidth = t;
    if (b.p === 'dots') for (let y = 0, r = 0; y < H + z; y += z / 2, r++) for (let x = r % 2 ? z / 2 : 0; x < W + z; x += z) { cx.beginPath(); cx.arc(x, y, t * 0.8 + 0.4, 0, 7); cx.fill(); }
    else if (b.p === 'lines') { cx.beginPath(); for (let x = -H; x < W; x += z) { cx.moveTo(x, H); cx.lineTo(x + H, 0); } cx.stroke(); }
    else if (b.p === 'grid') { for (let x = z / 2; x < W; x += z) cx.fillRect(Math.round(x), 0, t, H); for (let y = z / 2; y < H; y += z) cx.fillRect(0, Math.round(y), W, t); }
    else if (b.p === 'checks') { for (let y = 0, r = 0; y < H; y += z, r++) for (let x = r % 2 ? z : 0; x < W; x += 2 * z) tone(cx, x, y, z, z, t); }
    else if (b.p === 'waves') { for (let y = 0; y < H + z; y += z) { cx.beginPath(); for (let x = 0; x <= W; x += 4) { const v = y + Math.sin(x / z * Math.PI) * z * 0.25; x ? cx.lineTo(x, v) : cx.moveTo(x, v); } cx.stroke(); } }
    else if (b.p === 'rays') { const n = Math.max(6, Math.round(720 / z)), R = Math.hypot(W, H); cx.save(); cx.beginPath();
      for (let k = 0; k < n; k++) { const a = 2 * Math.PI * k / n, h = Math.PI / n / 2; cx.moveTo(W / 2, H / 2); cx.lineTo(W / 2 + R * Math.cos(a - h), H / 2 + R * Math.sin(a - h)); cx.lineTo(W / 2 + R * Math.cos(a + h), H / 2 + R * Math.sin(a + h)); cx.closePath(); }
      cx.clip(); tone(cx, 0, 0, W, H, t); cx.restore(); }
    else { let s = 7; const rnd = () => (s = (s * 16807) % 2147483647) / 2147483647;
      for (let y = z / 2, r = 0; y < H + z; y += z, r++) for (let x = r % 2 ? z : z / 2; x < W + z; x += z) {
        if (b.p === 'sym') { symbol(cx, b.sym, x, y, z * 0.35 + t * 2, z * 0.35 + t * 2); continue; }
        cx.save(); cx.translate(x + (rnd() - 0.5) * z * 0.7, y + (rnd() - 0.5) * z * 0.7); cx.rotate(rnd() * 6.3); const k = rnd() * 3 | 0;
        if (k === 0) cx.fillRect(-t * 1.6, -t * 0.8, t * 3.2, t * 1.6); else if (k === 1) { cx.beginPath(); cx.arc(0, 0, t, 0, 7); cx.fill(); } else { cx.lineWidth = Math.max(1.5, t * 0.7); cx.beginPath(); cx.arc(0, 0, t * 1.8, 0, 3); cx.stroke(); }
        cx.restore(); } }
    cx.restore();
  }
  // A grey the paper can show: evenly spaced dots, denser as t grows.
  const tones = {};
  function tone(cx, x, y, w, h, t){
    const q = Math.min(8, Math.max(1, Math.round(t))), k = q;
    if (!tones[k]) { const c = document.createElement('canvas'), n = q >= 6 ? 4 : 8; c.width = c.height = n; const g = c.getContext('2d'); g.fillStyle = '#000';
      if (q >= 6) { g.fillRect(0, 0, 2, 2); g.fillRect(2, 2, 2, 2); } else { const s = q >= 4 ? 3 : q >= 2 ? 2 : 1; g.fillRect(0, 0, s, s); g.fillRect(4, 4, s, s); } tones[k] = c; }
    cx.save(); cx.fillStyle = cx.createPattern(tones[k], 'repeat'); cx.fillRect(x, y, w, h); cx.restore();
  }

  // ---- Text ---------------------------------------------------------------
  const MON = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
  const nice = d => d.getDate() + ' ' + MON[d.getMonth()] + ' ' + d.getFullYear();
  const iso = d => d.getFullYear() + '-' + String(d.getMonth() + 1).padStart(2, '0') + '-' + String(d.getDate()).padStart(2, '0');
  // A date field holds 2027-01-31, or +30 for "30 days from today".
  function dateIso(v){ const m = /^\+(\d{1,4})$/.exec(v || ''); if (!m) return v || ''; const d = new Date(); d.setDate(d.getDate() + +m[1]); return iso(d); }
  function dateText(v){ const m = /^(\d{4})-(\d\d)-(\d\d)$/.exec(dateIso(v)); return m ? nice(new Date(+m[1], m[2] - 1, +m[3])) : v; }
  function valueOf(e, vals){
    let v = e.k && vals && typeof vals[e.i] === 'string' ? vals[e.i] : e.s;
    if (e.ft === 'date') v = dateText(v);
    return String(v == null ? '' : v).replace(/\{date\}/g, nice(new Date())).replace(/\{day\}/g, new Date().toLocaleDateString('en-AU', { weekday: 'long' }));
  }
  const mcx = document.createElement('canvas').getContext('2d');
  const fontOf = (e, z) => { const f = FONTS[e.f] || FONTS.clear; return (e.it ? 'italic ' : '') + (e.b ? '700 ' : '400 ') + z + 'px ' + f[1]; };
  const LH = 1.2, BASE = 0.92;
  function layText(e, v, z){
    z = z || e.z; const ls = e.ls * z / e.z, box = e.tick ? z * 0.78 : 0, ind = e.tick ? box + z * 0.4 : 0;
    const width = s => mcx.measureText(s).width + ls * Math.max(0, [...s].length - 1);
    mcx.font = fontOf(e, z);
    const pre = e.pre ? e.pre + ' ' : '', blank = e.k && !v.trim() && e.e === 'line';
    if (e.k && !v.trim() && e.e === 'hide') return { z, ls, lines: [], h: 0, w: 0, ind, box };
    if (e.cv) { const s = (pre + v).replace(/\s+/g, ' ').trim(), a = Math.abs(e.cv) / 100 * 1.7 * Math.PI; let T = width(s), R = T / a;
      const span = () => (a < Math.PI ? 2 * (R + z * 0.8) * Math.sin(a / 2) : 2 * (R + z * 0.8));
      if (span() > e.w && z > 10) return layText(e, v, Math.max(10, z * e.w / span() * 0.995));
      return { z, ls, curve: { s, a: a * Math.sign(e.cv), R, T }, lines: [], h: Math.ceil(R * (1 - Math.cos(Math.min(Math.PI, a / 2))) + z * LH), w: e.w, ind, box }; }
    const room = e.w - ind, lines = [];
    if (e.fit) { const longest = Math.max(...(pre + v).split('\n').map(width), 1); if (longest > room && z > 10) return layText(Object.assign({}, e, { fit: 0, w: 1e5, _w: e.w }), v, Math.max(10, Math.floor(z * room / longest))); }
    (pre + v).split('\n').forEach((para, pi) => {
      let line = '', first = true; const push = t => { lines.push({ t, first }); first = false; };
      for (const w of para.split(' ')) { const t = line ? line + ' ' + w : w;
        if (width(t) <= room || !line) { line = t; } else { push(line); line = w; }
        while (width(line) > room && [...line].length > 1) { let c = [...line], n = c.length - 1; while (n > 1 && width(c.slice(0, n).join('')) > room) n--; push(c.slice(0, n).join('')); line = c.slice(n).join(''); } }
      push(line);
    });
    const W = e._w || e.w;
    for (const l of lines) { l.w = width(l.t); l.x = ind + (e.al === 'center' ? (W - ind - l.w) / 2 : e.al === 'right' ? W - ind - l.w : 0); }
    if (blank) { const l = lines[lines.length - 1]; l.x = ind; l.rule = l.w + (pre ? z * 0.2 : 0); }
    return { z, ls, lines, h: Math.ceil(lines.length * z * LH), w: W, ind, box };
  }
  function drawText(cx, e, L, halo){
    const z = L.z, rows = L.lines; if (!L.curve && !rows.length) return;
    cx.font = fontOf(e, z); cx.textBaseline = 'alphabetic'; cx.lineJoin = 'round'; cx.textAlign = 'left';
    const put = (s, x, y) => { const go = f => { if (!L.ls) return f(s, x, y); let q = x; for (const c of s) { f(c, q, y); q += cx.measureText(c).width + L.ls; } };
      if (halo) { cx.strokeStyle = '#fff'; cx.lineWidth = halo * 2; go((a, b, c) => cx.strokeText(a, b, c)); }
      go((a, b, c) => cx.fillText(a, b, c)); };
    if (e.lb !== 'none') { cx.fillStyle = e.lb === 'white' ? '#fff' : '#000'; cx.fillRect(-6, -4, e.w + 12, L.h + 8); }
    cx.fillStyle = e.lb === 'black' ? '#fff' : '#000'; if (e.lb !== 'none') halo = 0;
    if (L.curve) { const c = L.curve, up = c.a > 0, R = c.R; let q = -c.T / 2;
      for (const pass of halo ? [1, 0] : [0]) { q = -c.T / 2; for (const ch of c.s) { const w = cx.measureText(ch).width, a = (q + w / 2) / R; cx.save();
        if (up) { cx.translate(e.w / 2 + R * Math.sin(a), z * BASE + R - R * Math.cos(a)); cx.rotate(a); }
        else { cx.translate(e.w / 2 + R * Math.sin(a), L.h - z * (LH - BASE) - R + R * Math.cos(a)); cx.rotate(-a); }
        if (pass) { cx.strokeStyle = '#fff'; cx.lineWidth = halo * 2; cx.strokeText(ch, -w / 2, 0); } else cx.fillText(ch, -w / 2, 0);
        cx.restore(); q += w + L.ls; } } return; }
    rows.forEach((l, k) => { const y = k * z * LH + z * BASE;
      if (l.t) put(l.t, l.x, y);
      if (e.u && l.w) cx.fillRect(l.x, y + z * 0.1, l.w, Math.max(2, z * 0.06));
      if (l.rule != null) cx.fillRect(l.x + l.rule, y + z * 0.06, Math.max(0, e.w - l.x - l.rule), 2);
      if (e.tick && l.first && (l.t.trim() || l.rule != null)) { const s = L.box, t = Math.max(2, z * 0.08), x = Math.max(0, l.x - L.ind); if (halo) { cx.fillStyle = '#fff'; cx.fillRect(x - 4, y - s - 2, s + 8, s + 8); }
        cx.fillStyle = '#000'; cx.lineWidth = t; cx.strokeStyle = e.lb === 'black' ? '#fff' : '#000'; cx.strokeRect(x + t / 2, y - s * 0.94 + t / 2, s - t, s - t); cx.fillStyle = e.lb === 'black' ? '#fff' : '#000'; } });
  }

  // ---- Pictures -----------------------------------------------------------
  const imgs = new Map();                      // data: URL or "qr:" text -> image
  function loadImg(key, src){
    if (!imgs.has(key)) imgs.set(key, new Promise(res => { const im = new Image(); im.onload = () => { imgs.set(key, im); res(im); }; im.onerror = () => { imgs.set(key, null); res(null); }; im.src = src; }));
    return imgs.get(key);
  }
  const ready = k => { const i = imgs.get(k); return i && !(i instanceof Promise) ? i : null; };
  const charCache = {};
  function charArt(ch, w, h){
    const k = ch + '|' + w + '|' + h; if (charCache[k]) return charCache[k];
    const c = document.createElement('canvas'); c.width = Math.max(8, w); c.height = Math.max(8, h); const g = c.getContext('2d', { willReadFrequently: true });
    const z = 100; g.font = z + 'px "Apple Color Emoji", "Segoe UI Emoji", "Noto Color Emoji", ' + SANS; const m = g.measureText(ch), l = m.actualBoundingBoxLeft || 0, r = m.actualBoundingBoxRight || z, a = m.actualBoundingBoxAscent || z * 0.8, b = m.actualBoundingBoxDescent || 0;
    g.save(); g.scale(c.width / Math.max(1, l + r), c.height / Math.max(1, a + b)); g.fillText(ch, l, a); g.restore(); look(g, c.width, c.height, 'photo', 0, 0, c.width);
    return charCache[k] = c;
  }
  // ---- Picture looks --------------------------------------------------------
  // A picture is turned, cut out and only then made black and white, at its
  // final size: a dithered picture must never be scaled or turned.
  //   m   the look        br, co  brightness and contrast (-100..100)
  //   cut its outline: x, y, x, y ... in thousandths of the picture
  //   ed  what runs along the cut edge
  const LOOKS = { photo: 'Photo', clean: 'Clean photo', ink: 'Stamp', comic: 'Comic', dots: 'Newsprint', lines: 'Engraved', sketch: 'Pencil', line: 'Drawing' };
  const EDGES = { none: 'Nothing', black: 'Black line', white: 'White edge', sticker: 'Sticker' };
  // Average over a square, counting only what is inside the cut-out.
  function blur(v, a, w, h, r){
    r = Math.max(1, Math.round(r)); const n = w * h, W = w + 1, S = new Float64Array(W * (h + 1)), A = new Float64Array(W * (h + 1)), o = new Float32Array(n);
    for (let y = 0; y < h; y++) { let s = 0, c = 0; for (let x = 0; x < w; x++) { const i = y * w + x; if (a[i]) { s += v[i]; c++; } S[(y + 1) * W + x + 1] = S[y * W + x + 1] + s; A[(y + 1) * W + x + 1] = A[y * W + x + 1] + c; } }
    for (let y = 0; y < h; y++) { const y0 = Math.max(0, y - r) * W, y1 = Math.min(h, y + r + 1) * W; for (let x = 0; x < w; x++) { const x0 = Math.max(0, x - r), x1 = Math.min(w, x + r + 1), c = A[y1 + x1] - A[y0 + x1] - A[y1 + x0] + A[y0 + x0]; o[y * w + x] = c ? (S[y1 + x1] - S[y0 + x1] - S[y1 + x0] + S[y0 + x0]) / c : 255; } }
    return o;
  }
  function look(g, w, h, m, br, co, size){
    const im = g.getImageData(0, 0, w, h), p = im.data, n = w * h; let v = new Float32Array(n); const a = new Uint8Array(n), out = new Uint8Array(n);
    const gm = ((window.PRINTER && window.PRINTER.image && window.PRINTER.image.gamma) || 60) / 100, c = Math.pow(2, (co || 0) / 50), lim = q => q < 0 ? 0 : q > 255 ? 255 : q;
    for (let i = 0; i < n; i++) { const o = i * 4; a[i] = p[o + 3] > 127 ? 1 : 0; v[i] = 0.299 * p[o] + 0.587 * p[o + 1] + 0.114 * p[o + 2]; }
    if (m !== 'photo' && m !== 'line') {                       // the full range from black to white, whatever the light was
      const H = new Uint32Array(256); let t = 0, lo = 0, hi = 255; for (let i = 0; i < n; i++) if (a[i]) { H[v[i] | 0]++; t++; }
      for (let s = 0; lo < 255 && (s += H[lo]) < t * 0.015; lo++); for (let s = 0; hi > 0 && (s += H[hi]) < t * 0.03; hi--); const k = 255 / Math.max(30, hi - lo); for (let i = 0; i < n; i++) v[i] = lim((v[i] - lo) * k); }
    for (let i = 0; i < n; i++) v[i] = lim((v[i] - 128) * c + 128 + br);
    // Lifts the features out of the broad light and shade.
    const crisp = (l0, f0) => { const s = blur(v, a, w, h, size / 280), l = blur(s, a, w, h, size / 9), f = blur(s, a, w, h, size / 45); return s.map((q, i) => lim(q + l0 * (q - l[i]) + f0 * (q - f[i]))); };
    const err = m === 'photo' || m === 'clean' || m === 'sketch';
    if (m === 'photo') for (let i = 0; i < n; i++) v[i] = 255 * Math.pow(v[i] / 255, gm);
    else if (m === 'clean') { const s = blur(v, a, w, h, size / 280), l = blur(s, a, w, h, size / 9), f = blur(s, a, w, h, size / 70); for (let i = 0; i < n; i++) v[i] = 255 * Math.pow(lim(s[i] + 0.45 * (s[i] - l[i]) + 0.9 * (s[i] - f[i])) / 255, 0.62); }
    else if (m === 'ink') { const s = blur(blur(v, a, w, h, size / 220), a, w, h, size / 220), l = blur(s, a, w, h, size / 7); for (let i = 0; i < n; i++) out[i] = s[i] < 0.62 * l[i] + 0.38 * 112 - 8 ? 1 : 0; }
    else if (m === 'dots') { const s = crisp(0.6, 1.4), q = Math.PI * 2 / 6; for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = y * w + x; out[i] = Math.pow(s[i] / 255, 0.7) < 0.5 + 0.25 * (Math.cos((x + y) * q * 0.7071) + Math.cos((x - y) * q * 0.7071)) ? 1 : 0; } }
    else if (m === 'lines') { const s = crisp(0.7, 1.6); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = y * w + x, f = (y + 3 * Math.sin(x / 22) + (255 - s[i]) / 60) / 5, t = Math.abs((f - Math.floor(f)) * 2 - 1); out[i] = v[i] < 250 && 0.04 + 0.92 * Math.pow(s[i] / 255, 0.75) < t ? 1 : 0; } }
    else if (m === 'sketch') { const s = blur(v, a, w, h, size / 300), l = blur(blur(s, a, w, h, size / 40), a, w, h, size / 40); for (let i = 0; i < n; i++) v[i] = lim(255 * Math.pow(Math.min(1, (s[i] + 6) / (l[i] + 6)), 3.2) - Math.max(0, 70 - s[i]) * 1.6); }
    else if (m === 'comic') { const s = blur(blur(v, a, w, h, size / 200), a, w, h, size / 200), l = blur(s, a, w, h, size / 28); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = y * w + x, q = s[i]; out[i] = q < 62 || q < l[i] * 0.84 - 4 ? 1 : q < 138 && (x + y) % 6 < (q < 100 ? 4 : 3) && ((x - y) % 6 + 6) % 6 < (q < 100 ? 4 : 3) ? 1 : 0; } }
    else for (let i = 0; i < n; i++) out[i] = v[i] < 128 ? 1 : 0;
    if (err) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = y * w + x; if (!a[i]) continue; const k = v[i] < 128, e = (v[i] - (k ? 0 : 255)) / 8; out[i] = k ? 1 : 0;      // Atkinson, as the photo card
      if (x + 1 < w) v[i + 1] += e; if (x + 2 < w) v[i + 2] += e; if (y + 1 < h) { if (x) v[i + w - 1] += e; v[i + w] += e; if (x + 1 < w) v[i + w + 1] += e; } if (y + 2 < h) v[i + 2 * w] += e; }
    for (let i = 0; i < n; i++) { const o = i * 4; p[o] = p[o + 1] = p[o + 2] = out[i] ? 0 : 255; p[o + 3] = a[i] ? 255 : 0; }
    g.putImageData(im, 0, 0);
  }
  const arts = new Map();
  // The finished picture for a w x h frame turned by r, ready to be placed.
  function art(im, s, w, h, r, fit){
    const key = [w, h, r, fit, s.m, s.br, s.co, s.ed, (s.cut || []).join(), s.d.length, s.d.slice(-60)].join('|'); let o = arts.get(key); if (o) return o;
    const f = (fit ? Math.min : Math.max)(w / im.width, h / im.height), iw = im.width * f, ih = im.height * f, ed = s.ed || 'none', big = Math.min(w, h), lw = ed === 'none' ? 0 : Math.max(2, big / (ed === 'white' ? 22 : 55)), pad = Math.ceil(ed === 'sticker' ? big / 14 + lw : lw) + 1;
    const a = r * Math.PI / 180, c = Math.abs(Math.cos(a)), t = Math.abs(Math.sin(a)), W = Math.max(1, Math.round(w * c + h * t)) + pad * 2, H = Math.max(1, Math.round(w * t + h * c)) + pad * 2, q = document.createElement('canvas'); q.width = W; q.height = H;
    const g = q.getContext('2d', { willReadFrequently: true }), turn = () => { g.translate(W / 2, H / 2); g.rotate(a); };
    const shape = () => { g.beginPath(); if (s.cut && s.cut.length > 5) { for (let i = 0; i + 1 < s.cut.length; i += 2) g.lineTo(s.cut[i] / 1000 * iw - iw / 2, s.cut[i + 1] / 1000 * ih - ih / 2); g.closePath(); } else g.rect(-Math.min(w, iw) / 2, -Math.min(h, ih) / 2, Math.min(w, iw), Math.min(h, ih)); };
    g.save(); turn(); shape(); g.clip(); g.imageSmoothingQuality = 'high'; g.drawImage(im, -iw / 2, -ih / 2, iw, ih); g.restore();
    look(g, W, H, s.m, s.br || 0, s.co || 0, Math.max(40, Math.min(iw, ih)));
    if (lw) { g.save(); turn(); g.lineJoin = 'round'; if (ed === 'sticker') { g.globalCompositeOperation = 'destination-over'; g.strokeStyle = '#fff'; g.lineWidth = big / 7; shape(); g.stroke(); g.strokeStyle = '#000'; g.lineWidth = big / 7 + lw * 2; shape(); g.stroke(); }
      else { g.strokeStyle = ed === 'white' ? '#fff' : '#000'; g.lineWidth = lw * (ed === 'white' ? 2 : 1); shape(); g.stroke(); } g.restore(); }
    if (arts.size > 60) arts.delete(arts.keys().next().value); o = q; arts.set(key, o); return o;
  }
  // Places it on whole dots, whatever turn and scale the canvas is at.
  function place(cx, im, s, x, y, w, h, fit){
    const t = cx.getTransform(), k = Math.hypot(t.a, t.b), r = Math.round(Math.atan2(t.b, t.a) * 1800 / Math.PI) / 10, q = art(im, s, Math.max(4, Math.round(w * k)), Math.max(4, Math.round(h * k)), r, fit), px = t.a * x + t.c * y + t.e, py = t.b * x + t.d * y + t.f;
    cx.save(); cx.setTransform(1, 0, 0, 1, 0, 0); cx.imageSmoothingEnabled = false; cx.drawImage(q, Math.round(px - q.width / 2), Math.round(py - q.height / 2)); cx.restore();
  }

  // ---- Fonts and pictures a design needs, fetched before drawing ----------
  const fonts = {}, asset = n => '/api/templates/file?n=' + n + '&v=' + (window.DZ_VER || '');
  async function loadFont(f){
    for (const [file, wt] of (FONTS[f] || FONTS.clear)[2]) { if (!fonts[file]) fonts[file] = (async () => { const r = await fetch(asset(file + '.woff2')); if (!r.ok) throw new Error('font');
        const fam = (FONTS[f][1].match(/"([^"]+)"/) || [])[1], ff = new FontFace(fam, await r.arrayBuffer(), { weight: wt }); await ff.load(); document.fonts.add(ff); })().catch(() => { fonts[file] = null; });
      await fonts[file]; }
  }
  async function prepare(d, vals){
    const jobs = [];
    for (const f of new Set(d.els.filter(e => e.t === 'text').map(e => e.f))) jobs.push(loadFont(f));
    for (const q of d.imgs || []) jobs.push(loadImg(q.d, q.d));
    for (const e of d.els) { if (e.t === 'pic') { const s = picOf(e, vals).d; if (s) jobs.push(loadImg(s, s)); }
      if (e.t === 'qr') { const s = valueOf(e, vals); if (s.trim()) jobs.push(loadImg('qr:' + s, window.qrSrc(s))); } }
    await Promise.all(jobs);
  }
  // A picture chosen while filling in travels as text: the data: URL, a bar,
  // then its look.
  const packPic = s => s.d + '|' + JSON.stringify({ m: s.m, br: s.br, co: s.co, ed: s.ed, cut: s.cut });
  function picOf(e, vals){ const v = e.k && vals && vals[e.i]; if (!/^data:image\//.test(v || '')) return e; const i = v.indexOf('|'); let l = {}; try { if (i > 0) l = JSON.parse(v.slice(i + 1)); } catch (x) {} return Object.assign({}, e, pic(Object.assign({}, l, { d: i > 0 ? v.slice(0, i) : v }))); }

  // ---- Layout: filled-in text may be longer than the example ---------------
  // Lengthening strips push everything below down (and stretch a box around
  // it); a fixed coupon keeps its size and shrinks that text to fit.
  function arrange(d, vals){
    const els = d.els.map(e => Object.assign({}, e)), T = {};
    for (const e of els) if (e.t === 'text') {
      const base = layText(e, valueOf(e, null)).h || layText(e, 'X').h; let L = layText(e, valueOf(e, vals));
      if (vals && e.k && !e.r) { const more = L.h - base;
        if (d.auto && more) { const y0 = e.y + base - 4; for (const o of els) { if (o === e) continue; if (o.y >= y0) o.y += more; else if ((o.t === 'box' || o.t === 'tear') && o.y <= e.y && o.y + o.h >= y0) o.h += more; } }
        else if (more > 0) { let z = L.z; while (L.h > base && z > 12) { z -= 1; L = layText(Object.assign({}, e, { cv: e.cv }), valueOf(e, vals), z); } } }
      e.h = Math.max(L.h, d.auto && L.h < base ? L.h : 0) || base; T[e.i] = L;
    }
    let h = d.h;
    if (d.auto) { h = 0; for (const e of els) { const b = bounds(e); h = Math.max(h, b.y1); } h = Math.max(80, Math.ceil(h + inner(d) + 16)); }
    return { els, T, h };
  }
  function bounds(e){ const a = (e.r || 0) * Math.PI / 180, c = Math.abs(Math.cos(a)), s = Math.abs(Math.sin(a)), w = e.w * c + e.h * s, h = e.w * s + e.h * c, x = e.x + e.w / 2, y = e.y + e.h / 2;
    return { x0: x - w / 2, x1: x + w / 2, y0: y - h / 2, y1: y + h / 2 }; }

  function drawEl(cx, d, e, L, vals, W, H, k){
    const halo = d.bg.p !== 'none' && d.bg.halo ? 9 : 0;
    if (e.t === 'pic') { const s = picOf(e, vals), im = ready(s.d);
      cx.save(); cx.translate(e.x + e.w / 2, e.y + e.h / 2); cx.rotate(e.r * Math.PI / 180); if (im) { place(cx, im, s, 0, 0, e.w, e.h, s.cut.length > 5); cx.restore(); return; } cx.lineWidth = 2; cx.setLineDash([8, 6]); cx.strokeRect(-e.w / 2, -e.h / 2, e.w, e.h); cx.restore(); return; }
    if (e.t === 'tear') return drawTear(cx, d, e, W, H);
    cx.save(); cx.fillStyle = cx.strokeStyle = '#000'; cx.translate(e.x + e.w / 2, e.y + e.h / 2); cx.rotate((e.r || 0) * Math.PI / 180); cx.translate(-e.w / 2, -e.h / 2);
    if (e.t === 'text') drawText(cx, e, L, halo);
    else if (e.t === 'sym') symbol(cx, e.s, e.w / 2, e.h / 2, e.w, e.h, halo);
    else if (e.t === 'line') { const o = { s: e.st, t: e.th, z: e.zz, g: e.g, sym: e.sym }, m = e.h / 2;
      if (e.st === 'double') { for (const q of [-1, 1]) strokeStyle(cx, [[0, m + q * (e.th + e.g) / 2], [e.w, m + q * (e.th + e.g) / 2]], false, { s: 'solid', t: e.th }); }
      else { const p = e.st === 'sym' ? e.zz / 2 : 0; strokeStyle(cx, [[p, m], [e.w - p, m]], false, o); } }
    else if (e.t === 'box') { const sh = { shape: e.sh === 'oval' ? 'oval' : 'rect', corner: e.sh === 'round' ? 'round' : 'square', cr: 20 };
      if (e.f !== 'none') { trace(cx, outline(sh, e.w, e.h, 0), true); if (e.f === 'grey') { cx.fillStyle = '#fff'; cx.fill(); cx.save(); cx.clip(); tone(cx, 0, 0, e.w, e.h, 3); cx.restore(); } else { cx.fillStyle = e.f === 'white' ? '#fff' : '#000'; cx.fill(); } cx.fillStyle = '#000'; }
      border(cx, Object.assign(sh, { border: { s: e.st, t: e.th, z: e.zz, g: e.g, i: 0, sym: e.sym } }), e.w, e.h); }
    else if (e.t === 'write') for (let q = 1; q <= e.n; q++) cx.fillRect(0, Math.round(e.h * q / e.n - e.th), e.w, e.th);
    else if (e.t === 'qr') { const im = ready('qr:' + valueOf(e, vals)); if (im) { cx.fillStyle = '#fff'; cx.fillRect(0, 0, e.w, e.w); cx.imageSmoothingEnabled = false; cx.drawImage(im, 0, 0, e.w, e.h); } else { cx.lineWidth = 2; cx.strokeRect(1, 1, e.w - 2, e.h - 2); } }
    cx.restore();
  }
  // A tear-off section: perforations along each side that isn't the coupon's
  // own edge, ending in a small bite where they meet it.
  function drawTear(cx, d, e, W, H){
    const near = 6, x0 = Math.max(0, e.x), y0 = Math.max(0, e.y), x1 = Math.min(W, e.x + e.w), y1 = Math.min(H, e.y + e.h);
    const E = { l: x0 <= near, r: x1 >= W - near, t: y0 <= near, b: y1 >= H - near }, L = E.l ? 0 : x0, R = E.r ? W : x1, T = E.t ? 0 : y0, B = E.b ? H : y1;
    const segs = []; if (!E.l) segs.push([L, T, L, B]); if (!E.r) segs.push([R, T, R, B]); if (!E.t) segs.push([L, T, R, T]); if (!E.b) segs.push([L, B, R, B]);
    cx.save(); cx.fillStyle = cx.strokeStyle = '#000';
    const nr = 13, b = d.border.s === 'none' ? 0 : Math.min(6, d.border.t);
    for (const s of segs) { const v = s[0] === s[2], len = v ? s[3] - s[1] : s[2] - s[0]; if (len < 8) continue;
      const a0 = v ? E.t : E.l, a1 = v ? E.b : E.r, pad = e.nt ? nr + 5 : 2, in0 = inner(d);
      const c = [a0 ? Math.max(pad, in0 + 3) : 0, a1 ? len - Math.max(pad, in0 + 3) : len];
      const p = v ? [[s[0], s[1] + c[0]], [s[0], s[1] + c[1]]] : [[s[0] + c[0], s[1]], [s[0] + c[1], s[1]]];
      cx.save(); cx.strokeStyle = '#fff'; cx.lineWidth = e.th + 10; cx.beginPath(); cx.moveTo(p[0][0], p[0][1]); cx.lineTo(p[1][0], p[1][1]); if (d.bg.p !== 'none') cx.stroke(); cx.restore();
      strokeStyle(cx, p, false, { s: e.st, t: e.th, z: 18, g: 10 });
      if (e.nt) for (const [on, q] of [[a0, 0], [a1, 1]]) if (on) { const x = v ? s[0] : (q ? s[2] : s[0]), y = v ? (q ? s[3] : s[1]) : s[1]; cx.fillStyle = '#fff'; cx.beginPath(); cx.arc(x, y, Math.max(nr, in0 + 2), 0, 7); cx.fill();
        if (b) { cx.lineWidth = b; cx.beginPath(); cx.arc(x, y, Math.max(nr, in0 + 2) + b / 2, 0, 7); cx.stroke(); } cx.fillStyle = '#000'; }
      if (e.sc) { const z = 30, x = v ? s[0] : p[0][0] + 28, y = v ? p[0][1] + 28 : s[1]; cx.save(); cx.translate(x, y); cx.rotate(v ? Math.PI / 2 : 0); cx.fillStyle = '#fff'; cx.fillRect(-z / 2 - 2, -z / 2, z + 4, z); cx.fillStyle = '#000'; cx.rotate(-Math.PI / 2); symbol(cx, 'scissors', 0, 0, z, z); cx.restore(); } }
    cx.restore();
  }

  // The design at scale k (1 = as designed). Returns the canvas and layout.
  function render(d, vals, k){
    own = d.imgs || []; k = k || 1; const A = arrange(d, vals), W = d.w, H = A.h, c = document.createElement('canvas');
    c.width = Math.max(1, Math.round(W * k)); c.height = Math.max(1, Math.round(H * k));
    const cx = c.getContext('2d', { willReadFrequently: true }); cx.fillStyle = '#fff'; cx.fillRect(0, 0, c.width, c.height); cx.scale(k, k); cx.fillStyle = cx.strokeStyle = '#000';
    pattern(cx, d, W, H); border(cx, d, W, H);
    for (const e of A.els) drawEl(cx, d, e, A.T[e.i], vals, W, H, k);
    if (d.cut) { strokeStyle(cx, outline(d, W, H, 1.5), true, { s: 'dash', t: 2, z: 16, g: 8 }); cx.fillStyle = '#fff'; cx.fillRect(d.shape === 'rect' ? 44 : W / 2 - 16, 0, 34, 14); cx.fillStyle = '#000'; cx.save(); cx.translate(d.shape === 'rect' ? 61 : W / 2, 14); cx.rotate(Math.PI / 2 * 0); symbol(cx, 'scissors', 0, 0, 26, 26); cx.restore(); }
    return { canvas: c, w: W, h: H, els: A.els, T: A.T, k };
  }

  // Turned and centred for the paper, as packed 1-bit rows.
  // How much bigger or smaller than drawn it prints. Turned to fill the paper,
  // its height becomes the paper's width, up to 40 cm long.
  function scaleOf(d, vals, paper){ const across = d.side ? arrange(d, vals).h : d.w; return d.side && d.fill ? Math.min(paper / across, 3200 / d.w) : Math.min(1, paper / across); }
  // "No gaps": the row to cut after, so 1.5 to 3.5 mm stays above the print.
  // The paper stops there for a moment, so take the row with the least ink.
  function trimRow(r, gap){ const rb = r.width / 8; let best = 0, least = 1e9; for (let y = gap - 28; y <= gap - 12; y++) { if (y < 8 || y + 40 > r.rows) continue; let n = Math.abs(y - gap + 16) / 100; for (const q of [y - 1, y]) for (let i = q * rb; i < (q + 1) * rb; i++) { let v = r.data[i]; while (v) { n += v & 1; v >>= 1; } } if (n < least) { least = n; best = y; } } return best; }
  function print(d, vals, paper){
    const k = scaleOf(d, vals, paper), r = render(d, vals, k), s = r.canvas;
    const w = d.side ? s.height : s.width, h = d.side ? s.width : s.height, c = document.createElement('canvas'); c.width = paper; c.height = h;
    const cx = c.getContext('2d', { willReadFrequently: true }), x0 = Math.floor((paper - w) / 2); cx.fillStyle = '#fff'; cx.fillRect(0, 0, paper, h); cx.imageSmoothingEnabled = false;
    if (d.side) { cx.translate(x0 + w, 0); cx.rotate(Math.PI / 2); cx.drawImage(s, 0, 0); } else cx.drawImage(s, x0, 0);
    const p = cx.getImageData(0, 0, paper, h).data, rb = paper / 8, data = new Uint8Array(rb * h);
    for (let y = 0; y < h; y++) for (let x = 0; x < paper; x++) { const o = (y * paper + x) * 4; if (0.299 * p[o] + 0.587 * p[o + 1] + 0.114 * p[o + 2] < 150) data[y * rb + (x >> 3)] |= 0x80 >> (x & 7); }
    return { canvas: c, rows: h, width: paper, data, whole: true };
  }
  return { LOOKS, EDGES, art, ready, loadImg, packPic, picOf, use: d => { own = d.imgs || []; }, MM, FONTS, SYM, BORDERS, PATTERNS, SHAPES, CORNERS, NEW, clean, render, print, scaleOf, trimRow, prepare, loadFont, arrange, bounds, inner, valueOf, dateIso, symbol };
})();
