#pragma once

#include <Arduino.h>

// Calibration & Pin Mapping page served at "/" and as the captive-portal landing page.
// Talks to the /api/* endpoints in servo-calibration.ino; every call returns
// the full state, so the page just re-renders from each response.
const char calibration_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <title>Sesame Servo Calibration</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    * { box-sizing: border-box; }
    body { margin: 0; padding: 12px; font-family: sans-serif; background: #111; color: #eee; }
    h1 { font-size: 20px; margin: 0 0 8px; }
    .tabs { display: flex; gap: 8px; margin-bottom: 10px; }
    .tabs button { flex: 1; background: #1c1c1c; color: #bbb; border: 1px solid #333; padding: 10px; font-weight: bold; }
    .tabs button.active { background: #2e4053; color: #fff; border-color: #5dade2; }
    .note { color: #999; font-size: 13px; margin: 0 0 10px; }
    .bar { display: flex; flex-wrap: wrap; gap: 8px; align-items: end; background: #1c1c1c;
           padding: 10px; border-radius: 8px; margin-bottom: 10px; }
    .bar label { display: flex; flex-direction: column; font-size: 12px; color: #aaa; }
    .bar input { width: 64px; padding: 6px; background: #222; color: #eee; border: 1px solid #444; border-radius: 4px; }
    .pill { margin-left: auto; font-size: 13px; padding: 6px 10px; border-radius: 999px; background: #222; color: #bbb; }
    .pill.ok { background: #194d33; color: #7dcea0; }
    .pill.warn { background: #5c3a14; color: #f5b041; }
    #msg { min-height: 20px; font-size: 14px; margin-bottom: 10px; }
    #msg.warn { color: #f5b041; }
    #msg.ok { color: #7dcea0; }
    .hidden { display: none; }
    .grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(260px, 1fr)); gap: 10px; }
    .card { background: #1c1c1c; border-radius: 8px; padding: 10px; border: 2px solid transparent; }
    .card.mapped { border-color: #1e8449; }
    .card.dup { border-color: #f5b041; }
    .card.sweeping { border-color: #5dade2; }
    .card.detached { opacity: 0.65; }
    .hd { display: flex; justify-content: space-between; align-items: baseline; }
    .hd b { font-size: 18px; }
    .sub { color: #999; font-size: 12px; }
    .ang { font-size: 28px; margin: 6px 0 2px; }
    .info { font-size: 13px; color: #bbb; }
    .info .pos { color: #7dcea0; }
    .info .neg { color: #f1948a; }
    input[type=range] { width: 100%; margin: 10px 0; }
    select { width: 100%; margin-top: 8px; padding: 9px 8px; font-size: 14px;
             background: #222; color: #eee; border: 1px solid #444; border-radius: 5px; }
    .row { display: flex; gap: 6px; margin-top: 6px; }
    .row button { flex: 1; }
    button { padding: 9px 10px; font-size: 14px; background: #2e4053; color: #eee; border: 0; border-radius: 5px; cursor: pointer; }
    button:active { background: #3d566e; }
    button:disabled { opacity: 0.45; cursor: not-allowed; }
    button.zero, button.test { background: #1e8449; }
    button.stop { background: #922b21; }
    .out { background: #1c1c1c; border-radius: 8px; padding: 10px; margin-top: 10px; }
    .out .sub { margin-bottom: 6px; }
    textarea { width: 100%; height: 48px; background: #222; color: #eee; border: 1px solid #444;
               border-radius: 4px; font-family: monospace; font-size: 13px; padding: 6px; resize: none; }
    .subout { margin-top: 12px; padding-top: 10px; border-top: 1px solid #333; }
  </style>
</head>
<body>
  <h1>Sesame Servo Tool</h1>

  <div class="tabs">
    <button id="btnTabCal" class="active">Calibration</button>
    <button id="btnTabMap">Pin Mapping</button>
  </div>

  <div id="msg"></div>

  <div id="tab-cal">
    <p class="note">Angles are the last commanded values. The servos have no position feedback.</p>

    <div class="bar">
      <button id="stand">Stand all</button>
      <label>Sweep min<input id="smin" type="number" value="0" min="0" max="180"></label>
      <label>Sweep max<input id="smax" type="number" value="180" min="0" max="180"></label>
      <label>Step&deg;<input id="sstep" type="number" value="2" min="1" max="45"></label>
      <label>Step ms<input id="sms" type="number" value="30" min="1" max="1000"></label>
    </div>

    <div class="grid" id="grid"></div>

    <div class="out">
      <div class="sub">Recorded subtrim. Paste into sesame-firmware-main.ino:</div>
      <textarea id="subtrim" readonly></textarea>
      <div class="row"><button id="copy">Copy</button></div>
    </div>
  </div>

  <div id="tab-map" class="hidden">
    <p class="note">Press Attach &amp; Test on each pin to see which motor moves, then select its servo name. When all 8 pins are assigned, the servoNames const is generated automatically.</p>

    <div class="bar">
      <button id="detachAll">Detach all</button>
      <button id="attachAll">Attach all</button>
      <button id="clearMap">Clear</button>
      <span id="mapStatus" class="pill">0 / 8 assigned</span>
    </div>

    <div class="grid" id="mapGrid"></div>

    <div class="out">
      <div id="mapHint" class="sub">Select a servo name for all 8 pins to auto-generate servoNames (0 / 8 assigned).</div>
      <textarea id="mapOut" readonly placeholder="const char* const servoNames[8] = {...};"></textarea>
      <div class="row"><button id="copyMap" disabled>Copy servoNames</button></div>

      <div id="pinsOutWrap" class="subout hidden">
        <div class="sub">Matching servoPins for sesame-firmware-main.ino (order: R1, R2, L1, L2, R4, R3, L3, L4):</div>
        <textarea id="pinsOut" readonly></textarea>
        <div class="row"><button id="copyPins">Copy servoPins</button></div>
      </div>
    </div>
  </div>

<script>
const SERVO_ORDER = ['R1', 'R2', 'L1', 'L2', 'R4', 'R3', 'L3', 'L4'];
const JOINT_BY_NAME = {
  R1: 'Front-right sweep', R2: 'Rear-right sweep',
  L1: 'Front-left sweep',  L2: 'Rear-left sweep',
  R4: 'Rear-right lift',   R3: 'Front-right lift',
  L3: 'Front-left lift',   L4: 'Rear-left lift'
};
const $ = id => document.getElementById(id);
let cards = [];
let mapCards = [];
let pinNumbers = [];
let pinSelections = Array(8).fill('');
let dragging = -1;
let busy = false;

function signed(v) { return (v >= 0 ? '+' : '') + v; }

function msg(text, cls) {
  const m = $('msg');
  m.textContent = text;
  m.className = cls || '';
}

function copyText(el) {
  if (!el.value) return;
  if (navigator.clipboard && window.isSecureContext) {
    navigator.clipboard.writeText(el.value).then(() => msg('Copied.', 'ok'));
  } else {
    el.select();
    document.execCommand('copy');
    msg('Copied.', 'ok');
  }
}

function switchTab(tab) {
  const isCal = tab === 'cal';
  $('tab-cal').classList.toggle('hidden', !isCal);
  $('tab-map').classList.toggle('hidden', isCal);
  $('btnTabCal').classList.toggle('active', isCal);
  $('btnTabMap').classList.toggle('active', !isCal);
}

function buildCal(servos) {
  const grid = $('grid');
  servos.forEach((s, i) => {
    const c = document.createElement('div');
    c.className = 'card';
    const joint = JOINT_BY_NAME[s.name] || '';
    c.innerHTML =
      '<div class="hd"><b>' + s.name + '</b><span class="sub">' + joint + ' &middot; Pin ' + s.pin + ' &middot; ' + i + '</span></div>' +
      '<div class="ang"><span class="a"></span>&deg;</div>' +
      '<div class="info">stand <span class="st"></span>&deg; &middot; offset <span class="off"></span> &middot; saved <span class="sv"></span></div>' +
      '<input type="range" min="0" max="180" step="1">' +
      '<div class="row"><button data-d="-10">-10</button><button data-d="-1">-1</button>' +
      '<button data-d="1">+1</button><button data-d="10">+10</button></div>' +
      '<div class="row"><button class="zero">Zero</button><button class="sweep">Sweep</button>' +
      '<button class="att">Detach</button></div>';
    const slider = c.querySelector('input');
    slider.addEventListener('pointerdown', () => { dragging = i; });
    slider.addEventListener('input', () => { c.querySelector('.a').textContent = slider.value; });
    slider.addEventListener('change', () => {
      dragging = -1;
      act('/api/set?ch=' + i + '&angle=' + slider.value);
    });
    c.querySelectorAll('[data-d]').forEach(b =>
      b.addEventListener('click', () => act('/api/jog?ch=' + i + '&d=' + b.dataset.d)));
    c.querySelector('.zero').addEventListener('click', () => act('/api/zero?ch=' + i, true));
    c.querySelector('.sweep').addEventListener('click', () => {
      if (c.classList.contains('sweeping')) { act('/api/sweep/stop'); return; }
      act('/api/sweep?ch=' + i + '&min=' + $('smin').value + '&max=' + $('smax').value +
          '&step=' + $('sstep').value + '&ms=' + $('sms').value);
    });
    c.querySelector('.att').addEventListener('click', () =>
      act('/api/attach?ch=' + i + '&on=' + (c.classList.contains('detached') ? 1 : 0)));
    grid.appendChild(c);
    cards.push(c);
  });
}

function buildMap(servos) {
  const grid = $('mapGrid');
  pinNumbers = servos.map(s => s.pin);
  servos.forEach((s, i) => {
    const c = document.createElement('div');
    c.className = 'card';
    let opts = '<option value="">-- Select servo --</option>';
    SERVO_ORDER.forEach(name => {
      opts += '<option value="' + name + '">' + name + ' - ' + JOINT_BY_NAME[name] + '</option>';
    });
    c.innerHTML =
      '<div class="hd"><b>Pin ' + s.pin + '</b><span class="sub">Index ' + i + ' &middot; <span class="stxt">Attached</span></span></div>' +
      '<div class="row"><button class="test">Attach &amp; Test</button><button class="att">Detach</button></div>' +
      '<select class="msel">' + opts + '</select>';
    c.querySelector('.test').addEventListener('click', () => act('/api/test?ch=' + i, true));
    c.querySelector('.att').addEventListener('click', () =>
      act('/api/attach?ch=' + i + '&on=' + (c.classList.contains('detached') ? 1 : 0)));
    const sel = c.querySelector('.msel');
    sel.addEventListener('change', () => {
      pinSelections[i] = sel.value;
      updateMapOutput();
    });
    grid.appendChild(c);
    mapCards.push(c);
  });
  updateMapOutput();
}

function updateMapOutput() {
  const counts = {};
  const usedBy = {};
  pinSelections.forEach((name, idx) => {
    if (!name) return;
    counts[name] = (counts[name] || 0) + 1;
    if (!usedBy[name]) usedBy[name] = [];
    usedBy[name].push('Pin ' + pinNumbers[idx]);
  });

  mapCards.forEach((c, i) => {
    const val = pinSelections[i];
    const isDup = val && counts[val] > 1;
    c.classList.toggle('dup', !!isDup);
    c.classList.toggle('mapped', !!(val && !isDup));
    const sel = c.querySelector('.msel');
    Array.from(sel.options).forEach(opt => {
      if (!opt.value) return;
      const base = opt.value + ' - ' + JOINT_BY_NAME[opt.value];
      const others = (usedBy[opt.value] || []).filter(p => p !== 'Pin ' + pinNumbers[i]);
      opt.textContent = others.length ? base + ' (' + others.join(', ') + ')' : base;
    });
  });

  const filled = pinSelections.filter(Boolean).length;
  const dups = Object.keys(counts).filter(k => counts[k] > 1);
  const status = $('mapStatus');
  const hint = $('mapHint');
  const out = $('mapOut');
  const copyBtn = $('copyMap');
  const pinsWrap = $('pinsOutWrap');

  if (dups.length) {
    status.textContent = 'Duplicate: ' + dups.join(', ');
    status.className = 'pill warn';
    hint.textContent = 'Each servo name can only be used once. Fix duplicate: ' + dups.join(', ') + '.';
    out.value = '';
    copyBtn.disabled = true;
    pinsWrap.classList.add('hidden');
  } else if (filled < 8) {
    status.textContent = filled + ' / 8 assigned';
    status.className = 'pill';
    hint.textContent = 'Select a servo name for all 8 pins to auto-generate servoNames (' + filled + ' / 8 assigned).';
    out.value = '';
    copyBtn.disabled = true;
    pinsWrap.classList.add('hidden');
  } else {
    status.textContent = '8 / 8 ready';
    status.className = 'pill ok';
    hint.textContent = 'Generated servoNames const. Paste into servo-calibration.ino and sesame-firmware-main.ino:';
    out.value = 'const char* const servoNames[8] = {"' + pinSelections.join('", "') + '"};';
    copyBtn.disabled = false;

    const pinByName = {};
    pinSelections.forEach((name, idx) => { pinByName[name] = pinNumbers[idx]; });
    const orderedPins = SERVO_ORDER.map(name => pinByName[name]);
    $('pinsOut').value = 'const int servoPins[8] = {' + orderedPins.join(', ') + '};';
    pinsWrap.classList.remove('hidden');
  }
}

function render(state) {
  if (!state.servos) return;
  if (!cards.length) buildCal(state.servos);
  if (!mapCards.length) buildMap(state.servos);

  state.servos.forEach((s, i) => {
    const c = cards[i];
    const sweeping = state.sweep && state.sweep.active && state.sweep.ch === i;
    c.classList.toggle('sweeping', sweeping);
    c.classList.toggle('detached', !s.attached);
    if (dragging !== i) {
      c.querySelector('.a').textContent = s.angle;
      c.querySelector('input').value = s.angle;
    }
    c.querySelector('.st').textContent = s.stand;
    const off = c.querySelector('.off');
    off.textContent = signed(s.offset);
    off.className = 'off ' + (s.offset > 0 ? 'pos' : s.offset < 0 ? 'neg' : '');
    c.querySelector('.sv').textContent = signed(s.saved);
    const sw = c.querySelector('.sweep');
    sw.textContent = sweeping ? 'Stop' : 'Sweep';
    sw.classList.toggle('stop', sweeping);
    c.querySelector('.att').textContent = s.attached ? 'Detach' : 'Attach';

    const mc = mapCards[i];
    const testing = state.test && state.test.active && state.test.ch === i;
    mc.classList.toggle('sweeping', testing);
    mc.classList.toggle('detached', !s.attached);
    mc.querySelector('.stxt').textContent = s.attached ? 'Attached' : 'Detached';
    mc.querySelector('.test').textContent = testing ? 'Testing...' : 'Attach & Test';
    mc.querySelector('.att').textContent = s.attached ? 'Detach' : 'Attach';
  });
  if (document.activeElement !== $('subtrim')) $('subtrim').value = state.subtrim;
}

async function call(path) {
  const r = await fetch(path);
  return r.json();
}

async function act(path, reportOk) {
  try {
    const state = await call(path);
    render(state);
    if (state.error) msg(state.error, 'warn');
    else if (state.warnings && state.warnings.length) msg(state.warnings.join(' '), 'warn');
    else if (reportOk && state.message) msg(state.message, 'ok');
    else msg('');
  } catch (e) {
    msg('No response from the robot. Check that you are on its Wi-Fi.', 'warn');
  }
}

async function poll() {
  if (busy) return;
  busy = true;
  try { render(await call('/api/state')); } catch (e) {}
  busy = false;
}

$('btnTabCal').addEventListener('click', () => switchTab('cal'));
$('btnTabMap').addEventListener('click', () => switchTab('map'));
$('stand').addEventListener('click', () => act('/api/stand'));
$('detachAll').addEventListener('click', () => act('/api/attach/all?on=0', true));
$('attachAll').addEventListener('click', () => act('/api/attach/all?on=1', true));
$('clearMap').addEventListener('click', () => {
  pinSelections = Array(8).fill('');
  mapCards.forEach(c => { c.querySelector('.msel').value = ''; });
  updateMapOutput();
  msg('');
});
$('copy').addEventListener('click', () => copyText($('subtrim')));
$('copyMap').addEventListener('click', () => copyText($('mapOut')));
$('copyPins').addEventListener('click', () => copyText($('pinsOut')));

poll();
setInterval(poll, 500);
</script>
</body>
</html>
)rawliteral";
