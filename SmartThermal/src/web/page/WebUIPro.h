// WebUIPro.h - SmartThermal Pro parts of the page (v0.27), and "What's new".
//
// Sent by WebApi::handleIndex() after WEB_UI_IMAGE and before WEB_UI_TAIL, so
// its card sits just above "Recent prints". The same page goes to both
// units: everything Pro stays hidden unless the unit's status lists the
// feature (system.features), so the original unit's page behaves as before.
//
//   window.PRO.sendImage()  An image as ONE job of up to proMaxJob bytes,
//                           sent in 96 KB pieces (under the website relay's
//                           160 KB body limit) to /api/print/raster?u=&off=.
//                           Used by photos and styled prints on Pro.
//   Waiting list card       What is printing and waiting; hold, release,
//                           cancel; move up (home network and owner devices).
//   ?c=<token>              A random name for this browser, added to print
//                           and queue requests, so a visitor can hold or
//                           cancel their own prints and nobody else's.
//   What's new              The link under the title opens recent changes.

#pragma once
#include <Arduino.h>

static const char WEB_UI_PRO[] PROGMEM = R"HTML(
<div class="card lv2" id="waitCard" style="display:none">
  <label>Waiting to print</label>
  <div class="jobs" id="waitList"></div>
  <div class="meta" id="waitMeta"></div>
</div>
<style>
.jobs td.act{text-align:right;white-space:nowrap;padding-right:0}
.jobs td.act button{padding:5px 9px;font-size:12px;margin-left:4px;font-weight:500}
.jobs td.wst{color:var(--dim);white-space:nowrap}
#myName{width:100%;max-width:240px;padding:6px 9px;font-size:13px}
#myName.need{outline:2px solid var(--bad);outline-offset:1px}
#whatsnew{color:var(--dim);font-size:12px;text-decoration:underline;cursor:pointer;background:none;border:0;padding:0;font-weight:400}
#whatsnew.new::after{content:"";display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--accent);margin-left:5px;vertical-align:middle}
.newspop{z-index:100000}
.newspop>div{text-align:left;max-width:min(440px,90vw);max-height:80vh;overflow:auto}
.newspop h3{font-size:14px;margin:12px 0 4px}
.newspop ul{margin:0;padding-left:18px;font-size:13px;line-height:1.45}
</style>
<script>
(function(){
  const $ = id => document.getElementById(id);

  // ---- This browser's name (v0.27) ------------------------------------
  let me = '';
  try { me = localStorage.getItem('client') || ''; } catch (e) {}
  if (!/^[A-Za-z0-9]{10}$/.test(me)) {
    const abc = 'abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789';
    me = Array.from(crypto.getRandomValues(new Uint8Array(10)), b => abc[b % abc.length]).join('');
    try { localStorage.setItem('client', me); } catch (e) {}
  }
  const f = window.fetch.bind(window);
  window.fetch = (u, o) => {
    const isPrint = typeof u === 'string' && /^\/api\/print\//.test(u) && o && o.method === 'POST';
    if (typeof u === 'string' && /^\/api\/(print\/|queue)/.test(u))
      u += (u.indexOf('?') < 0 ? '?' : '&') + 'c=' + me;
    // Online prints carry the visitor's name (v0.27.0-s3); the printer adds
    // it small at the bottom right. The owner can make it required;
    // otherwise each visitor chooses in Preferences ("Show my name").
    if (isPrint && window.REMOTE && has('names')) {
      const nm = myName(), must = !!window.PRINTER.askName;
      if (!nm && must) { askForName(); return Promise.reject(new Error('Enter your name to print')); }
      if (nm && (must || showName())) u += '&n=' + encodeURIComponent(nm);
    }
    const r = f(u, o);
    // Anything just sent shows in the Waiting list straight away (Pro).
    if (isPrint) r.then(() => { if (has('queue')) setTimeout(refreshSoon, 300); }, () => {});
    return r;
  };

  const has = k => !!(window.PRINTER && (window.PRINTER.features || []).indexOf(k) >= 0);

  // ---- Your name, online (v0.27.0-s3) --------------------------------------
  // Kept on this device only. Letters with accents lose them (the printer's
  // font has plain ASCII); anything else unprintable is dropped.
  function myName(){
    const i = $('myName'); const v = i ? i.value : '';
    return v.normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[^\x20-\x7E]/g, '')
            .replace(/\s+/g, ' ').trim().slice(0, 24);
  }
  function showName(){ try { return localStorage.getItem('showName') !== '0'; } catch (e) { return true; } }
  function askForName(){
    const i = $('myName'); if (!i) return;
    window.scrollTo({ top: 0, behavior: 'smooth' });
    i.classList.add('need'); i.focus();
    setTimeout(() => i.classList.remove('need'), 4000);
  }
  function paintName(){
    const row = $('nameRow'), i = $('myName'); if (!row) return;
    const show = !!window.REMOTE && has('names'), must = !!window.PRINTER.askName;
    row.style.display = show ? '' : 'none';
    // Preferences: "Show my name on prints" - ticked and greyed out when
    // the owner requires a name.
    const pr = $('pShowNameRow'), pc = $('pShowName'), ph = $('pShowNameHelp');
    if (pr) {
      pr.style.display = ph.style.display = show ? '' : 'none';
      pc.checked = must || showName(); pc.disabled = must;
      pr.style.opacity = must ? 0.6 : 1;
      ph.textContent = must ? 'This printer asks everyone for a name, so it always prints.'
                            : 'Your name prints small at the bottom right of what you send.';
    }
    if (show) i.placeholder = must ? 'Your name (needed to print)'
                                   : showName() ? 'Your name (printed small)' : 'Your name (not printed)';
    // Online: where the rest of the settings are (the printer's own page).
    const more = $('pMore');
    if (more) {
      const h = window.REMOTE && window.PRINTER.hostname;
      more.style.display = h ? '' : 'none';
      if (h && !more.firstChild) {
        more.append('More settings (the printer, Wi-Fi, online printing) are on the printer\u2019s own page, on its home network: ');
        const a = document.createElement('a'); a.href = 'http://' + h + '.local/'; a.textContent = h + '.local';
        a.target = '_blank'; a.rel = 'noopener'; more.append(a);
      }
    }
  }
  document.addEventListener('DOMContentLoaded', () => {
    const i = $('myName'); if (!i) return;
    try { i.value = localStorage.getItem('myName') || ''; } catch (e) {}
    i.addEventListener('input', () => { try { localStorage.setItem('myName', i.value); } catch (e) {} i.classList.remove('need'); });
    const pc = $('pShowName');
    if (pc) pc.addEventListener('change', () => { try { localStorage.setItem('showName', pc.checked ? '1' : '0'); } catch (e) {} paintName(); });
  });

  // ---- One image, one job, sent in pieces (v0.27) ------------------------
  const PIECE = 96 * 1024;
  async function sendImage(data, width, rows, coverage, cut, tail, say, trim){
    const u = Array.from(crypto.getRandomValues(new Uint8Array(8)), b => (b % 36).toString(36)).join('');
    const q = '&width=' + width + '&rows=' + rows + '&coverage=' + (coverage || 0)
            + '&cut=' + (cut ? 1 : 0) + '&tail=' + (tail ? 1 : 0) + (trim ? '&trim=' + trim : '');
    let restarts = 0;
    for (let off = 0; off < data.length; ) {
      const piece = data.subarray(off, Math.min(data.length, off + PIECE));
      let r = null;
      for (let a = 0; ; a++) {
        const fd = new FormData();
        fd.append('data', new Blob([piece], { type: 'application/octet-stream' }), 'raster.bin');
        try { r = await window.api('/api/print/raster?u=' + u + '&off=' + off + q, { method: 'POST', body: fd }); break; }
        catch (e) {
          const m = e.message || '';
          // The unit dropped a half-sent picture (idle 2 minutes): start again.
          if (/expired/i.test(m) && restarts < 2) { restarts++; r = null; break; }
          const later = /busy|full|out of memory|HTTP 5|fetch|network|load failed/i.test(m);
          if (!later || a >= 20) throw e;
          if (say) say((/full/i.test(m) ? 'The waiting list is full' : 'Printer busy') + ', trying again (' + (a + 1) + ')…');
          await new Promise(ok => setTimeout(ok, 3000));
        }
      }
      if (!r) { off = 0; continue; }
      off += piece.length;
      if (r.jobId) { refreshSoon(); return r.jobId; }
      if (say) say('Sending ' + Math.round(off * 100 / data.length) + '%…');
    }
    throw new Error('the printer did not take the picture');
  }

  // ---- Waiting list (v0.27) ----------------------------------------------
  const STATE = { printing: 'Printing now', waiting: 'Waiting for the printer',
                  paper: 'Out of paper — waiting', cover: 'Cover open — waiting',
                  resting: 'Up next' };
  const what = x => x.kind === 'picture'
      ? 'Picture' + (x.mm ? ', ' + (x.mm >= 100 ? Math.round(x.mm / 10) + ' cm' : x.mm + ' mm') : '')
      : x.kind === 'text' ? 'Text' : 'Print';
  let timer = null, empties = 0;
  function refreshSoon(){ empties = 0; if (timer) clearTimeout(timer); poll(); }
  async function poll(){
    timer = null;
    if (!has('queue')) return;
    let q = null;
    try { q = await window.api('/api/queue'); render(q); } catch (e) {}
    const busy = q && (q.now || (q.waiting && q.waiting.length));
    empties = busy ? 0 : empties + 1;
    if (empties < 2) timer = setTimeout(poll, window.REMOTE ? 5000 : 2500);
  }
  function btn(a, id, text){ return '<button class="ghost small" data-a="' + a + '" data-id="' + id + '">' + text + '</button>'; }
  function row(x, now, all, i){
    const may = all || x.mine;
    let st = now ? (STATE[x.state] || '') : (x.held ? 'Held' : 'Waiting');
    let acts = '';
    if (may && (!now || x.state !== 'printing')) {
      acts += now || !x.held ? btn('hold', x.id, 'Hold') : btn('release', x.id, 'Print');
      if (!now && all && i > 0) acts += btn('up', x.id, 'Move up');
      acts += btn('cancel', x.id, 'Cancel');
    }
    return '<tr><td class="id">#' + x.id + '</td><td>' + what(x)
      + '<br><span class="wst">' + esc(st) + ' · ' + (x.mine ? 'yours' : esc(x.from || '')) + '</span></td>'
      + '<td class="act">' + acts + '</td></tr>';
  }
  function render(q){
    const all = q.control === 'all', w = q.waiting || [], rows = [];
    if (q.now) rows.push(row(q.now, true, all, 0));
    w.forEach((x, i) => rows.push(row(x, false, all, i)));
    $('waitCard').style.display = rows.length ? '' : 'none';
    $('waitList').innerHTML = rows.length ? '<table>' + rows.join('') + '</table>' : '';
    $('waitMeta').textContent = !rows.length ? ''
      : (all ? 'Hold keeps a print here until you choose Print. ' : 'You can hold or cancel your own prints. ')
        + w.length + ' waiting' + (q.max ? ' (room for ' + q.max + ')' : '') + '.';
  }
  document.addEventListener('click', async e => {
    const b = e.target.closest && e.target.closest('#waitList button');
    if (!b) return;
    // Cancel asks once more, in place: no pop-up.
    if (b.dataset.a === 'cancel' && !b.dataset.sure) {
      b.dataset.sure = '1'; b.textContent = 'Sure?';
      setTimeout(() => { if (b.isConnected) { delete b.dataset.sure; b.textContent = 'Cancel'; } }, 3000);
      return;
    }
    b.disabled = true;
    try { render(await window.api('/api/queue', { method: 'POST', headers: { 'Content-Type': 'application/json' },
                                                 body: JSON.stringify({ id: +b.dataset.id, a: b.dataset.a }) })); }
    catch (err) { window.toast(err.message, true); }
    refreshSoon();
  });

  // ---- Updates (v0.27.0-s3), home network only -----------------------------
  // Settings > Updates, and a banner at the top when the website has a newer
  // signed version. The unit does all the checking (ProUpdate.cpp).
  let uTimer = null, uWas = '';
  function uText(u){
    if (!u.key) return 'Updates over Wi-Fi are off: this firmware was built without your update key (docs/UPDATES.md).';
    const t = ['This printer: v' + u.version + ' Pro.'];
    if (u.state === 'checking') t.push('Checking\u2026');
    else if (u.state === 'downloading') t.push('Installing' + (u.progress != null ? ' ' + u.progress + '%' : '') + '\u2026');
    else if (u.state === 'installed') t.push('v' + u.installed + ' is installed. The printer restarts into it as soon as nothing is printing or waiting.');
    else if (u.available) t.push('v' + u.available + ' is available.');
    else if (u.lastCheck) t.push('Up to date (checked ' + new Date(u.lastCheck * 1000).toLocaleString() + ').');
    if (u.state === 'failed' && u.error) t.push('Last attempt: ' + u.error + '.');
    if (u.confirming) t.push('Running a new version: it confirms itself after 90 seconds.');
    if (u.rolledBack) t.push('An earlier update did not start properly and was undone.');
    return t.join(' ');
  }
  function banner(u){
    let b = $('updCard');
    const show = u && u.key && (u.available || u.state === 'downloading' || u.state === 'installed');
    let later = false; try { later = sessionStorage.getItem('updLater') === (u && u.available); } catch (e) {}
    if (!show || (later && u.state !== 'downloading' && u.state !== 'installed')) { if (b) b.style.display = 'none'; return; }
    if (!b) {
      b = document.createElement('div'); b.className = 'card'; b.id = 'updCard';
      b.innerHTML = '<div class="row" style="align-items:center;margin:0"><div id="updMsg" style="flex:1 1 auto"></div>'
        + '<button id="updGo" style="flex:0 0 auto">Install</button>'
        + '<button class="ghost" id="updLater" style="flex:0 0 auto">Later</button></div>';
      const top = document.querySelector('.top'); top.parentNode.insertBefore(b, top.nextElementSibling);
      $('updGo').onclick = install;
      $('updLater').onclick = () => { try { sessionStorage.setItem('updLater', u.available || ''); } catch (e) {} b.style.display = 'none'; };
    }
    b.style.display = '';
    const busy = u.state === 'downloading' || u.state === 'installed';
    $('updMsg').textContent = busy ? uText(u).replace(/^This printer: [^.]*\. /, '') : 'Update available: v' + u.available + ' Pro.';
    $('updGo').style.display = $('updLater').style.display = busy ? 'none' : '';
  }
  function paintUpd(u){
    if ($('uState')) $('uState').textContent = uText(u);
    if ($('uInstall')) {
      $('uInstall').style.display = u.available && u.state !== 'downloading' && u.state !== 'installed' ? '' : 'none';
      $('uInstall').textContent = 'Install v' + (u.available || '');
    }
    ['uCheck', 'uFileBtn'].forEach(k => { if ($(k)) $(k).disabled = !u.key || u.state === 'downloading' || u.state === 'installed' || u.state === 'checking'; });
    banner(u);
    clearTimeout(uTimer);
    if (u.state === 'checking' || u.state === 'downloading') uTimer = setTimeout(loadUpd, 1500);
    else if (u.state === 'installed') { uWas = uWas || u.version; uTimer = setTimeout(waitRestart, 3000); }
  }
  async function loadUpd(){ try { paintUpd(await window.api('/api/system/update')); } catch (e) {} }
  // After installing: the page notices the new version and reloads itself.
  async function waitRestart(){
    try { const s = await window.api('/api/printer/status');
          if (s.system && s.system.version && s.system.version !== uWas) { window.toast('Now on v' + s.system.version); setTimeout(() => location.reload(), 1500); return; }
    } catch (e) {}
    uTimer = setTimeout(waitRestart, 3000);
  }
  async function post(u){ return window.api(u, { method: 'POST' }); }
  async function install(){
    try { paintUpd(await post('/api/system/update/install')); } catch (e) { window.toast(e.message, true); }
  }
  document.addEventListener('DOMContentLoaded', () => {
    if (window.REMOTE || !$('updates')) return;
    $('updates').addEventListener('toggle', () => { if ($('updates').open) loadUpd(); });
    $('uCheck').onclick = async () => { try { paintUpd(await post('/api/system/update/check')); } catch (e) { window.toast(e.message, true); } };
    $('uInstall').onclick = install;
    $('uFileBtn').onclick = () => $('uFile').click();
    $('uFile').onchange = async () => {
      const f = $('uFile').files[0]; $('uFile').value = '';
      if (!f) return;
      $('uProg').textContent = 'Sending ' + f.name + ' (about a minute)\u2026';
      const fd = new FormData(); fd.append('file', f, f.name);
      try { paintUpd(await window.api('/api/system/update', { method: 'POST', body: fd })); $('uProg').textContent = ''; }
      catch (e) { $('uProg').textContent = 'Not installed: ' + e.message; }
    };
  });
  let uSeen = '';
  function onStatusUpd(s){
    if (window.REMOTE || !has('update')) return;
    if ($('updates')) $('updates').style.display = '';
    const av = (s.system && s.system.update) || '';
    if (av !== uSeen) { uSeen = av; if (av) loadUpd(); else banner(null); }
  }

  // ---- What's new (v0.27) --------------------------------------------------
  // Newest first. "pro" entries show only on a SmartThermal Pro.
  const CHANGES = [
    { v: '0.27.0-s10', d: '23 Dec 2026', items: [
      'Designer: tick No gaps to cut off the blank strip above a coupon. Direction turns a coupon along the paper and enlarges it to fill the width.' ] },
    { v: '0.27.0-s9', d: '23 Dec 2026', items: [
      'Settings: the Test bench is gone, now that the limit tests are done.' ] },
    { v: '0.27.0-s8', d: '23 Dec 2026', items: [
      'Designer: zoom with two fingers or the + and − buttons. "+ Photo" in the symbol list cuts out a face and gives it a look that suits the theme.',
      'Settings, Templates: make each one Private, Visible or Public. Public ones can be used and copied by other printers.' ] },
    { v: '0.27.0-s7', d: '23 Dec 2026', items: [
      'Templates: choose Template in the Style menu. Coupons for Movie, Circus, Kinky, Pizza, 2 for 1, Date night and I O U, plus Reminder, Recipe and Photo strip.',
      'Designer: change any template or make your own. Drag things into place; add text, symbols, pictures, borders and tear-off sections. Templates are kept on the printer for every device.' ] },
    { v: '0.27.0-s6', d: '26 Nov 2026', items: [
      'Photos online: when one looks too long, tick Try anyway to let the printer decide.' ] },
    { v: '0.27.0-s5', d: '25 Nov 2026', items: [
      'Settings: a Test bench, for measuring the printer’s and this unit’s limits (home network, Expert). For testing only; it will be switched off again afterwards.' ] },
    { v: '0.27.0-s4', d: '25 Nov 2026', items: [
      'Photos: one dial, Brightness. Contrast, Gamma, Threshold and Invert are gone; the printer’s tuned defaults do that work.',
      'Settings: the Chunk rows choice and the print-from-storage test switch are gone (both were for testing).',
      'Kiosk mode is now optional and off by default; it can be switched back on when the firmware is built.',
      'Tidied inside: test prints and test logging removed, files in named folders, and the firmware builds with the latest board package (4.x).' ] },
    { v: '0.27.0-s3', d: '8 Nov 2026', pro: true, items: [
      'Updates over Wi-Fi: the home page says when a new version is ready. Only versions signed with your own key are accepted, and a version that fails to start is undone by itself.',
      'Names on online prints: visitors type their name under the version line; it prints small at the bottom right. Settings can make a name required.',
      'Preferences: "Show my name on prints" (online), and where to find the rest of the settings.' ] },
    { v: '0.27.0-s2', d: '8 Nov 2026', pro: true, items: [
      'Long pictures print as one piece, up to about 90 cm, at home and online alike.',
      'Photos sent online now print with the same fine dithering as at home.',
      'Waiting to print: see what is printing and what is waiting. Hold a print, cancel it, or move it up the list.',
      'Prints wait while the paper is out, the cover is open or the printer is off, instead of giving up after 30 minutes.',
      'What’s new: this list.' ] },
    { v: '0.26.3', d: '8 Nov 2026', pro: true, items: [
      'SmartThermal Pro: the same printer on an ESP32-S3 with 8 MB of memory.' ] },
    { v: '0.26.2', d: '26 Oct 2026', items: [
      'Flip button for photos (selfies came out mirrored).',
      'QR codes print at the end of every slip.' ] },
    { v: '0.26.0', d: '26 Oct 2026', items: [
      'QR codes for the printer link and for drafts.',
      'Take photo on phones.',
      'Knock-knock slips say which device asked and from roughly where.' ] }
  ];
  function seenKey(){ return (window.PRINTER && window.PRINTER.version) || ''; }
  function markSeen(){ try { localStorage.setItem('seenVersion', seenKey()); } catch (e) {} }
  function showNews(){
    const isPro = has('psram');
    const list = CHANGES.filter(c => !c.pro || isPro);
    const p = document.createElement('div');
    p.className = 'qrpop newspop';
    p.innerHTML = '<div><b>What’s new</b>' + list.map(c => '<h3>v' + esc(c.v) + (c.pro ? ' Pro' : '')
      + ' <span class="meta">' + esc(c.d) + '</span></h3><ul>' + c.items.map(t => '<li>' + esc(t) + '</li>').join('')
      + '</ul>').join('') + '<p style="text-align:center;margin:14px 0 0"><button class="ghost small">Close</button></p></div>';
    p.onclick = e => { if (e.target === p || e.target.tagName === 'BUTTON') p.remove(); };
    document.body.appendChild(p);
    markSeen();
    const l = $('whatsnew'); if (l) l.classList.remove('new');
  }

  window.PRO = {
    on: () => has('bigimage'),
    maxJob: () => (window.PRINTER && window.PRINTER.proMaxJob) || 512 * 1024,
    sendImage,
    refreshQueue: refreshSoon,
    onStatus(s){
      paintName();
      onStatusUpd(s);
      if (has('queue') && s.queue && (s.queue.pending || s.queue.busy) && !timer) refreshSoon();
      const l = $('whatsnew');
      if (l) { let seen = ''; try { seen = localStorage.getItem('seenVersion') || ''; } catch (e) {}
               l.classList.toggle('new', !!seenKey() && seen !== seenKey()); }
    }
  };
  document.addEventListener('DOMContentLoaded', () => { const l = $('whatsnew'); if (l) l.onclick = showNews; });
})();
</script>
)HTML";
