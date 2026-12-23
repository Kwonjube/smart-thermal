// TestBenchPage.h - the Test bench's part of the main page: Settings > Test
// bench (home network, Expert level). Sent after the page's own parts
// (Feature::page()); the section goes into #featureSettings.

#pragma once
#include <Arduino.h>

static const char TEST_BENCH_PAGE[] PROGMEM = R"HTML(
<!--home-only-->
<style>
  #tbResults { border-collapse: collapse; font-size: 12px; margin-top: 8px; min-width: 100%; }
  #tbResults th, #tbResults td { text-align: left; padding: 4px 8px 4px 0; border-bottom: 1px solid var(--line); white-space: nowrap; }
  #tbResults td.r { text-align: right; font-variant-numeric: tabular-nums; }
  #tbResults tr.bad td { color: var(--bad); }
  #testbench .chk { display: flex; gap: 8px; align-items: center; text-transform: none; letter-spacing: 0; color: var(--ink); flex: 0 0 auto; margin: 6px 14px 0 0; }
  #testbench .chk input { width: auto; }
</style>
<script>
(() => {
  const el = id => document.getElementById(id);
  const SECTION = `
    <details style="margin-top:16px" id="testbench" class="lv4">
      <summary>Test bench</summary>
      <div class="meta">Measures the printer's and this unit's limits (the test checklist's Printer limits and
        Unit &amp; relay limits). Each test prints a pattern with a ruler down its left edge (a block every 50 mm).
        Uses paper. Normal prints wait while a test runs.</div>
      <label for="tbPreset">Start from</label>
      <select id="tbPreset">
        <option value="">Choose a test…</option>
        <option value="P1">P1 Speed: 50 mm (then 100, 200, 400)</option>
        <option value="P2">P2 Intake rate: ruled, 400 mm</option>
        <option value="P3">P3 White tail off: ruled, 200 mm</option>
        <option value="P4">P4 Joins: 64 rows per command, 300 mm</option>
        <option value="P5">P5 Roller lines: grey 50%, 200 mm</option>
        <option value="P6">P6 Darkness command: grey 50%, 25 mm</option>
        <option value="P7">P7 Heat: grey, 1 m, no rest</option>
        <option value="P10">P10 Pacing: solid 100 mm, 10 prints, normal rest</option>
        <option value="P11">P11 Stop part way: after 20 KB</option>
        <option value="M1">M1 Held in memory: 96 KB (171 mm)</option>
        <option value="M4">M4 Stored in flash: 512 KB (910 mm)</option>
        <option value="X2">X2 Pro: 1 m held in memory</option>
      </select>
      <div class="row">
        <div style="flex:1 1 120px"><label for="tbPattern">Pattern</label>
          <select id="tbPattern"><option value="ruled">Ruled grey</option><option value="grey">Grey</option>
            <option value="solid">Solid black</option></select></div>
        <div style="flex:1 1 90px"><label for="tbCov">Coverage %</label><input id="tbCov" type="number" min="1" max="100" value="30"></div>
        <div style="flex:1 1 90px"><label for="tbMm">Length mm</label><input id="tbMm" type="number" min="5" max="3000" value="200"></div>
        <div style="flex:1 1 90px"><label for="tbWidth">Width %</label>
          <select id="tbWidth"><option>100</option><option>72</option><option>50</option></select></div>
      </div>
      <div class="row">
        <div style="flex:1 1 90px"><label for="tbRep">Prints</label><input id="tbRep" type="number" min="1" max="20" value="1"></div>
        <div style="flex:1 1 120px"><label for="tbGap">Rest between</label>
          <select id="tbGap"><option value="-1">Normal rest</option><option value="0">None</option>
            <option value="10">10 s</option><option value="30">30 s</option><option value="60">60 s</option>
            <option value="120">120 s</option><option value="180">180 s</option></select></div>
        <div style="flex:1 1 120px"><label for="tbChunk">Rows per command</label>
          <select id="tbChunk"><option value="0">Automatic</option><option>32</option><option>64</option>
            <option>128</option><option>256</option><option>512</option><option>1024</option></select></div>
        <div style="flex:1 1 150px"><label for="tbRoute">Picture held</label>
          <select id="tbRoute"><option value="direct">Made as it prints</option>
            <option value="memory">In memory first</option><option value="storage">In storage (flash) first</option></select></div>
      </div>
      <div class="row">
        <div style="flex:1 1 180px"><label for="tbCmd">Printer command first</label><select id="tbCmd"></select></div>
        <label class="chk"><input type="checkbox" id="tbTail" checked> White tail</label>
        <label class="chk"><input type="checkbox" id="tbCut" checked> Cut</label>
      </div>
      <label class="chk"><input type="checkbox" id="tbStopOn"> Stop sending after
        <input id="tbStopKB" type="number" min="1" max="2048" value="20" style="width:80px"> KB</label>
      <label class="chk" id="tbRiskRow" style="display:none"><input type="checkbox" id="tbRisk">
        I understand the printer may need switching off and on</label>
      <div class="meta" id="tbCmdNote" style="display:none">A printer that obeys a darkness command may keep it
        as its own setting; its utility puts it back.</div>
      <div class="row" style="margin-top:14px">
        <button id="tbRun">Run test</button>
        <button class="ghost" id="tbStop" style="flex:0 0 auto">Stop after this print</button>
      </div>
      <div class="meta" id="tbState" style="margin-top:8px">Idle.</div>
      <div class="meta" id="tbMem"></div>
      <div style="overflow-x:auto"><table id="tbResults"></table></div>
      <div class="row" style="margin-top:10px">
        <a id="tbCsv" href="/api/bench/log.csv" style="flex:0 0 auto;align-self:center">Download all results (CSV)</a>
        <button class="ghost" id="tbClear" style="flex:0 0 auto">Clear results</button>
      </div>
    </details>`;

  const PRESETS = {
    P1:  { pattern: 'ruled', coverage: 30, mm: 50 },
    P2:  { pattern: 'ruled', coverage: 30, mm: 400 },
    P3:  { pattern: 'ruled', coverage: 30, mm: 200, tail: false },
    P4:  { pattern: 'ruled', coverage: 30, mm: 300, chunk: 64 },
    P5:  { pattern: 'grey', coverage: 50, mm: 200 },
    P6:  { pattern: 'grey', coverage: 50, mm: 25, command: 1 },
    P7:  { pattern: 'grey', coverage: 50, mm: 1000, gap: 0 },
    P10: { pattern: 'solid', coverage: 100, mm: 100, repeats: 10, gap: -1 },
    P11: { pattern: 'ruled', coverage: 30, mm: 200, stopAfterKB: 20 },
    M1:  { pattern: 'ruled', coverage: 30, mm: 171, route: 'memory' },
    M4:  { pattern: 'ruled', coverage: 30, mm: 910, route: 'storage' },
    X2:  { pattern: 'ruled', coverage: 30, mm: 1000, route: 'memory' }
  };
  const BASE = { pattern: 'ruled', coverage: 30, mm: 200, width: 100, repeats: 1, gap: -1, chunk: 0,
                 route: 'direct', command: 0, tail: true, cut: true, stopAfterKB: 0 };
  let timer = null, running = false;

  const kb = n => (n / 1024).toFixed(n < 10240 ? 1 : 0) + ' KB';
  const secs = ms => ms ? (ms / 1000).toFixed(1) + ' s' : '–';
  function show(p) {
    el('tbPattern').value = p.pattern; el('tbCov').value = p.coverage; el('tbMm').value = p.mm;
    el('tbWidth').value = String(p.width); el('tbRep').value = p.repeats; el('tbGap').value = String(p.gap);
    el('tbChunk').value = String(p.chunk); el('tbRoute').value = p.route; el('tbCmd').value = String(p.command);
    el('tbTail').checked = p.tail; el('tbCut').checked = p.cut;
    el('tbStopOn').checked = p.stopAfterKB > 0; if (p.stopAfterKB) el('tbStopKB').value = p.stopAfterKB;
    el('tbRisk').checked = false; notes();
  }
  function notes() {
    el('tbRiskRow').style.display = el('tbStopOn').checked ? 'flex' : 'none';
    el('tbCmdNote').style.display = +el('tbCmd').value ? 'block' : 'none';
    el('tbCov').disabled = el('tbPattern').value === 'solid';
  }
  function params() {
    return { pattern: el('tbPattern').value, coverage: +el('tbCov').value, mm: +el('tbMm').value,
      width: +el('tbWidth').value, repeats: +el('tbRep').value, gap: +el('tbGap').value,
      chunk: +el('tbChunk').value, route: el('tbRoute').value, command: +el('tbCmd').value,
      tail: el('tbTail').checked, cut: el('tbCut').checked,
      stopAfterKB: el('tbStopOn').checked ? +el('tbStopKB').value : 0, risk: el('tbRisk').checked };
  }
  function paint(s) {
    running = s.running;
    el('tbRun').disabled = running; el('tbStop').disabled = !running; el('tbClear').disabled = running;
    el('tbState').textContent = running
      ? 'Test ' + s.run + ', print ' + Math.max(1, s.rep) + ' of ' + s.repeats + ': ' + s.phase
        + (s.total ? ' (' + kb(s.sent) + ' of ' + kb(s.total) + ')' : '') + '.'
      : 'Idle.';
    const m = s.memory || {};
    el('tbMem').textContent = 'Memory free ' + kb(m.free || 0) + ', largest block ' + kb(m.largest || 0)
      + (m.iram ? ', IRAM ' + kb(m.iram) : '')
      + (m.psramFree != null ? ', PSRAM ' + kb(m.psramFree) : '')
      + ' · storage free ' + kb(m.storageFree || 0) + '.';
    const rows = (s.results || []).map(r =>
      '<tr class="' + (r.ok ? '' : 'bad') + '"><td>' + r.run + '.' + r.rep + '</td><td>' + r.pattern + ' ' + r.coverage
      + '%</td><td class="r">' + r.mm + ' mm</td><td class="r">' + r.chunk + '</td><td>' + r.route
      + '</td><td class="r">' + r.kbps + '</td><td class="r">' + r.longestMs + ' ms @ ' + r.longestAtMm
      + ' mm</td><td class="r">' + secs(r.printedMs) + '</td><td>' + String(r.result).replace(/</g, '&lt;') + '</td></tr>');
    el('tbResults').innerHTML = rows.length
      ? '<tr><th>Test</th><th>Pattern</th><th>Length</th><th>Rows/cmd</th><th>Held</th><th>KB/s</th>'
        + '<th>Longest wait</th><th>Printed in</th><th>Result</th></tr>' + rows.join('')
      : '';
  }
  async function poll() {
    clearTimeout(timer); timer = null;
    const d = el('testbench');
    if (!d || !d.open) return;
    try { paint(await (await fetch('/api/bench', { cache: 'no-store' })).json()); } catch (e) {}
    timer = setTimeout(poll, running ? 1000 : 5000);
  }
  async function send(path, body) {
    const r = await fetch(path, { method: 'POST', headers: { 'Content-Type': 'application/json' },
                                  body: JSON.stringify(body || {}) });
    const j = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(j.error || ('HTTP ' + r.status));
    return j;
  }

  document.addEventListener('DOMContentLoaded', () => {
    const slot = el('featureSettings');
    if (!slot || window.REMOTE) return;
    slot.insertAdjacentHTML('beforeend', SECTION);
    el('testbench').addEventListener('toggle', () => { if (el('testbench').open) loadCommands().then(poll); });
    el('tbPreset').onchange = () => { const p = PRESETS[el('tbPreset').value]; if (p) show(Object.assign({}, BASE, p)); };
    ['tbStopOn', 'tbCmd', 'tbPattern'].forEach(id => el(id).addEventListener('change', notes));
    el('tbRun').onclick = async () => {
      try {
        const j = await send('/api/bench/run', params());
        window.toast && window.toast('test ' + j.run + ' started');
        running = true; poll();
      } catch (e) { window.toast ? window.toast(e.message, true) : alert(e.message); }
    };
    el('tbStop').onclick = async () => {
      try { await send('/api/bench/stop'); window.toast && window.toast('stopping after this print'); }
      catch (e) { window.toast && window.toast(e.message, true); }
    };
    el('tbCsv').onclick = e => {           // the preview has no file to give
      if (location.protocol === 'file:') { e.preventDefault(); window.toast && window.toast('the download works on the printer'); }
    };
    el('tbClear').onclick = async () => {
      try { await send('/api/bench/clear'); poll(); window.toast && window.toast('results cleared'); }
      catch (e) { window.toast && window.toast(e.message, true); }
    };
  });
  let commandsLoaded = false;
  async function loadCommands() {
    if (commandsLoaded) return;
    try {
      const s = await (await fetch('/api/bench', { cache: 'no-store' })).json();
      el('tbCmd').innerHTML = (s.commands || ['none']).map((c, i) => '<option value="' + i + '">' + c + '</option>').join('');
      commandsLoaded = true; paint(s);
    } catch (e) {}
  }
})();
</script>
<!--/home-only-->
)HTML";
