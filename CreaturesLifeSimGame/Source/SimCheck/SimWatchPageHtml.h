// The fixed parts of the watch page. The run's data goes between the head and
// the style. Everything is in the one file: no library and no network.
// Each part stays under 16,000 characters, the most one piece of text may
// hold in every compiler.

#pragma once

constexpr const char* WatchPageHead = R"PAGE(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Wembit watch</title>
<script type="application/json" id="data">
)PAGE";

constexpr const char* WatchPageStyle = R"PAGE(</script>
<style>
:root {
  color-scheme: light;
  --page: #f9f9f9; --surface: #ffffff; --ink: #191919; --ink2: #666666;
  --grid: #e7e7e7; --axis: #c2c2c2; --ring: rgba(11,11,11,0.10);
  --blue: #257de0; --orange: #f47230; --track: #cce3fd; --wash: rgba(37,125,224,0.10);
  --neg: 236,70,71; --pos: 37,125,224; --mid: #efefef;
  --night: 60,60,80;
}
@media (prefers-color-scheme: dark) {
  :root {
    color-scheme: dark;
    --page: #0b0b0b; --surface: #191919; --ink: #efefef; --ink2: #9c9c9c;
    --grid: #303030; --axis: #474747; --ring: rgba(255,255,255,0.10);
    --blue: #338ced; --orange: #e76624; --track: #0e3d7e; --wash: rgba(51,140,237,0.12);
    --neg: 235,98,99; --pos: 51,140,237; --mid: #383838;
    --night: 0,0,0;
  }
}
* { box-sizing: border-box; }
body { margin: 0; background: var(--page); color: var(--ink); font: 14px/1.45 system-ui, -apple-system, "Segoe UI", sans-serif; }
main { max-width: 1240px; margin: 0 auto; padding: 20px 16px 48px; }
h1 { font-size: 22px; font-weight: 600; margin: 0; }
h2 { font-size: 15px; font-weight: 600; margin: 0 0 2px; }
p.sub { margin: 0 0 12px; color: var(--ink2); }
.card { background: var(--surface); border: 1px solid var(--ring); border-radius: 8px; padding: 14px 16px; min-width: 0; }
.row { display: grid; gap: 14px; margin-top: 14px; }
.map { grid-template-columns: minmax(0, 2fr) minmax(280px, 1fr); }
.two { grid-template-columns: minmax(0, 1fr) minmax(0, 1fr); }
@media (max-width: 860px) { .map, .two { grid-template-columns: minmax(0, 1fr); } }
.time { position: sticky; top: 0; z-index: 5; display: flex; gap: 10px; align-items: center; flex-wrap: wrap;
  background: var(--page); padding: 10px 0; margin-top: 8px; border-bottom: 1px solid var(--grid); }
.time input[type=range] { flex: 1 1 260px; accent-color: var(--blue); min-width: 0; }
.time output { min-width: 11ch; font-variant-numeric: tabular-nums; }
button, select { font: inherit; color: var(--ink); background: var(--surface); border: 1px solid var(--axis); border-radius: 6px; padding: 5px 12px; }
button { min-width: 5.5em; cursor: pointer; }
button:focus-visible, select:focus-visible, input:focus-visible, [tabindex]:focus-visible { outline: 2px solid var(--blue); outline-offset: 2px; }
canvas { display: block; width: 100%; }
.legend { display: flex; flex-wrap: wrap; gap: 4px 16px; margin-top: 8px; color: var(--ink2); }
.legend i { display: inline-block; width: 10px; height: 10px; border-radius: 50%; margin-right: 6px; vertical-align: -1px; }
.bars { display: grid; grid-template-columns: max-content 1fr 3.2em; gap: 8px 10px; align-items: center; }
.bars .t { height: 10px; border-radius: 4px; background: var(--track); overflow: hidden; }
.bars .t div { height: 100%; background: var(--blue); border-radius: 0 4px 4px 0; }
.bars .n { text-align: right; font-variant-numeric: tabular-nums; }
.now { margin: 14px 0 0; padding-top: 12px; border-top: 1px solid var(--grid); min-height: 4.6em; }
.small { display: grid; grid-template-columns: repeat(auto-fill, minmax(210px, 1fr)); gap: 14px; }
.small figure { margin: 0; min-width: 0; }
.small figcaption { display: flex; justify-content: space-between; gap: 8px; }
.small figcaption b { font-weight: 600; font-variant-numeric: tabular-nums; }
.scroll { overflow: auto; max-height: 330px; }
table { border-collapse: collapse; width: 100%; }
th { text-align: left; font-weight: 500; color: var(--ink2); position: sticky; top: 0; background: var(--surface); }
th, td { padding: 4px 10px 4px 0; border-bottom: 1px solid var(--grid); vertical-align: top; }
td.n, th.n { text-align: right; font-variant-numeric: tabular-nums; }
td.h { white-space: nowrap; font-variant-numeric: tabular-nums; color: var(--ink2); }
tr.on td { background: var(--wash); }
.brain td { padding: 1px; border: 0; }
.brain td.s { padding-right: 10px; white-space: nowrap; }
.brain th { padding: 0 2px 4px; text-align: center; font-size: 12px; z-index: 1; }
.brain .c { height: 20px; min-width: 40px; border-radius: 3px; background: var(--mid); }
.brain .c:hover { outline: 2px solid var(--ink2); }
.gene { position: relative; height: 14px; min-width: 130px; }
.gene::before { content: ""; position: absolute; left: 0; right: 0; top: 6px; height: 2px; background: var(--grid); }
.gene i { position: absolute; top: 2px; width: 10px; height: 10px; margin-left: -5px; border-radius: 50%; background: var(--blue); border: 2px solid var(--surface); box-sizing: content-box; margin-top: -2px; }
.gene s { position: absolute; top: 1px; width: 2px; height: 12px; margin-left: -1px; background: var(--ink2); }
.gene s.f { height: 6px; top: 7px; } .gene s.m { height: 6px; top: 1px; }
#tip { position: fixed; z-index: 9; pointer-events: none; display: none; background: var(--surface); border: 1px solid var(--axis); border-radius: 6px; padding: 6px 9px; max-width: 280px; box-shadow: 0 2px 10px rgba(0,0,0,0.18); }
#tip b { display: block; }
#tip span { color: var(--ink2); }
label.check { color: var(--ink2); display: inline-flex; gap: 6px; align-items: center; margin-bottom: 8px; }
</style>
</head>
)PAGE";

constexpr const char* WatchPageBody = R"PAGE(<body>
<main>
<h1 id="title">Wembit watch</h1>
<p class="sub" id="who"></p>
<div class="time" role="group" aria-label="Time">
  <button id="play">Play</button>
  <select id="speed" aria-label="Speed">
    <option value="20">20 times normal speed</option>
    <option value="60" selected>60 times normal speed</option>
    <option value="300">300 times normal speed</option>
    <option value="1200">1,200 times normal speed</option>
  </select>
  <input type="range" id="slide" min="0" value="0" aria-label="Moment of the run">
  <output id="clock"></output>
</div>

<div class="row map">
  <section class="card">
    <h2>The valley</h2>
    <p class="sub">Each area from above. A darker area has less light.</p>
    <canvas id="valley" role="img" aria-label="Map of the valley with every wembit and all the food in it"></canvas>
    <div class="legend">
      <span><i style="background:var(--blue)"></i>Wembit, with a ring round the one followed</span>
      <span><i style="background:var(--orange)"></i>Fruit and food</span>
      <span><i style="background:var(--ink2)"></i>Everything else, by name</span>
    </div>
  </section>
  <section class="card">
    <h2>What it feels</h2>
    <p class="sub">The six drives at this moment, 0 to 100.</p>
    <div class="bars" id="drives"></div>
    <p class="now"><span class="sub">What it is doing</span><br><span id="doing"></span></p>
  </section>
</div>

<section class="card row">
  <div>
    <h2>Its chemistry</h2>
    <p class="sub">All twelve chemicals over the run, each from 0 to 100. The number is the level at this moment.</p>
    <div class="small" id="chem"></div>
  </div>
</section>

<div class="row two">
  <section class="card">
    <h2>Why it did what it did</h2>
    <p class="sub">One line each time it turned to something else, with the scores its brain gave.</p>
    <div class="scroll" id="logbox" tabindex="0"><table><tbody id="log"></tbody></table></div>
  </section>
  <section class="card">
    <h2>What happened in the valley</h2>
    <label class="check"><input type="checkbox" id="onlybig" checked> Big moments only</label>
    <div class="scroll" id="eventbox" tabindex="0"><table><tbody id="events"></tbody></table></div>
  </section>
</div>

<section class="card row">
  <div>
    <h2>Its brain at the end</h2>
    <p class="sub">Each row is a situation it knows. Blue speaks for the act and red against it, and a stronger color is a stronger pull.</p>
    <label class="check"><input type="checkbox" id="allcells"> Show the faint ones too</label>
    <div class="scroll" style="max-height:460px" tabindex="0"><table class="brain" id="brain"></table></div>
  </div>
</section>

<div class="row two">
  <section class="card">
    <h2>The words it knows</h2>
    <p class="sub" id="nowords"></p>
    <div class="scroll" tabindex="0"><table id="words"></table></div>
  </section>
  <section class="card">
    <h2>The areas at this moment</h2>
    <p class="sub">Light and smells, 0 to 100.</p>
    <div class="scroll" tabindex="0"><table id="areas"></table></div>
  </section>
</div>

<section class="card row">
  <div>
    <h2>The valley, hour by hour</h2>
    <p class="sub" id="nohours"></p>
    <div class="small" id="world"></div>
  </div>
</section>

<section class="card row">
  <div>
    <h2>Its genes</h2>
    <p class="sub" id="genenote"></p>
    <label class="check"><input type="checkbox" id="allgenes"> Show every gene</label>
    <div class="scroll" style="max-height:460px" tabindex="0"><table id="genes"></table></div>
  </div>
</section>
</main>
<div id="tip" role="status"></div>
)PAGE";

constexpr const char* WatchPageScript = R"PAGE(<script>
"use strict";
const D = JSON.parse(document.getElementById("data").textContent);
const $ = id => document.getElementById(id);
const el = (tag, text, cls) => { const e = document.createElement(tag); if (text !== undefined) e.textContent = text; if (cls) e.className = cls; return e; };
const ink = name => getComputedStyle(document.documentElement).getPropertyValue(name).trim();
const words = s => s.replace(/([a-z])([A-Z])/g, "$1 $2").toLowerCase().replace(/^./, c => c.toUpperCase());
const clock = h => { const s = Math.round(h * 3600), p = n => String(n).padStart(2, "0"); return Math.floor(s / 3600) + ":" + p(Math.floor(s / 60) % 60) + ":" + p(s % 60); };
const F = D.frames, last = F.length - 1, hourOf = i => F[i][0];
const start = hourOf(0), end = Math.max(hourOf(last), start + 1e-9);
let at = 0;

// ---- The tip shown under the pointer ----
const tip = $("tip");
function showTip(x, y, value, label) {
  tip.replaceChildren(el("b", value), el("span", label));
  tip.style.display = "block";
  const w = tip.offsetWidth, h = tip.offsetHeight;
  tip.style.left = Math.min(x + 14, innerWidth - w - 8) + "px";
  tip.style.top = (y + 18 + h > innerHeight ? y - h - 12 : y + 18) + "px";
}
const hideTip = () => { tip.style.display = "none"; };

// ---- Who it is ----
const A = D.about, name = A.name || "Wembit " + A.id;
$("title").textContent = name;
document.title = name + " on the wembit watch";
$("who").textContent = (A.female ? "Female" : "Male") + ", " + A.stage.toLowerCase() + " at the end, " + A.age.toFixed(1) + " hours old"
  + (A.dead ? ", and dead" : "") + ". " + (A.mother >= 0 ? "Child of " + A.mother + " and " + A.father + ". " : "Put into the valley, so it has no parents. ")
  + (A.children === 1 ? "1 child" : A.children + " children") + ". This run is " + (end - start).toFixed(1) + " hours of play.";

// ---- A canvas that is sharp on any screen ----
function sharp(canvas, height) {
  const w = canvas.clientWidth, r = devicePixelRatio || 1;
  if (canvas.width !== Math.round(w * r) || canvas.height !== Math.round(height * r)) {
    canvas.width = Math.round(w * r); canvas.height = Math.round(height * r); canvas.style.height = height + "px";
  }
  const c = canvas.getContext("2d");
  c.setTransform(r, 0, 0, r, 0, 0);
  c.clearRect(0, 0, w, height);
  return [c, w, height];
}

// ---- The valley ----
const box = D.areas.reduce((b, a) => [Math.min(b[0], a[0] - a[2]), Math.min(b[1], a[1] - a[3]), Math.max(b[2], a[0] + a[2]), Math.max(b[3], a[1] + a[3])], [1e9, 1e9, -1e9, -1e9]);
const foodKinds = new Set(["Food", "Fruit"].map(k => D.kinds.indexOf(k)));
const spots = [];
function drawValley() {
  const canvas = $("valley"), wide = box[2] - box[0] + 2, tall = box[3] - box[1] + 2;
  const s0 = canvas.clientWidth / wide;
  const [c, w, h] = sharp(canvas, Math.max(140, s0 * tall));
  const s = Math.min(w / wide, h / tall), X = x => (x - box[0] + 1) * s, Y = y => h - (y - box[1] + 1) * s;
  const frame = F[at], font = "11px system-ui, sans-serif";
  spots.length = 0;
  D.areas.forEach((a, i) => {
    c.fillStyle = ink("--page");
    c.fillRect(X(a[0] - a[2]), Y(a[1] + a[3]), 2 * a[2] * s, 2 * a[3] * s);
    c.fillStyle = "rgba(" + ink("--night") + "," + (0.5 * (1 - frame[3][i][0] / 100)).toFixed(3) + ")";
    c.fillRect(X(a[0] - a[2]), Y(a[1] + a[3]), 2 * a[2] * s, 2 * a[3] * s);
    c.strokeStyle = ink("--axis"); c.lineWidth = 1;
    c.strokeRect(X(a[0] - a[2]), Y(a[1] + a[3]), 2 * a[2] * s, 2 * a[3] * s);
  });
  c.strokeStyle = ink("--surface"); c.lineWidth = 4;
  for (const l of D.links) {
    c.beginPath();
    if (l[3]) { c.moveTo(X(l[0]), Y(l[1] - l[2])); c.lineTo(X(l[0]), Y(l[1] + l[2])); }
    else { c.moveTo(X(l[0] - l[2]), Y(l[1])); c.lineTo(X(l[0] + l[2]), Y(l[1])); }
    c.stroke();
  }
  c.font = font; c.textAlign = "center"; c.textBaseline = "middle";
  const thing = (kind, x, y) => {
    if (foodKinds.has(kind)) { c.fillStyle = ink("--orange"); c.beginPath(); c.arc(x, y, 3, 0, 7); c.fill(); }
    else { c.fillStyle = ink("--ink2"); c.fillText(D.kinds[kind], x, y); }
    spots.push([x, y, words(D.kinds[kind]), "in the valley"]);
  };
  for (const o of D.fixed) thing(o[0], X(o[1] / 10), Y(o[2] / 10));
  for (const o of frame[2]) thing(o[0], X(o[1] / 10), Y(o[2] / 10));
  for (const b of frame[1]) {
    const x = X(b[1] / 10), y = Y(b[2] / 10), r = b[5] === 0 ? 4 : 5.5, mine = b[0] === A.id;
    c.fillStyle = b[4] < 0 ? ink("--axis") : ink("--blue");
    c.strokeStyle = ink("--surface"); c.lineWidth = 2;
    c.beginPath(); c.arc(x, y, r, 0, 7); c.stroke(); c.fill();
    c.strokeStyle = ink("--ink"); c.lineWidth = 1.5;
    if (b[4] >= 0) { c.beginPath(); c.moveTo(x, y); c.lineTo(x + Math.cos(b[3] / 100) * (r + 4), y - Math.sin(b[3] / 100) * (r + 4)); c.stroke(); }
    if (mine) { c.beginPath(); c.arc(x, y, r + 6, 0, 7); c.stroke(); }
    spots.push([x, y, mine ? name : "Wembit " + b[0], b[4] < 0 ? "dead" : D.actions[b[4]].toLowerCase()]);
  }
}
$("valley").addEventListener("pointermove", e => {
  const r = e.target.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
  let best = null, near = 18;
  for (const p of spots) { const d = Math.hypot(p[0] - x, p[1] - y); if (d <= near) { near = d; best = p; } }
  if (best) showTip(e.clientX, e.clientY, best[2], best[3]); else hideTip();
});
$("valley").addEventListener("pointerleave", hideTip);
)PAGE";

constexpr const char* WatchPageScriptTwo = R"PAGE(
// ---- One small line graph, with a cross line where the pointer is ----
function smallGraph(home, title, xs, ys, top, show, live) {
  const fig = el("figure"), cap = el("figcaption"), value = el("b", ""), canvas = el("canvas");
  cap.append(el("span", title), value); fig.append(cap, canvas); home.append(fig);
  canvas.setAttribute("role", "img"); canvas.setAttribute("aria-label", title + " over the run");
  const x0 = xs[0], x1 = Math.max(xs[xs.length - 1], x0 + 1e-9), pad = 5;
  let over = -1;
  const H = 64;
  const draw = () => {
    const [c, w, h] = sharp(canvas, H), X = x => pad + (x - x0) / (x1 - x0) * (w - 2 * pad), Y = y => h - pad - y / top * (h - 2 * pad);
    c.lineWidth = 1; c.strokeStyle = ink("--grid"); c.beginPath(); c.moveTo(0, Y(top)); c.lineTo(w, Y(top)); c.stroke();
    c.strokeStyle = ink("--axis"); c.beginPath(); c.moveTo(0, Y(0)); c.lineTo(w, Y(0)); c.stroke();
    c.strokeStyle = ink("--blue"); c.lineWidth = 2; c.lineJoin = "round"; c.beginPath();
    let open = false;
    ys.forEach((y, i) => { if (y === null) { open = false; return; } if (open) c.lineTo(X(xs[i]), Y(y)); else c.moveTo(X(xs[i]), Y(y)); open = true; });
    c.stroke();
    const mark = over >= 0 ? over : live ? at : xs.length - 1;
    if (over >= 0 || live) { c.strokeStyle = ink("--ink2"); c.lineWidth = 1; c.beginPath(); c.moveTo(X(xs[mark]), 0); c.lineTo(X(xs[mark]), h); c.stroke(); }
    if (ys[mark] !== null) {
      c.fillStyle = ink("--blue"); c.strokeStyle = ink("--surface"); c.lineWidth = 2;
      c.beginPath(); c.arc(X(xs[mark]), Y(ys[mark]), 4, 0, 7); c.stroke(); c.fill();
    }
    value.textContent = ys[mark] === null ? "" : show(ys[mark]);
  };
  canvas.addEventListener("pointermove", e => {
    const r = canvas.getBoundingClientRect(), want = x0 + (e.clientX - r.left - pad) / (r.width - 2 * pad) * (x1 - x0);
    let lo = 0, hi = xs.length - 1;
    while (hi - lo > 1) { const m = (lo + hi) >> 1; if (xs[m] < want) lo = m; else hi = m; }
    over = Math.abs(xs[lo] - want) < Math.abs(xs[hi] - want) ? lo : hi;
    draw();
    showTip(e.clientX, e.clientY, ys[over] === null ? "No reading" : show(ys[over]), title + " at " + clock(xs[over]));
  });
  canvas.addEventListener("pointerleave", () => { over = -1; hideTip(); draw(); });
  if (live) canvas.addEventListener("click", () => { if (over >= 0) go(over); });
  return draw;
}

// ---- Drives and chemistry ----
const hundred = v => String(Math.round(v / 10));
const driveNames = ["Hunger", "Tiredness", "Pain", "Boredom", "Fear", "UrgeToMate"], driveAt = driveNames.map(n => D.chemicals.indexOf(n));
const fills = driveNames.map(n => {
  const track = el("div", undefined, "t"), fill = el("div"), number = el("span", "", "n");
  track.append(fill); $("drives").append(el("span", words(n)), track, number);
  return [fill, number];
});
const times = F.map(f => f[0]);
const live = D.chemicals.map((n, i) => smallGraph($("chem"), words(n), times, D.body.map(b => b ? b[i] : null), 1000, hundred, true));

// ---- Lists that follow the time ----
function list(home, rows, make) {
  const made = rows.map(r => { const tr = el("tr"); make(tr, r); home.append(tr); return tr; });
  let on = -1;
  return hour => {
    let lo = -1, hi = rows.length;
    while (hi - lo > 1) { const m = (lo + hi) >> 1; if (rows[m][0] <= hour + 1e-6) lo = m; else hi = m; }
    if (lo === on) return lo;
    if (on >= 0) made[on].classList.remove("on");
    on = lo;
    if (on >= 0) { made[on].classList.add("on"); const b = home.closest(".scroll"); b.scrollTop = made[on].offsetTop - b.clientHeight / 2; }
    return lo;
  };
}
const followLog = list($("log"), D.decisions, (tr, r) => tr.append(el("td", clock(r[0]), "h"), el("td", r[1])));
let followEvents;
const who = i => i === A.id ? name : i >= 0 ? "Wembit " + i : "The caretaker";
const causes = { 1: "of hunger", 2: "of its hurts", 3: "of old age" };
const story = e => e[4] === "Died" ? who(e[2]) + " died " + (causes[Math.round(e[6])] || "") : e[4] === "Hatched" ? who(e[2]) + " hatched"
  + (e[3] >= 0 ? ", child of " + who(e[3]) : "") : who(e[2]) + ": " + words(e[4]).toLowerCase() + (e[3] >= 0 ? " with " + who(e[3]) : "") + (e[5] ? " (" + e[5] + ")" : "");
function fillEvents() {
  $("events").replaceChildren();
  const rows = D.events.filter(e => e[1] || !$("onlybig").checked);
  if (!rows.length) { const tr = el("tr"); tr.append(el("td", "Nothing of note in this run.")); $("events").append(tr); }
  followEvents = list($("events"), rows, (tr, e) => tr.append(el("td", clock(e[0]), "h"), el("td", story(e))));
}
$("onlybig").addEventListener("change", () => { fillEvents(); followEvents(hourOf(at)); });
fillEvents();

// ---- Tables ----
const headRow = (table, names, numberFrom) => { const tr = el("tr"); names.forEach((n, i) => tr.append(el("th", n, i >= numberFrom ? "n" : ""))); table.append(tr); };
function fillBrain() {
  const t = $("brain"); t.replaceChildren();
  headRow(t, [""].concat(D.actions), 99);
  const strength = r => Math.max(...r.slice(4).map(Math.abs));
  D.brain.slice().sort((a, b) => strength(b) - strength(a)).filter(r => $("allcells").checked || strength(r) >= 10).forEach(r => {
    const tr = el("tr"), title = (r[0] === "anything" ? "Whatever it feels" : words(r[0])) + (r[1] === "anything" ? "" : ", looking at " + words(r[1]).toLowerCase());
    tr.append(el("td", title + (r[3] ? " (born with it)" : ""), "s"));
    r.slice(4).forEach((v, i) => {
      const td = el("td"), cell = el("div", undefined, "c"), much = Math.min(1, Math.abs(v) / 100);
      if (much >= 0.03) cell.style.background = "rgba(" + ink(v > 0 ? "--pos" : "--neg") + "," + (0.15 + 0.85 * much).toFixed(2) + ")";
      cell.addEventListener("pointermove", e => showTip(e.clientX, e.clientY, (v / 100).toFixed(2), D.actions[i] + ". " + title));
      cell.addEventListener("pointerleave", hideTip);
      td.setAttribute("aria-label", D.actions[i] + " " + (v / 100).toFixed(2)); td.append(cell); tr.append(td);
    });
    t.append(tr);
  });
}
$("allcells").addEventListener("change", fillBrain);
fillBrain();

$("nowords").textContent = D.words.length ? "How surely each is tied to its meaning, 0 to 1." : "It has not learned any.";
if (D.words.length) headRow($("words"), ["Word", "Means", "Tie", "Heard", "Said"], 2);
for (const w of D.words) { const tr = el("tr"); tr.append(el("td", w[0]), el("td", words(w[1])), el("td", w[2].toFixed(2), "n"), el("td", w[4], "n"), el("td", w[5], "n")); $("words").append(tr); }

headRow($("areas"), ["Area", "Light", "Food", "Fruit", "Wembits", "Hazards"], 1);
const areaCells = D.areas.map((a, i) => { const tr = el("tr"), cells = [0, 1, 2, 3, 4].map(() => el("td", "", "n")); tr.append(el("td", "Area " + i), ...cells); $("areas").append(tr); return cells; });

const parents = D.genes.some(g => g[2] !== null || g[3] !== null);
$("genenote").textContent = !D.genes.length ? "It was made without a genome." : parents
  ? "The dot is its own value within the range that gene allows. The mark above the line is its mother's, and the mark below is its father's."
  : "The dot is its own value within the range that gene allows. Its parents are not in the valley, so theirs are not shown.";
function fillGenes() {
  const t = $("genes"); t.replaceChildren();
  headRow(t, ["Gene", "Within its range", "Its own", "Mother", "Father"], 2);
  const all = $("allgenes").checked || !parents, num = v => v === null ? "" : String(Number(v.toPrecision(3)));
  D.genes.filter(g => all || g[1] !== g[2] || g[1] !== g[3]).forEach(g => {
    const tr = el("tr"), td = el("td"), line = el("div", undefined, "gene"), put = (tag, v, cls) => { if (v === null) return; const m = el(tag, undefined, cls); m.style.left = 100 * Math.min(1, Math.max(0, (v - g[4]) / (g[5] - g[4] || 1))) + "%"; line.append(m); };
    put("s", g[2], "m"); put("s", g[3], "f"); put("i", g[1]);
    td.append(line); tr.append(el("td", g[0].includes(":") ? g[0] : words(g[0])), td, el("td", num(g[1]), "n"), el("td", num(g[2]), "n"), el("td", num(g[3]), "n")); t.append(tr);
  });
}
$("allgenes").addEventListener("change", fillGenes);
$("allgenes").parentElement.style.display = parents ? "" : "none";
fillGenes();

// ---- The valley, hour by hour ----
const steady = [];
$("nohours").textContent = D.hours.length > 1 ? "One reading for each hour since the valley began." : "This needs a run of at least two hours.";
if (D.hours.length > 1) [["Wembits living", 1], ["Eggs", 2], ["Fruit and food lying about", 3], ["Hatched in the hour", 4], ["Mean energy", 5]].forEach(([title, i]) => {
  const ys = D.hours.map(h => i === 5 ? h[i] * 100 : h[i]);
  steady.push(smallGraph($("world"), title, D.hours.map(h => h[0]), ys, i === 5 ? 100 : Math.max(1, ...ys), v => String(Math.round(v)), false));
});

// ---- Time ----
const slide = $("slide");
slide.max = last;
function go(i) {
  at = Math.max(0, Math.min(last, Math.round(i)));
  slide.value = at;
  $("clock").textContent = clock(hourOf(at));
  const b = D.body[at];
  fills.forEach(([fill, number], k) => { const v = b ? b[driveAt[k]] : 0; fill.style.width = v / 10 + "%"; number.textContent = b ? hundred(v) : ""; });
  drawValley(); live.forEach(d => d());
  const line = followLog(hourOf(at)); followEvents(hourOf(at));
  $("doing").textContent = !b ? "It has died." : line >= 0 ? D.decisions[line][1] : "Nothing yet.";
  F[at][3].forEach((a, k) => a.forEach((v, j) => { areaCells[k][j].textContent = v; }));
}
slide.addEventListener("input", () => { stop(); go(+slide.value); });
let playing = false, before = 0, hour = start;
function stop() { playing = false; $("play").textContent = "Play"; }
function step(now) {
  if (!playing) return;
  hour += (now - before) / 3600000 * +$("speed").value; before = now;
  let i = at; while (i < last && hourOf(i + 1) <= hour) ++i;
  if (i !== at) go(i);
  if (at >= last) stop(); else requestAnimationFrame(step);
}
$("play").addEventListener("click", () => {
  if (playing) return stop();
  if (at >= last) go(0);
  playing = true; $("play").textContent = "Pause"; hour = hourOf(at); before = performance.now(); requestAnimationFrame(step);
});
const redraw = () => { go(at); steady.forEach(d => d()); fillBrain(); };
addEventListener("resize", redraw);
matchMedia("(prefers-color-scheme: dark)").addEventListener("change", redraw);
go(0); steady.forEach(d => d());
</script>
</body>
</html>
)PAGE";
