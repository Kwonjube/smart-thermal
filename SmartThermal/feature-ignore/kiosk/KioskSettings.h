// KioskSettings.h - the kiosk's part of the main page: its Settings section
// (Settings > Kiosk) and, on a screen started as the kiosk, the jump back
// to it. Sent after the page's own parts (Feature::page()).

#pragma once
#include <Arduino.h>

static const char KIOSK_SETTINGS[] PROGMEM = R"HTML(
<!--home-only-->
<script>
// A screen started as the party kiosk goes straight back to it.
try { if (!window.REMOTE && localStorage.getItem('kiosk') === '1') location.replace('/kiosk'); } catch (e) {}
</script>
<script>
(() => {
  const el = id => document.getElementById(id);
  const SECTION = `
    <details style="margin-top:16px" id="kiosk">
      <summary>Kiosk (party screen)</summary>
      <label for="kTitle">Screen title</label><input id="kTitle" maxlength="120">
      <label for="kSub">Instructions under the title</label>
      <textarea id="kSub" rows="3" maxlength="300" style="min-height:70px"></textarea>
      <label for="kPrint">Title on every print</label>
      <input id="kPrint" maxlength="120" placeholder="e.g. Sam's 30th Birthday">
      <label for="kFoot">Small text at the bottom of the screen</label><input id="kFoot" maxlength="120">
      <label style="display:flex;gap:8px;align-items:center;text-transform:none;letter-spacing:0;color:var(--ink)">
        <input type="checkbox" id="kDate" style="width:auto"> Date on every print</label>
      <label>Styles guests can choose (first ticked one starts selected)</label><div id="kThemes" class="row"></div>
      <label>Decorations guests can choose</label><div id="kDecos" class="row"></div>
      <div class="row" style="margin-top:14px">
        <button id="kSave">Save kiosk</button>
        <button class="ghost" id="kStart" style="flex:0 0 auto">Start kiosk on this screen</button>
      </div>
      <div class="meta" style="margin-top:8px">The kiosk is remembered on the screen it was started on
        only. Its &#128274; button returns here. The camera needs a one-off browser setting on the
        kiosk computer.</div>
    </details>
`;
  const THEMES = { love: 'Love note', classic: 'Classic', bold: 'Big & bold', type: 'Typewriter' };
  const DECOS = { none: 'None', hearts: 'Hearts', stars: 'Stars', sparkles: 'Sparkles', dots: 'Dots',
    flowers: 'Flowers', balloons: 'Balloons', confetti: 'Confetti', waves: 'Waves', zigzag: 'Zigzag',
    double: 'Double line', frame: 'Double frame', dotframe: 'Dotted frame' };
  const ticks = (box, all, on) => {
    box.textContent = '';
    for (const k of Object.keys(all)) {
      const l = document.createElement('label');
      l.style.cssText = 'flex:0 0 auto;display:flex;gap:6px;align-items:center;text-transform:none;letter-spacing:0;margin:2px 10px 2px 0;color:var(--ink)';
      const c = document.createElement('input'); c.type = 'checkbox'; c.value = k; c.style.width = 'auto';
      c.checked = !on || on.includes(k);
      l.appendChild(c); l.appendChild(document.createTextNode(all[k])); box.appendChild(l);
    }
  };
  const picked = box => [...box.querySelectorAll('input:checked')].map(c => c.value);
  async function load(){
    try {
      const c = await (await fetch('/api/kiosk', { cache: 'no-store' })).json();
      el('kTitle').value = c.title || ''; el('kSub').value = c.subtitle || '';
      el('kPrint').value = c.printTitle || ''; el('kFoot').value = c.footer || '';
      el('kDate').checked = !!c.date;
      ticks(el('kThemes'), THEMES, c.themes); ticks(el('kDecos'), DECOS, c.decos);
    } catch (e) {}
  }
  async function save(){
    const themes = picked(el('kThemes')), decos = picked(el('kDecos'));
    const body = { title: el('kTitle').value, subtitle: el('kSub').value, printTitle: el('kPrint').value,
      footer: el('kFoot').value, date: el('kDate').checked,
      themes: themes.length ? themes : ['classic'], decos: decos.length ? decos : ['none'],
      defTheme: themes[0] || 'classic', defDeco: decos.find(d => d !== 'none') || decos[0] || 'none' };
    const r = await fetch('/api/kiosk', { method: 'POST', headers: { 'Content-Type': 'application/json' },
                                          body: JSON.stringify(body) });
    if (window.toast) window.toast(r.ok ? 'kiosk saved' : 'could not save', !r.ok);
    return r.ok;
  }
  document.addEventListener('DOMContentLoaded', () => {
    // The Settings section goes into the slot the page keeps for features.
    const slot = el('featureSettings');
    if (!slot || window.REMOTE) return;
    slot.insertAdjacentHTML('beforeend', SECTION);
    if (!el('kSave')) return;
    load();
    el('kSave').onclick = save;
    el('kStart').onclick = async () => {
      if (!(await save())) return;
      try { localStorage.setItem('kiosk', '1'); } catch (e) {}
      location.href = '/kiosk';
    };
  });
})();
</script>
<!--/home-only-->
)HTML";
