// WebUIImage.h — Sections 9, 12, 13.
//
// The whole image pipeline runs in the browser: decode, orient, rotate,
// resize, grayscale, brightness, gamma, Atkinson dither and
// bit-packing.
// The ESP32 receives a finished 1-bit raster and relays it to the printer.
//
// This is not a workaround for the WROOM-32's lack of PSRAM so much as the
// better design: the browser has a real CPU, a real image decoder and a
// canvas, so the preview is exactly what the printer will produce.
//
// GAMMA DEFAULT IS 0.60, MEASURED ON PAPER.
// An earlier guess of 1.25 was wrong. It assumed the printhead was losing
// isolated dots; side-by-side prints at 0.6, 1.0, 1.25 and 1.5 showed the
// opposite problem. With this printer's density set to Dark, each dot
// bleeds past its cell, so midtones fill in and anything above 1.0 prints
// as mud. A gamma below 1 lifts midtones to compensate.
//
// Gamma, contrast and threshold come with the printer status (its saved
// defaults); only Brightness is a dial on the page.

#pragma once
#include <Arduino.h>

static const char WEB_UI_IMAGE[] PROGMEM = R"HTML(
<div class="card lv3">
  <label>Photos</label>
  <div class="drop" id="drop">Drop photos, paste, or tap to choose
    <input type="file" id="ifile" accept="image/*" multiple style="display:none">
  </div>
  <!-- v0.26: straight to the camera on phones (iPhone and Android) -->
  <input type="file" id="icam" accept="image/*" capture="environment" style="display:none">
  <button class="ghost" id="icamb" style="display:none;width:100%;margin-top:8px">Take photo</button>
  <div class="row" id="inav" style="display:none;margin-top:8px;align-items:center">
    <button class="ghost" id="iprev" style="flex:0 0 auto;padding:6px 12px">&lsaquo;</button>
    <span class="meta" id="iname" style="flex:1 1 auto;text-align:center;margin:0"></span>
    <button class="ghost" id="inext" style="flex:0 0 auto;padding:6px 12px">&rsaquo;</button>
    <button class="ghost" id="idrop" style="flex:0 0 auto;padding:6px 10px;font-size:12px">Remove</button>
  </div>

  <div id="pvwrap"><canvas id="preview"></canvas></div>
  <div class="meta lv4" id="ipv"></div>
  <div class="meta lv4" id="icov"></div>

  <div class="row">
    <div style="flex:1 1 110px">
      <label for="iwidth">Width</label>
      <select id="iwidth">
        <option value="1">Full</option><option value="0.75">75%</option>
        <option value="0.5">50%</option><option value="0.25">25%</option>
      </select>
    </div>
    <div style="flex:1 1 130px">
      <label for="imode">Type</label>
      <select id="imode"><option value="photo">Photo</option>
        <option value="text">Text &amp; drawings</option></select>
    </div>
    <div style="flex:1 1 100px">
      <label for="irot">Rotate</label>
      <select id="irot"><option value="0">0&deg;</option><option value="90">90&deg;</option>
        <option value="180">180&deg;</option><option value="270">270&deg;</option></select>
    </div>
  </div>

  <div class="sliders lv4">
    <label for="ibright">Brightness <span id="vbright">0</span></label>
    <input type="range" id="ibright" min="-100" max="100" value="0">
  </div>
  <div class="meta lv4">Brightness applies to every photo in the list.</div>

  <div class="row" style="margin-top:12px">
    <label style="flex:0 0 auto;margin:0;text-transform:none;letter-spacing:0;
                  display:flex;align-items:center;gap:6px;color:var(--ink);font-size:13px">
      <input type="checkbox" id="icut" checked style="width:auto"> Cut after each
    </label>
  </div>
  <!-- v0.27.0-s6: offered after "too long for the printer"; the unit itself
       holds the whole photo or refuses, so trying is safe. One print only. -->
  <div class="row" id="iforceRow" style="margin-top:8px;display:none">
    <label style="flex:0 0 auto;margin:0;text-transform:none;letter-spacing:0;
                  display:flex;align-items:center;gap:6px;color:var(--ink);font-size:13px">
      <input type="checkbox" id="iforce" style="width:auto"> Try anyway (the printer decides; may wait a minute)
    </label>
  </div>

  <div class="row" style="margin-top:12px">
    <button id="iprint" disabled>Print photo</button>
    <button class="ghost" id="icrop" style="flex:0 0 auto;display:none">Crop</button>
    <button class="ghost" id="iflip" style="flex:0 0 auto;display:none" title="Mirror left to right (selfies)">Flip</button>
    <button class="ghost" id="iocr" style="flex:0 0 auto;display:none">Extract text</button>
    <button class="ghost" id="ireset" style="flex:0 0 auto">Reset</button>
  </div>
  <div class="meta" id="iprog"></div>
</div>

<script>
(() => {
  // Pictures are kept at most KEEP_W pixels wide and KEEP_MP megapixels.
  // Width, not the long side: a tall receipt shrunk by its height lost all
  // its small print (3950 px tall became 175 px wide). 1200 is twice the
  // printer's 576 dots; 8 MP keeps a list of photos within a phone's memory.
  const KEEP_W = 1200, KEEP_MP = 8e6;

  const DEFAULTS = { gamma: 60, threshold: 128, brightness: 0, contrast: 0 };

  const POPCOUNT = new Uint8Array(256);
  for(let i = 0; i < 256; i++) POPCOUNT[i] = (i & 1) + POPCOUNT[i >> 1];
  function coverageOf(buf){
    if(!buf.length) return 0;
    let set = 0;
    for(let i = 0; i < buf.length; i++) set += POPCOUNT[buf[i]];
    return Math.round(set * 100 / (buf.length * 8));
  }

  // The firmware's fixed pacing table (PrintQueue.cpp), for the estimate
  // shown under the preview. The firmware decides the real rest.
  const PACE = [[30,1100],[50,1000],[66,850],[80,700],[95,600]];
  function limitFor(c){
    if(c <= PACE[0][0]) return PACE[0][1];
    for(let i = 1; i < PACE.length; i++)
      if(c <= PACE[i][0]){
        const [c0,l0] = PACE[i-1], [c1,l1] = PACE[i];
        return l0 + (l1 - l0) * (c - c0) / (c1 - c0);
      }
    return PACE[PACE.length-1][1];
  }
  const ROWS_PER_SEC = 748;
  function restMsFor(rows, cov){
    const printMs = rows * 1000 / ROWS_PER_SEC, lim = limitFor(cov);
    const p = cov * 100;
    return p <= lim ? 0 : Math.round(printMs * (p - lim) / lim);
  }

  let photos = [];        // [{ name, img }] img is a downscaled canvas
  let cur    = 0;
  let packed = null;      // the current photo, packed
  let timer  = null;
  let running = false, cancel = false;

  const el = id => document.getElementById(id);

  function targetWidth(){
    let w = Math.floor(window.PRINTER.printableDots * +el('iwidth').value);
    w -= (w % 8);
    return Math.max(8, w);
  }

  // A document, screenshot or drawing is mostly one brightness (its
  // paper); a photo spreads across many. Over half the pixels within a
  // narrow band of the commonest brightness means "text & drawings".
  function looksLikeText(img){
    const k = Math.min(1, 200 / Math.max(img.width, img.height));
    const c = document.createElement('canvas');
    c.width = Math.max(1, Math.round(img.width * k)); c.height = Math.max(1, Math.round(img.height * k));
    const cx = c.getContext('2d', { willReadFrequently: true });
    cx.drawImage(img, 0, 0, c.width, c.height);
    const d = cx.getImageData(0, 0, c.width, c.height).data, h = new Uint32Array(256);
    for(let i = 0; i < d.length; i += 4) h[(0.299 * d[i] + 0.587 * d[i + 1] + 0.114 * d[i + 2]) | 0]++;
    let peak = 0; for(let v = 1; v < 256; v++) if(h[v] > h[peak]) peak = v;
    let near = 0; for(let v = Math.max(0, peak - 20); v <= Math.min(255, peak + 20); v++) near += h[v];
    return near / (d.length / 4) > 0.55;
  }

  async function decode(file){
    let src;
    try{
      // from-image honours EXIF rotation, so phone photos land upright.
      src = await createImageBitmap(file, { imageOrientation: 'from-image' });
    }catch(e){
      src = await new Promise((res, rej) => {
        const img = new Image();
        img.onload  = () => res(img);
        img.onerror = () => rej(new Error('could not decode ' + (file.name || 'image')));
        img.src = URL.createObjectURL(file);
      });
    }
    const k  = Math.min(1, KEEP_W / src.width,
                        Math.sqrt(KEEP_MP / (src.width * src.height)));
    const cv = document.createElement('canvas');
    cv.width  = Math.max(1, Math.round(src.width * k));
    cv.height = Math.max(1, Math.round(src.height * k));
    const cx = cv.getContext('2d');
    cx.imageSmoothingQuality = 'high';
    cx.drawImage(src, 0, 0, cv.width, cv.height);
    if(src.close) src.close();
    return cv;
  }

  async function addFiles(list){
    const files = [...list].filter(f => f.type && f.type.startsWith('image/'));
    if(!files.length){ window.toast('no image files', true); return; }
    const first = photos.length;
    for(const f of files){
      // The original file is kept too: text reading needs full resolution,
      // and the stored canvas is shrunk to 1200 px.
      try{
        const img = await decode(f);
        photos.push({ name: f.name || 'pasted image', img, file: f, mode: looksLikeText(img) ? 'text' : 'photo' });
      }
      catch(e){ window.toast(e.message, true); }
    }
    if(photos.length > first) { cur = first; render(); }
  }

  // One photo to a packed 1-bit raster, Atkinson dithered. The preview
  // canvas is filled only when asked, so a print run does not repaint it.
  // crop: { x, y, w, h } as fractions of the rotated picture, or null.
  // flip: mirror left to right (v0.26.1). Front cameras often save selfies
  // mirrored, as previewed; this turns them back. Applied after rotation, so
  // it always mirrors the picture as seen.
  function pack(img, draw, crop, mode, flip){
    const c    = crop || { x: 0, y: 0, w: 1, h: 1 };
    const rot  = +el('irot').value;
    const W    = targetWidth();
    const swap = (rot === 90 || rot === 270);
    const srcW = (swap ? img.height : img.width) * c.w;
    const srcH = (swap ? img.width  : img.height) * c.h;
    const rows = Math.max(1, Math.round(W * srcH / srcW));
    const rowBytes = W / 8;

    const cv = document.createElement('canvas');
    cv.width = W; cv.height = rows;
    const cx = cv.getContext('2d', { willReadFrequently: true });
    cx.fillStyle = '#fff'; cx.fillRect(0, 0, W, rows);
    cx.imageSmoothingQuality = 'high';
    cx.save();
    // The whole rotated picture at the crop's scale, shifted so the crop
    // lands on the canvas.
    const FW = W / c.w, FH = rows / c.h;
    cx.translate(FW / 2 - c.x * FW, FH / 2 - c.y * FH);
    if(flip) cx.scale(-1, 1);
    cx.rotate(rot * Math.PI / 180);
    const dw = swap ? FH : FW, dh = swap ? FW : FH;
    cx.drawImage(img, -dw / 2, -dh / 2, dw, dh);
    cx.restore();
    const px = cx.getImageData(0, 0, W, rows).data;

    // Brightness is the one dial (v0.27.0-s4). Contrast, gamma and the
    // threshold are the printer's saved defaults (Settings API).
    const bright = +el('ibright').value, contr = DEFAULTS.contrast;
    const gamma  = DEFAULTS.gamma / 100, cf = (100 + contr) / 100;
    const th = DEFAULTS.threshold, inv = false;

    const n = W * rows, g = new Float32Array(n);
    for(let i = 0; i < n; i++){
      const o = i * 4, a = px[o + 3] / 255;
      let v = 0.299 * px[o] + 0.587 * px[o + 1] + 0.114 * px[o + 2];
      v = 255 - a * (255 - v);
      v = (v + bright - 128) * cf + 128;
      v = v < 0 ? 0 : (v > 255 ? 255 : v);
      g[i] = 255 * Math.pow(v / 255, gamma);
    }

    const out = new Uint8Array(rowBytes * rows);
    const pv  = draw ? cx.createImageData(W, rows) : null;

    // TEXT & DRAWINGS: sharp black and white, no dither - dithering turns
    // the grey edges of small letters into speckle. Each pixel is judged
    // against its own neighbourhood (a box mean via an integral image), so a
    // phone photo of a printed page with a shadow across it still comes out
    // clean. Very dark is always black, so solid shapes stay solid. The
    // saved threshold shifts the sensitivity.
    if(mode === 'text'){
      const raw = new Float32Array(n);
      for(let i = 0; i < n; i++){
        const o = i * 4, a = px[o + 3] / 255;
        let v = 255 - a * (255 - (0.299 * px[o] + 0.587 * px[o + 1] + 0.114 * px[o + 2]));
        v = (v + bright - 128) * cf + 128;
        raw[i] = v < 0 ? 0 : (v > 255 ? 255 : v);
      }
      const S = new Float64Array((W + 1) * (rows + 1));
      for(let y = 0; y < rows; y++){
        let line = 0;
        for(let x = 0; x < W; x++){
          line += raw[y * W + x];
          S[(y + 1) * (W + 1) + x + 1] = S[y * (W + 1) + x + 1] + line;
        }
      }
      const r = Math.max(8, Math.round(W / 40)), shift = (th - 128) / 2;
      for(let y = 0; y < rows; y++){
        const y0 = Math.max(0, y - r), y1 = Math.min(rows, y + r + 1);
        for(let x = 0; x < W; x++){
          const x0 = Math.max(0, x - r), x1 = Math.min(W, x + r + 1);
          const mean = (S[y1 * (W + 1) + x1] - S[y0 * (W + 1) + x1] - S[y1 * (W + 1) + x0] + S[y0 * (W + 1) + x0])
                     / ((x1 - x0) * (y1 - y0));
          const v = raw[y * W + x];
          const black = v < 80 + shift || (v < mean - 20 + shift && v < 205 + shift);
          const on = inv ? !black : black;
          if(on) out[y * rowBytes + (x >> 3)] |= 0x80 >> (x & 7);
          if(pv){ const o = (y * W + x) * 4, c = on ? 0 : 255;
                  pv.data[o] = pv.data[o+1] = pv.data[o+2] = c; pv.data[o+3] = 255; }
        }
      }
    } else if(bayerOn()){
    // Online photos (v0.25): ordered 8x8 Bayer dither. Its regular
    // pattern compresses to ~40 % (Atkinson's to ~93 %), so a photo fits
    // the unit's memory while the online link is up. Thresholds span 24-232
    // so highlights stay white and shadows black. Threshold shifts it.
    const shift = th - 128;
    for(let y = 0; y < rows; y++){
      for(let x = 0; x < W; x++){
        const i = y * W + x, black = g[i] < (BAYER[((y & 7) << 3) | (x & 7)] + 0.5) * 3.25 + 24 + shift;
        const on = inv ? !black : black;
        if(on) out[y * rowBytes + (x >> 3)] |= 0x80 >> (x & 7);
        if(pv){ const o = i * 4, c = on ? 0 : 255;
                pv.data[o] = pv.data[o+1] = pv.data[o+2] = c; pv.data[o+3] = 255; }
      }
    }
    } else {
    // PHOTO - Atkinson: leaks 1/4 of the error, which clusters dots and
    // suits a printhead that cannot hold isolated ones.
    const add = (i, e) => { if(i < n) g[i] += e; };
    for(let y = 0; y < rows; y++){
      for(let x = 0; x < W; x++){
        const i = y * W + x, old = g[i], black = old < th;
        const on = inv ? !black : black;
        if(on) out[y * rowBytes + (x >> 3)] |= 0x80 >> (x & 7);
        if(pv){ const o = i * 4, c = on ? 0 : 255;
                pv.data[o] = pv.data[o+1] = pv.data[o+2] = c; pv.data[o+3] = 255; }
        const e = (old - (black ? 0 : 255)) / 8;
        if(x + 1 < W) add(i + 1, e);
        if(x + 2 < W) add(i + 2, e);
        if(y + 1 < rows){ if(x > 0) add(i + W - 1, e); add(i + W, e);
                          if(x + 1 < W) add(i + W + 1, e); }
        if(y + 2 < rows) add(i + 2 * W, e);
      }
    }
    }
    if(pv){
      const c = el('preview');
      c.width = W; c.height = rows; c.style.display = 'block';
      c.getContext('2d').putImageData(pv, 0, 0);
    }
    return { data: out, width: W, rows, coverage: coverageOf(out) };
  }

  function render(){
    const nav = el('inav'), btn = el('iprint');
    el('iocr').style.display = el('icrop').style.display = el('iflip').style.display = photos.length ? '' : 'none';
    if(photos.length){
      const q = photos[Math.min(cur, photos.length - 1)];
      el('icrop').textContent = cropping ? 'Cancel' : q.crop ? 'Uncrop' : 'Crop';
      el('iocr').textContent  = q.way ? 'Try another way' : 'Extract text';
      el('iflip').textContent = q.flip ? 'Flipped' : 'Flip';
    }
    if(!photos.length){
      packed = null; nav.style.display = 'none';
      el('preview').style.display = 'none';
      el('ipv').textContent = el('icov').textContent = '';
      btn.disabled = true; btn.textContent = 'Print photo';
      return;
    }
    if(cur >= photos.length) cur = photos.length - 1;
    const p = photos[cur];
    nav.style.display = photos.length ? 'flex' : 'none';
    el('iname').textContent = (photos.length > 1 ? (cur + 1) + ' of ' + photos.length + ' \u00b7 ' : '')
      + p.name;

    el('imode').value = p.mode || 'photo';
    const k = pack(p.img, true, cropping ? null : p.crop, p.mode, p.flip);
    const bytes = k.data.length, nParts = splitParts(k, p.mode).length;
    const rest = restMsFor(k.rows, k.coverage);
    packed = k;

    el('ipv').textContent = k.width + ' x ' + k.rows + ' dots \u00b7 '
      + (k.rows / 8).toFixed(0) + ' mm long \u00b7 ' + (bytes / 1024).toFixed(1) + ' kB'
      + (nParts > 1 ? ' \u00b7 prints in ' + nParts + ' parts' : '');
    el('icov').textContent = k.coverage + '% ink'
      + (rest ? ' \u00b7 ' + (rest / 1000).toFixed(1) + ' s rest after printing'
              : ' \u00b7 no rest needed')
      + (k.coverage > 65 ? '  \u2014 very dense; raise Brightness '
                           + 'for a faster, cleaner print' : '');
    if(!running){
      btn.disabled = false;
      btn.textContent = photos.length > 1 ? 'Print ' + photos.length + ' photos'
                                          : 'Print photo';
    }
  }

  function queueRender(){ clearTimeout(timer); timer = setTimeout(render, 90); }

  // One photo, one print, as in v0.18. Parts only when it is longer than
  // the unit can hold: each part is sent after the last has printed, cut
  // at a white row near the limit when there is one.
  function splitParts(k, mode){
    // Compressed (v0.25): only the compressed bytes are held, so one job may
    // be up to 512 KB decoded (~910 mm) - no parts, no joins. A home photo
    // (Atkinson, not compressed) must fit the unit's memory whole: about
    // 120 KB with the online link closed, so parts of at most 96 KB.
    const rb = k.width / 8,
          limit = proOn() ? window.PRO.maxJob()                          // Pro: one job, ~90 cm
                : zOn(mode) ? 512 * 1024 : (window.REMOTE ? 24 * 1024 : 96 * 1024);
    const maxRows = Math.max(32, Math.floor(limit / rb)), out = [];
    const white = y => { for(let i = y * rb; i < (y + 1) * rb; i++) if(k.data[i]) return false; return true; };
    let a = 0;
    while(a < k.rows){
      let b = Math.min(k.rows, a + maxRows);
      if(b < k.rows){
        let y = b; const stop = a + Math.floor(maxRows * 0.6);
        while(y > stop && !white(y)) y--;
        if(y > stop) b = y;
      }
      const data = k.data.slice(a * rb, b * rb);
      out.push({ data, width: k.width, rows: b - a, coverage: coverageOf(data) });
      a = b;
    }
    return out;
  }

  // ---- Compressed images (v0.25) ---------------------------------------
  // Sent to /api/print/rasterz when the unit offers it (status
  // system.rasterz): every online image, and "Text & drawings" at home
  // (which compresses to ~13-30 %). Home photos stay Atkinson and
  // uncompressed, exactly as before. Online photos use the Bayer dither,
  // because Atkinson does not compress.
  const zAvail  = () => !!(window.PRINTER && window.PRINTER.rasterz);
  // Pro (v0.27): every image goes whole into the unit's PSRAM, uncompressed,
  // so home and online photos alike stay Atkinson (WebUIPro.h).
  const proOn   = () => !!(window.PRO && window.PRO.on());
  const zOn     = mode => zAvail() && !proOn() && (window.REMOTE || mode === 'text');
  const bayerOn = () => zAvail() && !proOn() && !!window.REMOTE;
  const BAYER = [0,32,8,40,2,34,10,42, 48,16,56,24,50,18,58,26, 12,44,4,36,14,46,6,38,
                 60,28,52,20,62,30,54,22, 3,35,11,43,1,33,9,41, 51,19,59,27,49,17,57,25,
                 15,47,7,39,13,45,5,37, 63,31,55,23,61,29,53,21];
  // Heatshrink encoder (window 2^11, lookahead 2^4), greedy with hash
  // chains. Its output is checked against the reference Heatshrink and the
  // unit's decoder (tests/host/rasterz_test.cpp).
  function hsCompress(src){
    const W = 11, L = 4, WIN = 1 << W, MAXLEN = 1 << L, MINLEN = 2;
    const n = src.length, out = new Uint8Array(n + (n >> 3) + 16);
    let o = 0, acc = 0, nb = 0;
    const put = (v, k) => { for(let i = k - 1; i >= 0; i--){ acc = (acc << 1) | ((v >> i) & 1);
      if(++nb === 8){ out[o++] = acc; acc = 0; nb = 0; } } };
    const head = new Int32Array(65536).fill(-1), prev = new Int32Array(n);
    const key = i => (src[i] << 8) | src[i + 1];
    const insert = i => { if(i + 1 < n){ const h = key(i); prev[i] = head[h]; head[h] = i; } };
    let i = 0;
    while(i < n){
      let best = 0, dist = 0;
      if(i + 1 < n){
        const lim = Math.min(MAXLEN, n - i);
        for(let j = head[key(i)], tries = 0; j >= 0 && i - j <= WIN && tries < 96; j = prev[j], tries++){
          let k = 0; while(k < lim && src[j + k] === src[i + k]) k++;
          if(k > best){ best = k; dist = i - j; if(k === lim) break; }
        }
      }
      if(best >= MINLEN){
        put(0, 1); put(dist - 1, W); put(best - 1, L);
        for(let k = 0; k < best; k++) insert(i + k);
        i += best;
      } else { put(1, 1); put(src[i], 8); insert(i); i++; }
    }
    if(nb) out[o++] = acc << (8 - nb);
    return out.slice(0, o);
  }

  async function upload(k, cut, tail, mode){
    if(proOn()) return window.PRO.sendImage(k.data, k.width, k.rows, k.coverage, cut, tail,
                                            t => { el('iprog').textContent = t; });
    const z = zOn(mode) ? hsCompress(k.data) : null;
    const room = window.PRINTER.photoRoom || 0;
    // Too big to hold right now: say so at once rather than retrying. Online
    // only - at home the unit can close the online link to make room.
    // "Try anyway" (v0.27.0-s6) skips this guess and lets the unit decide.
    const tooBig = z && z.length > 150 * 1024;
    const guess  = z && window.REMOTE && room && z.length > room * 1.2 + 2048;
    if(tooBig || (guess && !el('iforce').checked)){
      if(!tooBig) el('iforceRow').style.display = '';
      throw new Error('too long for the printer (' + Math.ceil(z.length / 1024) + ' KB'
        + (room ? ', room for about ' + Math.floor(room / 1024) + ' KB' : '')
        + ') - crop it shorter, choose a narrower Width' + (tooBig ? '' : ', or tick Try anyway'));
    }
    const url = (z ? '/api/print/rasterz' : '/api/print/raster') + '?width=' + k.width + '&rows=' + k.rows
              + '&coverage=' + k.coverage + '&cut=' + (cut ? 1 : 0) + '&tail=' + (tail ? 1 : 0)
              + (z ? '&z=' + z.length : '');
    for(let attempt = 0; ; attempt++){
      const fd = new FormData();
      fd.append('data', new Blob([z || k.data], { type:'application/octet-stream' }), 'raster.bin');
      try{ return (await window.api(url, { method:'POST', body: fd })).jobId; }
      catch(e){
        // Retry only what time can fix: no memory yet, a full queue, or a
        // dropped request. Anything else is a real refusal.
        const msg = e.message || '';
        const busy = /out of memory|queue full|HTTP 5|fetch|network|load failed/i.test(msg);
        // v0.24.11: say what is happening, and give up on memory sooner
        // (about 45 s) unless the printer is making room for it.
        const mem = /out of memory/i.test(msg), making = /making room/i.test(msg);
        if(!busy || cancel || attempt >= (mem && !making ? 12 : 40)){
          if(mem && !making) throw new Error('too long for the printer\'s memory right now'
            + ' - crop it shorter, choose a narrower Width, or try again in a minute');
          throw e;
        }
        el('iprog').textContent = (making ? 'Making room on the printer'
          : mem ? 'Waiting for printer memory' : 'Printer busy') + ', trying again (' + (attempt + 1) + ')\u2026';
        await new Promise(r => setTimeout(r, 3000));
      }
    }
  }

  // A whole drawn slip as one compressed job (v0.27.0-s7, for templates).
  // Returns the job id, or 0 if the unit can't take it that way just now;
  // the caller then sends it in parts.
  window.sendWhole = async function(r, cut){
    if(!zAvail() || r.data.length > 512 * 1024) return 0;
    const z = hsCompress(r.data), room = window.PRINTER.photoRoom || 0;
    if(z.length > 150 * 1024 || (room && z.length > room)) return 0;
    const url = '/api/print/rasterz?width=' + r.width + '&rows=' + r.rows + '&coverage=' + coverageOf(r.data)
              + '&cut=' + (cut ? 1 : 0) + '&tail=0&z=' + z.length + (cut && r.trim ? '&trim=' + r.trim : '');
    for(let a = 0; ; a++){
      const fd = new FormData();
      fd.append('data', new Blob([z], { type:'application/octet-stream' }), 'raster.bin');
      try{ return (await window.api(url, { method:'POST', body: fd })).jobId; }
      catch(e){
        if(!/out of memory|queue full/i.test(e.message || '')) throw e;
        if(a >= 5) return 0;
        await new Promise(ok => setTimeout(ok, 3000));
      }
    }
  };

  // The unit holds one photo in memory at a time, so the next is sent only
  // once this one has printed (or failed) and its memory is free again.
  async function waitDone(id){
    for(;;){
      await new Promise(r => setTimeout(r, 1500));
      try{
        const j = await window.api('/api/jobs?limit=25');
        const x = (j.jobs || []).find(q => q.id === id);
        if(x && (x.status === 'done' || x.status === 'failed')) return x.status;
      }catch(e){}
    }
  }

  async function printAll(){
    if(running){ cancel = true; el('iprog').textContent = 'Stopping after this photo\u2026'; return; }
    if(!photos.length) return;
    running = true; cancel = false;
    const btn = el('iprint');
    btn.textContent = 'Stop';
    btn.disabled = false;
    let done = 0, failed = 0, lastErr = '', lastId = 0;
    for(let i = 0; i < photos.length && !cancel; i++){
      el('iprog').textContent = 'Sending ' + (i + 1) + ' of ' + photos.length + '\u2026';
      const ph = photos[i];
      const parts = splitParts(pack(ph.img, false, ph.crop, ph.mode, ph.flip), ph.mode);
      try{
        let ok = true;
        for(let j = 0; j < parts.length && ok && !cancel; j++){
          const last = j === parts.length - 1;
          // Only the end gets the cut, and the white tail - and the tail
          // only for photos (it fixes a density step a document doesn't show).
          const id = await upload(parts[j], last && el('icut').checked, last && ph.mode !== 'text', ph.mode);
          // Pro (v0.27): the unit holds every photo, so all are sent at once
          // and print in turn from its Waiting list.
          if(proOn()){ lastId = id; el('iprog').textContent = 'Sent ' + (i + 1) + ' of ' + photos.length + ' (job #' + id + ')\u2026'; continue; }
          el('iprog').textContent = 'Printing ' + (i + 1) + ' of ' + photos.length
            + (parts.length > 1 ? ', part ' + (j + 1) + ' of ' + parts.length : '')
            + ' (job #' + id + ')\u2026';
          ok = (await waitDone(id)) === 'done';
        }
        ok ? done++ : failed++;
      }catch(e){ failed++; lastErr = e.message; window.toast(e.message, true); }
    }
    if(proOn()){
      el('iprog').textContent = 'Sent ' + done + ' to the printer' + (failed ? ', ' + failed + ' failed' : '')
        + (cancel ? ' \u2014 stopped' : '') + (lastErr ? ' (' + lastErr + ')' : '')
        + (done ? '. They print in turn: see Waiting to print.' : '');
      if(lastId) window.confirmPrinted(lastId);
      running = false; render(); return;
    }
    el('iprog').textContent = done + ' printed' + (failed ? ', ' + failed + ' failed' : '')
      + (cancel ? ' \u2014 stopped' : '') + (lastErr ? ' (' + lastErr + ')' : '');
    if(done && !failed) window.toast(done === 1 ? 'Printed \u2713' : done + ' photos printed \u2713');
    if(el('iforce').checked){ el('iforce').checked = false; el('iforceRow').style.display = 'none'; }
    running = false;
    render();
  }

  // ------------------------------------------------------------------
  // Extract text. Nothing is recognised: the words are found by layout and
  // copied as pictures (see FI in WebUITemplate.h), so nothing is
  // downloaded and nothing can be misread. This hands the full-resolution
  // screenshot to the Text card's "From image" style.
  // ------------------------------------------------------------------
  async function fullRes(p){
    let src = p.img;
    if(p.file){
      try{ src = await createImageBitmap(p.file, { imageOrientation: 'from-image' }); }catch(e){}
    }
    // Same rotation and crop as the photo, at full resolution: wide enough
    // for small text, capped so a long scroll screenshot stays within the
    // browser's canvas limits.
    const c = p.crop || { x: 0, y: 0, w: 1, h: 1 };
    const rot = +el('irot').value, swap = (rot === 90 || rot === 270);
    const RW = swap ? src.height : src.width, RH = swap ? src.width : src.height;
    const k = Math.min(1, 2000 / (RW * c.w), 12000 / (RH * c.h));
    const cv = document.createElement('canvas');
    cv.width = Math.max(1, Math.round(RW * c.w * k)); cv.height = Math.max(1, Math.round(RH * c.h * k));
    const cx = cv.getContext('2d');
    cx.fillStyle = '#fff'; cx.fillRect(0, 0, cv.width, cv.height);
    const FW = RW * k, FH = RH * k;
    cx.translate(FW / 2 - c.x * FW, FH / 2 - c.y * FH);
    if(p.flip) cx.scale(-1, 1);
    cx.rotate(rot * Math.PI / 180);
    cx.drawImage(src, -(swap ? FH : FW) / 2, -(swap ? FW : FH) / 2, swap ? FH : FW, swap ? FW : FH);
    return cv;
  }

  // Short lines, bullets or quantities: most of the lines means a list.
  function looksLikeList(t){
    const lines = t.split('\n').map(l => l.trim()).filter(Boolean);
    if(lines.length < 3) return false;
    const QTY = /^(\d|[\u00bc-\u00be\u2150-\u215e]|[-*\u2022\u25cf\u25aa\u2013])/;
    const hits = lines.filter(l => l.length <= 45 || QTY.test(l)).length;
    return hits / lines.length >= 0.6;
  }

  // Three ways to read a page; each press of the button tries the next.
  const WAYS = ['', 'whole lines', 'separate pieces, pictures left out',
                'main column only (drops prices, buttons, side bits)'];
  async function extractText(p){
    if(!window.fromImage) return;
    const btn = el('iocr'); btn.disabled = true;
    const way = p.way ? (p.way % 3) + 1 : 1;
    el('iprog').textContent = 'Finding the text\u2026';
    try{
      const n = window.fromImage.set(await fullRes(p), way);
      p.way = way;
      render();
      el('iprog').textContent = n
        ? 'Way ' + way + ' of 3: ' + WAYS[way] + '. ' + n + ' lines found. '
          + 'Messy? Tap "Try another way".'
        : '';
      if(!n) window.toast('no text found in that image', true);
      else document.getElementById('tcv').scrollIntoView({ behavior: 'smooth', block: 'center' });
    }catch(e){ window.toast('could not read that image', true); el('iprog').textContent = ''; }
    btn.disabled = false;
  }

  // ------------------------------------------------------------------
  // Crop: tap Crop, drag over the part you want. Used for printing the
  // photo and for Extract text alike. Uncrop (or Reset) restores it.
  // ------------------------------------------------------------------
  let cropping = false, cropBase = null, cropStart = null;
  function cropAt(e){
    const r = el('preview').getBoundingClientRect();
    return { x: Math.min(1, Math.max(0, (e.clientX - r.left) / r.width)),
             y: Math.min(1, Math.max(0, (e.clientY - r.top) / r.height)) };
  }
  function cropDraw(a, b){
    const c = el('preview'), cx = c.getContext('2d');
    cx.putImageData(cropBase, 0, 0);
    if(!a) return;
    const x = Math.min(a.x, b.x) * c.width, y = Math.min(a.y, b.y) * c.height;
    const w = Math.abs(a.x - b.x) * c.width, h = Math.abs(a.y - b.y) * c.height;
    cx.fillStyle = 'rgba(0,0,0,0.45)';
    cx.fillRect(0, 0, c.width, y); cx.fillRect(0, y + h, c.width, c.height - y - h);
    cx.fillRect(0, y, x, h); cx.fillRect(x + w, y, c.width - x - w, h);
    cx.strokeStyle = '#1b7f5a'; cx.lineWidth = Math.max(2, c.width / 200);
    cx.strokeRect(x, y, w, h);
  }
  function cropEnd(){ cropping = false; cropStart = null; el('preview').style.touchAction = ''; }

  document.addEventListener('DOMContentLoaded', () => {
    const drop = el('drop');

    // Flip this photo left to right; a crop follows the picture.
    el('iflip').onclick = () => {
      if(!photos.length || running || cropping) return;
      const p = photos[cur];
      p.flip = !p.flip;
      if(p.crop) p.crop = { ...p.crop, x: 1 - p.crop.x - p.crop.w };
      p.way = 0;
      render();
    };
    el('icrop').onclick = () => {
      if(!photos.length || running) return;
      const p = photos[cur];
      if(cropping){ cropEnd(); el('iprog').textContent = ''; render(); return; }
      if(p.crop){ p.crop = null; p.way = 0; render(); return; }
      cropping = true;
      render();                                      // the whole picture
      const c = el('preview');
      cropBase = c.getContext('2d').getImageData(0, 0, c.width, c.height);
      c.style.touchAction = 'none';                  // the drag must not scroll
      el('iprog').textContent = 'Drag over the part you want.';
    };
    const pv = el('preview');
    pv.addEventListener('pointerdown', e => {
      if(!cropping) return;
      cropStart = cropAt(e); pv.setPointerCapture(e.pointerId); e.preventDefault();
    });
    pv.addEventListener('pointermove', e => { if(cropping && cropStart) cropDraw(cropStart, cropAt(e)); });
    pv.addEventListener('pointerup', e => {
      if(!cropping || !cropStart) return;
      const a = cropStart, b = cropAt(e);
      const r = { x: Math.min(a.x, b.x), y: Math.min(a.y, b.y), w: Math.abs(a.x - b.x), h: Math.abs(a.y - b.y) };
      if(r.w < 0.03 || r.h < 0.03){ cropStart = null; cropDraw(null); return; }   // a tap, not a drag
      const p = photos[cur];
      p.crop = r; p.way = 0;
      cropEnd();
      el('iprog').textContent = 'Cropped. Print it, or tap Extract text.';
      render();
    });
    el('ifile').onchange = e => { addFiles(e.target.files); e.target.value = ''; };
    el('icam').onchange = e => { addFiles(e.target.files); e.target.value = ''; };
    el('icamb').onclick = () => el('icam').click();
    // Phones and tablets (a touch screen as the main pointer) get the button.
    try { if (matchMedia('(pointer: coarse)').matches) el('icamb').style.display = ''; } catch (e) {}
    drop.onclick = () => el('ifile').click();
    ['dragenter','dragover'].forEach(ev => drop.addEventListener(ev, e => {
      e.preventDefault(); drop.classList.add('over'); }));
    ['dragleave','drop'].forEach(ev => drop.addEventListener(ev, e => {
      e.preventDefault(); drop.classList.remove('over'); }));
    drop.addEventListener('drop', e => {
      if(e.dataTransfer.files.length) addFiles(e.dataTransfer.files); });
    document.addEventListener('paste', e => {
      const f = [...((e.clipboardData && e.clipboardData.items) || [])]
        .filter(i => i.type.startsWith('image/')).map(i => i.getAsFile());
      // An image pasted while typing in the Text box must not also land
      // in it as junk.
      if(f.length){ e.preventDefault(); addFiles(f); }
    });

    el('iprev').onclick = () => { if(photos.length){ cur = (cur + photos.length - 1) % photos.length; render(); } };
    el('inext').onclick = () => { if(photos.length){ cur = (cur + 1) % photos.length; render(); } };
    el('idrop').onclick = () => { if(!running){ photos.splice(cur, 1); render(); } };

    ['iwidth','irot'].forEach(id => el(id).onchange = render);
    el('imode').onchange = () => { if(photos.length){ photos[cur].mode = el('imode').value; render(); } };
    el('ibright').oninput = () => { el('vbright').textContent = el('ibright').value; queueRender(); };

    function applyDefaults(){
      el('ibright').value = DEFAULTS.brightness; el('vbright').textContent = String(DEFAULTS.brightness);
      el('irot').value = '0'; el('iwidth').value = '1';
    }
    el('ireset').onclick = () => {
      applyDefaults();
      if(photos.length){ photos[cur].crop = null; photos[cur].way = 0; photos[cur].flip = false; }
      if(cropping) cropEnd();
      render();
    };

    // The photo defaults arrive with the printer status (v0.22: /api/settings
    // is home-network only, so the website page could not read them).
    let defaultsIn = false;
    const takeDefaults = () => {
      const s = window.PRINTER.image;
      if(defaultsIn || !s) return;
      defaultsIn = true;
      if(typeof s.gamma      === 'number') DEFAULTS.gamma      = s.gamma;
      if(typeof s.threshold  === 'number') DEFAULTS.threshold  = s.threshold;
      if(typeof s.brightness === 'number') DEFAULTS.brightness = s.brightness;
      if(typeof s.contrast   === 'number') DEFAULTS.contrast   = s.contrast;
      if(!photos.length) applyDefaults();
    };

    el('iprint').onclick = printAll;

    // Levels (v0.24): below Expert the fine-tuning is hidden, so it goes
    // back to the printer's defaults rather than silently changing prints.
    window.addEventListener('levelchange', () => {
      if((window.LEVEL || 4) >= 4) return;
      const was = el('ibright').value;
      el('ibright').value = DEFAULTS.brightness; el('vbright').textContent = String(DEFAULTS.brightness);
      const now = el('ibright').value;
      if(now !== was && photos.length && !running) render();
    });

    // Text pasted into an empty Text box that looks like a list becomes a
    // List - the same rule as Extract text, for text copied out of a
    // screenshot with the phone's or PC's own text recognition.
    const box = document.getElementById('text');
    box.addEventListener('paste', e => {
      const was = box.value.trim();
      if(!e.clipboardData || !e.clipboardData.getData('text')) return;
      setTimeout(() => {
        const st = document.getElementById('tstyle');
        if(!was && st && st.value === 'plain' && (window.LEVEL || 4) >= 3 && looksLikeList(box.value)){
          st.value = 'list'; st.dispatchEvent(new Event('change', { bubbles: true }));
        }
      }, 0);
    });


    el('iocr').onclick = () => { if(photos.length && !running) extractText(photos[cur]); };

    window.onPrinterInfo = () => {
      takeDefaults();
      if(photos.length && !running) queueRender();
    };
  });
})();
</script>
)HTML";
