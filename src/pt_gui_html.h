// Generated from gui/index.html by tools/embed_gui.py. Edit the page, not this file.
#pragma once
static const char *const ptGuiHtml =
R"PTHTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Patter</title>
<style>
:root{--lane:#f9fcfd;--sel:#e1edf7;--bg:#d9e6ec;--page:#e6eff3;--card:#f3f8fa;--raised:#ffffff;--line:#c4d5de;--ink:#1d3545;--dim:#557083;--faint:#9fb3bf;
  --pill:#1f3a4d;--onpill:#ffffff;--echo:#4a86ad;--pitch:#3f9a97;--space:#6f7bbd;--tap:#3f6f94;--rain:#3f86c2;--smooth:#2f9e8f;--spec:#8a6fbd;--lock:#d9892b;--warn:#b8641f}
*{box-sizing:border-box}
html,body{margin:0;height:100%;overflow:hidden;background:var(--bg);color:var(--ink);font:12px/1.35 -apple-system,BlinkMacSystemFont,"Segoe UI",Helvetica,Arial,sans-serif;user-select:none;-webkit-user-select:none}
#app{position:absolute;left:0;top:0;width:1280px;height:940px;transform-origin:0 0;display:flex;flex-direction:column;padding:10px 14px 6px;gap:8px;
  background:repeating-linear-gradient(103deg,transparent 0 46px,rgba(63,134,194,.045) 46px 47px),var(--bg)}
.row{display:flex;align-items:center;gap:8px}
.col{display:flex;flex-direction:column;gap:6px}
.sp{flex:1}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px}
.ttl{font-style:italic;letter-spacing:.16em;font-weight:600;font-size:12px;color:var(--ink)}
.hint{color:var(--dim);font-size:11px}
.lbl{font-size:10px;letter-spacing:.12em;color:var(--dim);font-weight:800}
.new{background:var(--lock);color:var(--onlock,#fff);font-size:9.5px;font-weight:800;border-radius:4px;padding:1px 5px;letter-spacing:.04em}
.btn{white-space:nowrap;height:26px;padding:0 10px;border-radius:7px;border:1px solid var(--line);background:var(--raised);color:var(--ink);font:inherit;font-weight:700;cursor:pointer}
.btn:hover{border-color:var(--faint)}
.btn.on{background:var(--pill);border-color:var(--pill);color:var(--onpill)}
.btn.sm{height:20px;padding:0 7px;font-size:11px}
.btn.rec.on{background:#c94444;border-color:#c94444}
.btn.lock.on{background:var(--lock);border-color:var(--lock);color:var(--onlock,#fff)}
.ib{width:26px;height:26px;border-radius:7px;border:1px solid var(--line);background:var(--raised);color:var(--ink);display:inline-flex;align-items:center;justify-content:center;padding:0;font:inherit;font-size:14px;cursor:pointer}
.ib:hover{border-color:var(--faint)}
.bar .ib{width:23px;height:22px;border-color:var(--fgline,rgba(255,255,255,.55));background:rgba(255,255,255,.15);color:var(--fg,#fff);font-size:13px}
.seg{display:inline-flex;border:1px solid var(--line);border-radius:7px;overflow:hidden;background:var(--raised)}
.seg button{white-space:nowrap;height:24px;padding:0 8px;border:0;background:transparent;color:var(--dim);font:inherit;font-weight:700;cursor:pointer;border-right:1px solid var(--line)}
.seg button:last-child{border-right:0}
.seg button.on{background:var(--pill);color:var(--onpill)}
.seg.sm button{height:18px;padding:0 6px;font-size:10.5px}
.bar .seg{border-color:var(--fgline,rgba(255,255,255,.55));background:rgba(255,255,255,.12)}
.bar .seg button{color:var(--fg,#fff);border-color:var(--fgline,rgba(255,255,255,.4));height:20px;padding:0 7px;font-size:11px}
.bar .seg button.on{background:var(--fg,#fff);color:var(--bgc,#1d3545)} /* v0.4.7: the bar's own colours (dark skins had white on white) */
.knob{display:flex;flex-direction:column;align-items:center;gap:1px;width:58px;cursor:ns-resize;position:relative}
.knob svg{display:block}
.knob .kl{font-size:10.5px;color:var(--dim);font-style:italic;white-space:nowrap;max-width:100%;overflow:hidden;text-overflow:ellipsis}
.knob .kv{font-size:10px;color:var(--onpill);background:var(--pill);border-radius:5px;padding:1px 5px;white-space:nowrap;min-height:15px;font-weight:700}
.knob.big{gap:3px}.knob.big .kl{font-size:12px}.knob.big .kv{font-size:11.5px;padding:2px 7px}
.knob.locked .kv{background:var(--lock)}
.knob.learn .kl{color:var(--warn);font-weight:700}
.knob .mapped{position:absolute;top:0;right:6px;width:6px;height:6px;border-radius:50%;background:var(--warn);display:none}
.knob.hasmap .mapped{display:block}
.knob.dialing{outline:2px dashed var(--rain);outline-offset:2px;border-radius:8px}
#dial{position:absolute;left:50%;top:58px;transform:translateX(-50%);z-index:62;background:var(--pill);color:var(--onpill);border-radius:10px;padding:7px 12px;display:none;align-items:center;gap:10px;box-shadow:0 10px 26px rgba(0,30,50,.3);font-weight:700}
#dial button{height:22px;border-radius:6px;border:1px solid rgba(255,255,255,.5);background:transparent;color:inherit;font:inherit;font-weight:700;cursor:pointer;padding:0 8px}
.knob .lk{position:absolute;top:0;left:5px;font-size:8px;display:none;font-weight:900}
.knob.lockable .lk{display:block;color:var(--faint)}
.knob.haslock .lk{color:var(--lock)}
.toggle{height:24px;padding:0 9px;border-radius:7px;border:1px solid var(--line);background:var(--raised);color:var(--dim);font:inherit;font-weight:800;cursor:pointer;font-size:11px;display:inline-flex;align-items:center;gap:6px;white-space:nowrap}
.toggle::before{content:"";width:7px;height:7px;border-radius:50%;background:var(--faint)}
.toggle.on{color:var(--ink);border-color:var(--pill)}
.toggle.on::before{background:var(--smooth)}
.toggle.sm{height:19px;font-size:10.5px;padding:0 7px}
#head{height:50px;border-radius:12px;border:1px solid var(--line);background:var(--card);padding:0 10px 0 12px;gap:7px;flex:none}
#head .btn{padding:0 9px}#head .slot{padding:0 7px}#head>*{flex:none}
#presets{display:flex;align-items:center;gap:4px;flex:1 1 0!important;min-width:0}#presetBtn{flex:1 1 0;min-width:0;max-width:260px;text-align:left;overflow:hidden;text-overflow:ellipsis} /* takes what is left, so nothing in the header can be pushed out */
.logo{font-size:24px;font-weight:800;font-style:italic;letter-spacing:.01em;display:flex;align-items:center;gap:7px}
.slot{min-width:32px;padding:0 8px;height:30px;border-radius:8px;border:1px solid var(--line);background:var(--raised);color:var(--dim);font:inherit;font-weight:800;cursor:pointer;position:relative}
.slot.on{background:var(--pill);color:var(--onpill);border-color:var(--pill)}
.slot.playing::after{content:"";position:absolute;left:50%;bottom:-5px;width:6px;height:6px;margin-left:-3px;border-radius:50%;background:var(--smooth)}
#patCard{padding:8px 12px;display:flex;flex-direction:column;gap:6px;flex:none}
#ed{width:100%;height:178px;display:block;border-radius:9px;background:var(--lane);border:1px solid var(--line);cursor:crosshair}
.parts{display:grid;grid-template-columns:214px minmax(0,1fr) 572px;gap:8px;flex:none;min-height:212px} /* v0.4.3: the same height with or without a tap selected, so nothing below jumps */
.part{display:flex;flex-direction:column;overflow:hidden}
.part .bar{height:28px;display:flex;align-items:center;gap:6px;padding:0 6px 0 10px;color:var(--fg,#fff);flex:none}
.part .bar .ttl{color:var(--fg,#fff)}
.part .body{padding:6px 8px;display:flex;flex-direction:column;gap:5px;flex:1}
.knobs{display:flex;flex-wrap:wrap;gap:4px 0;align-items:flex-start}
.prow{display:flex;align-items:center;gap:6px}
.pblock{width:118px;flex:none;display:flex;flex-direction:column;gap:3px;align-items:flex-start}
#filterRow{padding:5px 10px;display:flex;align-items:center;gap:8px;flex:none}
#tabs{height:36px;padding:0 8px;display:flex;align-items:center;gap:3px;border-radius:12px;background:var(--card);border:1px solid var(--line);flex:none}
#tabs .tab{height:27px;padding:0 8px;white-space:nowrap;border:0;border-radius:7px;background:transparent;font:inherit;font-weight:600;color:var(--dim);cursor:pointer}
#tabs .tab.on{color:var(--ink);font-style:italic;font-weight:800;background:var(--raised)}
#page{flex:1;min-height:0;display:flex;gap:8px}
#page>.card>.row:first-child{min-height:26px;flex:none}
#page>.card{padding:8px 12px 10px;display:flex;flex-direction:column;gap:7px;min-width:0}
#foot{height:18px;flex:none}
#menu{position:absolute;z-index:50;background:var(--raised);border:1px solid var(--faint);border-radius:9px;padding:4px;box-shadow:0 12px 30px rgba(0,30,50,.25);display:none;min-width:150px;max-height:520px;overflow:auto}
#menu div{padding:5px 10px;border-radius:6px;cursor:pointer;white-space:nowrap}
#menu div:hover{background:var(--page)}
#menu div.sep{height:1px;padding:0;margin:4px 2px;background:var(--line);cursor:default}
#menu div.dis{color:var(--faint);cursor:default}
#menu div.head{font-weight:800;color:var(--dim);cursor:default;font-size:10.5px;letter-spacing:.1em}
#menu div small{color:var(--dim);margin-left:8px}
#pop{position:absolute;z-index:55;background:var(--raised);border:1px solid var(--faint);border-radius:11px;box-shadow:0 14px 34px rgba(0,30,50,.28);display:none;padding:8px}
#toast{position:absolute;left:50%;bottom:34px;transform:translateX(-50%);background:var(--pill);color:#fff;border-radius:9px;padding:7px 14px;opacity:0;transition:opacity .25s;pointer-events:none;z-index:60}
.modrow{display:grid;grid-template-columns:14px 132px 150px minmax(0,1fr);gap:6px;align-items:center}
.bip{height:20px;border-radius:6px;background:var(--raised);border:1px solid var(--line);position:relative;cursor:ew-resize}
.bip i{position:absolute;top:2px;bottom:2px;background:var(--echo);border-radius:4px;opacity:.75}
.bip b{position:absolute;top:0;bottom:0;width:2px;background:var(--smooth)}
.bip span{position:absolute;right:6px;top:2px;font-size:10.5px;color:var(--ink);font-weight:700}
.sslot{min-width:0;min-height:40px;border-radius:8px;border:1px dashed var(--line);background:transparent;color:var(--faint);font:inherit;font-weight:800;cursor:pointer;display:flex;flex-direction:column;align-items:stretch;text-align:left;gap:3px;padding:5px 7px}
.sslot canvas{width:100%;height:0;flex:1 1 0;min-height:0}
.sslot.full{border-style:solid;background:var(--raised);color:var(--ink)}
.sslot.loaded{border-color:var(--echo);border-width:2px}
.sslot.playing{background:var(--sel);border-color:var(--smooth);border-width:2px}
.sstep{height:100%;min-width:0;min-height:30px;max-height:64px;border-radius:6px;border:1px solid var(--line);background:var(--raised);color:var(--ink);font:inherit;font-weight:800;cursor:pointer;position:relative;overflow:hidden;padding:0}
.sstep.blank{color:var(--faint)}
.sstep.off{opacity:.3}
.sstep.now{outline:2px solid var(--smooth);outline-offset:1px}
.sstep i{position:absolute;left:0;bottom:0;height:3px;background:var(--echo)}
.rs{height:30px;border-radius:7px;border:1px solid var(--line);background:var(--raised);color:var(--ink);font:inherit;font-weight:700;font-size:11.5px;cursor:pointer;text-align:left;padding:0 8px;white-space:nowrap;overflow:hidden}
.rs:hover{border-color:var(--warn)}
.rs.big{border-color:#d8a274;color:#7a3f0f}
.chip{height:28px;border-radius:7px;border:1px solid var(--line);background:var(--raised);color:var(--dim);font:inherit;font-weight:700;font-size:11.5px;cursor:pointer;white-space:nowrap}
.chip.on{border-color:var(--rain);background:var(--sel);color:var(--ink)}
.srcb{height:32px;border-radius:8px;border:1px solid var(--line);background:var(--raised);color:var(--ink);font:inherit;font-weight:700;font-size:11.5px;cursor:pointer}
.srcb.rain{background:var(--rain);border-color:var(--rain);color:#fff}
.notes{display:flex;gap:2px;flex-wrap:nowrap}
.notes button{height:22px;min-width:19px;padding:0 3px;border-radius:5px;border:1px solid var(--line);background:var(--raised);color:var(--ink);font:inherit;font-weight:800;font-size:10.5px;cursor:pointer}
.notes button.on{background:var(--lock);border-color:var(--lock);color:var(--onlock,#fff)}
.notes button.out{color:var(--dim)}
.fitem{display:flex;align-items:center;gap:9px;padding:4px 8px;border-radius:7px;cursor:pointer}
.fitem:hover{background:var(--page)}
.fitem.on{background:var(--sel);font-weight:800}
.fgrp{font-size:10px;letter-spacing:.13em;color:var(--dim);font-weight:800;padding:7px 8px 2px}
.shape{display:flex;flex-direction:column;align-items:center;gap:2px;cursor:pointer;font-size:10px;width:92px;text-align:center}
.shape canvas{border-radius:6px;border:1px solid var(--line);background:#fff}
.shape.on canvas{border:2px solid var(--pill)}
#about{position:absol)PTHTML"
R"PTHTML(ute;inset:90px 200px;z-index:70;background:var(--card);border:1px solid var(--faint);border-radius:14px;box-shadow:0 20px 50px rgba(0,30,50,.35);padding:18px 22px;display:none;flex-direction:column;gap:10px}
#about pre{flex:1;margin:0;overflow:auto;white-space:pre-wrap;font:11px/1.45 ui-monospace,Menlo,Consolas,monospace;color:var(--ink);background:var(--raised);border-radius:9px;padding:12px}
canvas.view{border-radius:10px;border:1px solid var(--line);background:var(--raised);display:block}
input[type=range]{accent-color:var(--rain)}
#opts{position:absolute;left:14px;bottom:30px;z-index:58;width:350px;background:var(--raised);border:1px solid var(--faint);border-radius:12px;box-shadow:0 14px 34px rgba(0,30,50,.28);padding:12px 14px;display:none;flex-direction:column;gap:9px}
#opts .sw{flex:1;height:26px;border-radius:7px;cursor:pointer;padding:0;border:1px solid var(--line)}
#opts .sw.on{border:2px solid var(--lock)}
.frz.on{background:var(--rain);border-color:var(--rain);color:#fff}
.wbar{position:relative;height:14px;background:var(--raised);border:1px solid var(--line);border-radius:7px;overflow:hidden;cursor:ew-resize}
.wbar i{position:absolute;left:0;top:0;bottom:0;background:var(--line)}
.wbar b{position:absolute;left:0;top:3px;height:6px;background:var(--tap);border-radius:3px}
.meter{height:8px;border-radius:4px;background:var(--line);overflow:hidden}
.meter i{display:block;height:100%;background:var(--rain)}
</style>
</head>
<body>
<div id="app">
  <div id="head" class="row">
    <div class="logo"><svg width="17" height="23" viewBox="0 0 18 24" aria-hidden="true"><path d="M9 1 C9 1 1 11 1 16 a8 8 0 0 0 16 0 C17 11 9 1 9 1z" fill="#3f86c2"/><path d="M5 16 a4 4 0 0 0 4 4" stroke="#fff" stroke-width="1.6" fill="none" opacity=".8"/></svg>Patter</div>
    <div class="row" id="slots" style="gap:4px" title="Chance of: Sleet, Ice, Hail or Snow, at the chance set"></div>
    <div id="presets"><button class="btn" id="prevP" aria-label="Previous preset">‹</button><button class="btn" id="presetBtn">Init ▾</button><button class="btn" id="nextP" aria-label="Next preset">›</button>
      <button class="ib" id="diceP" title="A random sound" aria-label="A random sound">⚄</button><button class="btn" id="saveP">Save</button></div>
    <button class="btn" id="undoBtn" title="Undo the last roll or reset">↶ Undo</button><button class="btn" id="resetBtn" title="Reset: everything, or just a part">↺ Reset ▾</button>
    <div class="row" id="weatherBox" style="gap:4px;padding-left:8px;border-left:1px solid var(--line)"></div>
    <button class="btn frz" id="freezeBtn" title="Freeze: the memory stops and loops; every tap keeps playing it (right-click: MIDI Learn)">❄ Freeze</button><button class="btn" id="freezeMore" style="padding:0 6px" title="Freeze settings">▾</button>
    <button class="btn" id="clearBtn" title="Empty the echoes">Clear</button>
  </div>
  <div class="card" id="patCard">
    <div class="row" style="gap:6px">
      <span class="ttl">PATTERN</span>
      <button class="btn" id="patMore" title="Roll, copy or clear this pattern">⋯</button>
      <span class="lbl">LENGTH</span><button class="btn" id="lenBtn" style="width:78px;text-align:left"></button>
      <span class="lbl">STEP</span><button class="btn" id="gridBtn" style="width:66px;text-align:left"></button>
      <span class="lbl">SPEED</span><span id="speedBox"></span><span class="hint" id="stepCount" style="white-space:nowrap"></span>
      <div class="sp"></div>
      <span class="hint">Notes</span><button class="btn" id="keyBtn" style="width:164px;text-align:left;overflow:hidden">C · Off ▾</button><button class="btn" id="followBtn" data-pop="1" title="Follow the input: listen for its key and tempo; related keys">● Follow</button>
      <div class="seg" id="drawSeg" title="Draw a melody across the pitch lane"><button data-m="">Edit</button><button data-m="pencil">✎ Draw</button><button data-m="line">Line</button></div>
      <button class="btn" id="tapPad" style="width:84px;font-weight:900;letter-spacing:.08em;overflow:hidden">TAP</button>
      <button class="btn rec" id="recBtn" style="width:76px;overflow:hidden">● Rec</button>
      <span id="tapStatus" style="display:none"></span>
    </div>
    <canvas id="ed"></canvas>
  </div>
  <div class="parts" id="parts"></div>
  <div class="card" id="filterRow"></div>
  <div id="tabs"></div>
  <div id="page"></div>
  <div class="row" id="foot"><span class="hint" id="ver" style="cursor:pointer;text-decoration:underline dotted" title="About Patter and its credits"></span><button class="btn sm" id="optBtn" style="height:18px;margin-left:6px">⚙ Options</button><span class="hint" id="hint" style="flex:1;text-align:center;white-space:nowrap;overflow:hidden;text-overflow:ellipsis"></span>
    <span class="hint" id="bpmShow"></span><span class="hint">Size</span><div class="seg sm" id="zoom"><button data-z="-">−</button><button data-z="+">+</button></div></div>
  <div id="menu"></div><div id="pop"></div><div id="toast"></div><div id="opts"></div><div id="dial"></div>
  <div id="about"><div class="row"><span class="ttl">ABOUT PATTER</span><div class="sp"></div><button class="btn" onclick="document.getElementById('about').style.display='none'">Close</button></div>
<pre>Patter, a tap delay for melodies. Copyright 2026 Otis Kanno. Free software under the GNU GPL v3.
Built in Gullay's shell (Gullay and Three's Company, Otis Kanno, GPL v3).

Credits
- Signalsmith Stretch and Signalsmith Linear (Smooth pitch): MIT licence (below).
- The filters: Surge Synth Team's sst-filters and sst-basic-blocks (GPL v3), with SIMDe (MIT); Gullay's Z-Plane.
- CHOW Tape Model (Tape): Jatin Chowdhury, GPL v3.
- Tapographic Delay factory patterns: 4ms Company / Matthias Puech, MIT licence.
- clap, clap-wrapper (MIT), VST3 SDK (MIT), Apple AudioUnitSDK (Apache 2.0).
- Spectral pitch, the Resonator and the Room are Patter's own.

Signalsmith Stretch / Signalsmith Linear licence:

MIT License

Copyright (c) 2022 Geraint Luff / Signalsmith Audio Ltd. (Signalsmith Stretch)
Copyright (c) 2025 Signalsmith Audio (Signalsmith Linear)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

The full texts of every licence are in THIRD_PARTY_LICENSES and LICENSE, beside the plugin's source.</pre></div>
</div>
<script>
'use strict';
const UNDO_MSG = /^(set|pat|curve|copy|taps|preset load|preset factory|preset init|factory|reset|snap recall|forecast new) /;
function post(m) { if (!S.undoing && (UNDO_MSG.test(m + ' '))) fileUndo(); try { if (window.chrome && window.chrome.webview) { window.chrome.webview.postMessage(m); return; } window.webkit.messageHandlers.tc.postMessage(m); } catch (e) {} }
const $ = (id) => document.getElementById(id);
function h(tag, attrs, ...kids) {
  const e = document.createElement(tag);
  for (const k in attrs || {}) { if (k === 'style') e.style.cssText = attrs[k]; else if (k.startsWith('on')) e[k] = attrs[k]; else if (k === 'text') e.textContent = attrs[k]; else e.setAttribute(k, attrs[k]); }
  for (const c of kids) if (c != null) e.append(c);
  return e;
}
const S = { params: {}, byName: {}, pats: [], factory: [], conds: [], slotEdit: 0, sel: -1, act: [], short: new Set(), pos: 0, playing: 0, learned: {}, armed: -1, mod: [],
  lockMode: false, locks: [], lockOf: {}, shapes: [], drops: [], dropHist: [], tab: 'character', presets: [], fpresets: [], wave: [], spec: [], snapPats: [], snapPat: -1,
  draw: '', names: true, wild: 0.4, chips: { Rhythm: 1, Melody: 1, Levels: 1, Space: 0, Filter: 0, Locks: 0, Droplet: 1, Character: 0 }, keepScale: true, keepCount: false, undo: [] };
const KIND = { pct: 0, db: 1, hz: 2, ms: 3, semis: 4, toggle: 5, int: 6, enum: 7, bip: 8, rate: 9, note: 10, plain: 11, cutoff: 12, bits: 13 };
const P = (name) => S.byName[name];
const binds = {};
function bind(p, fn) { if (!p) return; (binds[p.id] = binds[p.id] || []).push(fn); fn(); }
function fire(id) { (binds[id] || []).forEach((f) => f()); }
const stepped = (p) => p.kind === KIND.toggle || p.kind === KIND.int || p.kind === KIND.enum || p.kind === KIND.note;
function setParam(p, v) { if (!p) return; v = Math.max(p.min, Math.min(p.max, v)); if (stepped(p)) v = Math.round(v); p.v = v; p.t = fmt(p, v); post('set ' + p.id + ' ' + v); fire(p.id); }
function toast(t) { const e = $('toast'); e.textContent = t; e.style.opacity = 1; clearTimeout(toast.t); toast.t = setTimeout(() => (e.style.opacity = 0), 2000); }
const HINT = 'Double-click resets a knob · Shift-drag: fine · Right-click: MIDI Learn and locks · ⚄ randomizes a section · ↶ Undo and ↺ Reset at the top · Arrow keys move the selected tap';
function hint(t) { $('hint').textContent = t || HINT; }
const NN_SHARP = ['C', 'C♯', 'D', 'D♯', 'E', 'F', 'F♯', 'G', 'G♯', 'A', 'A♯', 'B'], NN_FLAT = ['C', 'D♭', 'D', 'E♭', 'E', 'F', 'G♭', 'G', 'A♭', 'A', 'B♭', 'B'];
let NN = NN_SHARP;
// ----- skins (v0.4): six, each Light and Dark; every colour in the window is one of these variables
const SKINS = [
  ['Rain', ['#d9e6ec', '#f3f8fa', '#c4d5de', '#1d3545', '#557083', '#4a86ad', '#3f9a97', '#3f6f94', '#3f86c2', '#d9892b', '#1f3a4d'], ['#131f27', '#1b2a34', '#2d4452', '#d7e5ed', '#8aa3b3', '#5b9bc8', '#5fb3b0', '#4f86b0', '#6fb0e0', '#e39b48', '#0c161c']],
  ['Moss', ['#dde6d6', '#f5f8f1', '#c6d3bb', '#23331f', '#637357', '#5b8a4a', '#7fa34c', '#3f6b3a', '#4f9a6a', '#c9763a', '#24351f'], ['#141c13', '#1c271b', '#33452f', '#dde8d6', '#93a689', '#7fb167', '#a9c46f', '#5d9455', '#6fbf8c', '#e08d4a', '#0d140c']],
  ['Thunder', ['#e1e2e4', '#f7f7f8', '#cfd1d5', '#1e2126', '#686d75', '#3d4450', '#6a7a8c', '#2b3038', '#4a5563', '#d4a800', '#1e2126'], ['#121315', '#1b1d20', '#30343a', '#e6e7ea', '#8e939b', '#9aa3b0', '#7d8ea3', '#5c6470', '#b8c0cc', '#ffd23f', '#08090a']],
  ['Dusk', ['#e3dcea', '#f8f5fb', '#d2c6df', '#2c2140', '#75688a', '#7a5aa8', '#b07aa8', '#5a4488', '#8a6bd0', '#e0905a', '#2c2140'], ['#19141f', '#231c2c', '#3b3048', '#e8e0f1', '#a397b4', '#a487d6', '#d096c6', '#7d63b4', '#b39af0', '#f0a46a', '#0f0b14']],
  ['Sea Glass', ['#d3ebea', '#f0fafa', '#b6dcda', '#13393a', '#4f7c7b', '#1f9a98', '#3fae9e', '#167073', '#22a7c4', '#ef7f5a', '#0f3536'], ['#0c1d1e', '#132a2b', '#224648', '#d4efee', '#84aeac', '#3cc4c1', '#66dcc8', '#2a9294', '#45c8e6', '#ff9673', '#061112']],
  ['Petrichor', ['#e6ded4', '#faf6f1', '#d8cbbb', '#33281f', '#7d6c5c', '#8a6a4f', '#6f9a8a', '#5e4a3a', '#4f86a6', '#c2552f', '#33281f'], ['#1c1712', '#26201a', '#40362c', '#efe6dc', '#ab9a88', '#c49a74', '#86b5a3', '#8a6c52', '#6aa7cc', '#e9774e', '#110d0a']],
];
const CV = {};
const mixHex = (a, b, t) => { const p = (x) => [1, 3, 5].map((i) => parseInt(x.substr(i, 2), 16)); const A = p(a), B = p(b); return '#' + A.map((v, i) => Math.round(v + (B[i] - v) * t).toString(16).padStart(2, '0')).join(''); };
const hexLum = (c) => { const v = [1, 3, 5].map((i) => parseInt(c.substr(i, 2), 16) / 255).map((x) => (x <= 0.03928 ? x / 12.92 : Math.pow((x + 0.055) / 1.055, 2.4))); return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2]; };
// a header bar: its colour, its )PTHTML"
R"PTHTML(text colour (by how light it is) and its line colour
function barStyle(col) { const m = /--([a-z]+)/.exec(col); const k = m ? m[1] : 'echo'; return 'background:' + col + ';--bgc:' + col + ';--fg:var(--on' + k + ',#fff);--fgline:var(--on' + k + 'line,rgba(255,255,255,.55))'; }
function applySkin() {
  const o = S.opts || [0, 0, 0], dark = o[2] === 1 || (o[2] === 2 && window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches);
  const [bg, card, line, ink, dim, echo, pitch, tap, rain, lock, pill] = SKINS[o[1] || 0][dark ? 2 : 1];
  const v = { bg, card, line, ink, dim, echo, pitch, tap, rain, lock, pill, page: mixHex(bg, card, 0.5), raised: dark ? mixHex(card, '#ffffff', 0.05) : '#ffffff', faint: mixHex(line, dim, 0.4),
    onpill: dark ? ink : '#ffffff', space: dark ? '#8f9be0' : '#6f7bbd', smooth: dark ? '#4cc0ae' : '#2f9e8f', spec: dark ? '#a98fe0' : '#8a6fbd', warn: dark ? '#e08a45' : '#b8641f',
    lane: dark ? mixHex(card, bg, 0.45) : mixHex(card, '#ffffff', 0.55), sel: mixHex(card, echo, dark ? 0.25 : 0.14) };
  for (const k in v) { document.documentElement.style.setProperty('--' + k, v[k]); CV[k] = v[k]; }
  ['echo', 'pitch', 'tap', 'rain', 'space', 'lock'].forEach((k) => { const c = v[k], L = hexLum(c), dk = L > 0.3; // a light bar takes dark text (white would fall under 3:1)
    document.documentElement.style.setProperty('--on' + k, dk ? '#10202a' : '#ffffff'); document.documentElement.style.setProperty('--on' + k + 'line', dk ? 'rgba(16,32,42,.4)' : 'rgba(255,255,255,.55)'); });
  NN = o[0] ? NN_FLAT : NN_SHARP;
}
applySkin();
const noteName = (n) => NN[((Math.round(n) % 12) + 12) % 12] + (Math.floor(Math.round(n) / 12) - 2);
const pcName = (n) => NN[((Math.round(n) % 12) + 12) % 12];
function fmt(p, v) {
  switch (p.kind) {
    case KIND.pct: return Math.round(v * 100) + ' %';
    case KIND.bip: return (v >= 0 ? '+' : '') + Math.round(v * 100) + ' %';
    case KIND.db: return p.name === 'Spectral Gate' && v <= -89.5 ? 'Off' : (v >= 0 ? '+' : '') + v.toFixed(1) + (p.name === 'Spectral Tilt' ? ' dB/oct' : ' dB');
    case KIND.hz: return v >= 1000 ? (v / 1000).toFixed(2) + ' kHz' : Math.round(v) + ' Hz';
    case KIND.rate: return v < 1 ? v.toFixed(2) + ' Hz' : v.toFixed(1) + ' Hz';
    case KIND.ms: return v >= 1000 ? (v / 1000).toFixed(2) + ' s' : Math.round(v) + ' ms';
    case KIND.cutoff: { const hz = 440 * Math.pow(2, v / 12); return hz >= 1000 ? (hz / 1000).toFixed(2) + ' kHz' : Math.round(hz) + ' Hz'; }
    case KIND.semis: return (v >= 0 ? '+' : '') + v.toFixed(2) + ' st';
    case KIND.bits: return v.toFixed(1) + ' bit';
    case KIND.toggle: return v >= 0.5 ? 'On' : 'Off';
    case KIND.enum: return (p.labels || [])[Math.round(v)] || '';
    case KIND.note: return noteName(v);
    case KIND.plain: return p.name === 'Fine Tune' ? (v >= 0 ? '+' : '') + Math.round(v) + ' ct' : p.name === 'Detune' ? '±' + Math.round(v) + ' ct' : v.toFixed(2);
    default: return p.t || String(Math.round(v));
  }
}

// ----- the scale (the window snaps pitches to it; the engine does too)
const SCALES = [[], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 8, 10], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 6, 7, 9, 11], [0, 2, 4, 5, 7, 9, 10], [0, 2, 3, 5, 7, 8, 11], [0, 2, 4, 7, 9], [0, 3, 5, 7, 10], [0, 3, 5, 6, 7, 10], [0, 2, 4, 6, 8, 10]];
const scaleNow = () => (P('Scale') ? Math.round(P('Scale').v) : 0);
const rootNow = () => (P('MIDI Root') ? Math.round(P('MIDI Root').v) : 60);
const inScale = (st) => { const sc = SCALES[scaleNow()]; if (!sc.length) return true; return sc.includes(((Math.round(st) % 12) + 12) % 12); };
function snapSt(st) { const sc = SCALES[scaleNow()]; st = Math.round(st); if (!sc.length) return st; const o = Math.floor(st / 12), w = st - 12 * o; let best = 0, bd = 99; for (const d of sc.concat([12])) if (Math.abs(d - w) < bd) bd = Math.abs(d - w), best = d; return 12 * o + best; }
function stepSt(st, dir) { st = Math.round(st); if (!SCALES[scaleNow()].length) return st + dir; let x = st; for (let k = 0; k < 13; ++k) { x += dir; if (inScale(x)) return x; } return st; }

// ----- menus and the pop-over
function openMenu(x, y, items) {
  const m = $('menu'); m.innerHTML = '';
  for (const it of items) {
    if (it === '-') { m.append(h('div', { class: 'sep' })); continue; }
    if (it.head) { m.append(h('div', { class: 'head', text: it.head })); continue; }
    const d = h('div', { class: it.disabled ? 'dis' : '' }, it.label, it.small ? h('small', { text: it.small }) : null);
    if (!it.disabled) d.onclick = (e) => { e.stopPropagation(); closeMenu(); it.fn(); };
    m.append(d);
  }
  placeAt(m, x, y);
}
function placeAt(m, x, y) {
  const app = $('app').getBoundingClientRect(), sc = app.width / 1280;
  m.style.display = 'block';
  let lx = (x - app.left) / sc, ly = (y - app.top) / sc;
  lx = Math.max(4, Math.min(lx, 1280 - m.offsetWidth - 6)); ly = Math.max(4, Math.min(ly, 940 - m.offsetHeight - 6));
  m.style.left = lx + 'px'; m.style.top = ly + 'px';
}
function closeMenu() { $('menu').style.display = 'none'; }
function openPop(el, content, below) { const p = $('pop'); p.innerHTML = ''; p.append(content); const r = el.getBoundingClientRect(); placeAt(p, r.left, below === false ? r.top : r.bottom + 4); }
function closePop() { $('pop').style.display = 'none'; S.popFilter = null; }
document.addEventListener('pointerdown', (e) => { if (!$('menu').contains(e.target)) closeMenu(); if (!$('pop').contains(e.target) && !(e.target.closest && e.target.closest('[data-pop]'))) closePop(); });
function menuFor(el, items) { const r = el.getBoundingClientRect(); openMenu(r.left, r.bottom + 2, items); }

// ----- patterns and locks
// a tap: [on, beats, nudge, semi, cents, mode, level, pan, filt, cutoff, reso, length, chance, cond, height, distance, {lock: value}, behind]
const curPat = () => S.pats[S.slotEdit] || { len: 4, grid: 4, taps: [] };
const selTap = () => curPat().taps[S.sel];
const lockIdx = (p) => (p && S.lockOf[p.id] != null ? S.lockOf[p.id] : -1);
const tapLock = (p) => { const t = selTap(), k = lockIdx(p); return t && k >= 0 && t[16] && t[16][k] != null ? t[16][k] : null; };
function setLock(p, v) { const t = selTap(), k = lockIdx(p); if (!t || k < 0) return; t[16] = t[16] || {}; t[16][k] = Math.max(p.min, Math.min(p.max, v)); sendPat(); drawEditor(); KNOBS.forEach((f) => f()); }
function clearLock(p) { const t = selTap(), k = lockIdx(p); if (!t || k < 0 || !t[16]) return; delete t[16][k]; sendPat(); drawEditor(); KNOBS.forEach((f) => f()); }
const locking = (p) => S.lockMode && S.sel >= 0 && lockIdx(p) >= 0;
const newTap = (beats) => [1, beats, 0, 0, 0, 0, 0.8, 0.5, 0, 2000, 0.2, 1, 1, 0, 0, 0, {}, 0, 1, 0, 0.3, 0, 0, 0, 0, 0.3, 0.5]; // 22-26 (v0.4.2): Space angle, width, move, speed, range // 18-21 (v0.4): ratchets (count, shape, fade), by semitone
const r4 = (x) => Math.round(x * 10000) / 10000;
function patMsg(slot) {
  const p = S.pats[slot];
  return 'pat ' + slot + ' ' + p.len + ' ' + p.grid + ' ' + p.taps.length + ' ' + p.taps.map((t) => { const l = t[16] || {}, ks = Object.keys(l);
    return t.slice(0, 16).map(r4).join(' ') + ' ' + (t[17] ? 1 : 0) + ' ' + ks.length + (ks.length ? ' ' + ks.map((k) => k + ' ' + r4(l[k])).join(' ') : '') +
      ' ' + Math.round(t[18] || 1) + ' ' + Math.round(t[19] || 0) + ' ' + r4(t[20] != null ? t[20] : 0.3) + ' ' + (t[21] ? 1 : 0) +
      ' ' + r4(t[22] || 0) + ' ' + r4(t[23] || 0) + ' ' + Math.round(t[24] || 0) + ' ' + r4(t[25] != null ? t[25] : 0.3) + ' ' + r4(t[26] != null ? t[26] : 0.5); }).join(' ');
}
function sendPat() { if (sendPat.t) return; sendPat.t = requestAnimationFrame(() => { sendPat.t = 0; post(patMsg(S.slotEdit)); }); }
function sortTaps(p) { const sel = S.sel >= 0 ? p.taps[S.sel] : null; p.taps.sort((a, b) => a[1] - b[1]); S.sel = sel ? p.taps.indexOf(sel) : -1; }
function afterTap() { showTap(); drawEditor(); sendPat(); KNOBS.forEach((f) => f()); paintSpace(); if (anySpectral() !== S.tabSpec) buildTabs(); }

// ----- undo (for the dice and the resets): the knobs and the eight patterns as they were
// ----- undo / redo (v0.4.3): every change is undoable. A gesture (click, drag, key, wheel) takes a picture of the
// state when it starts; its first real change (a parameter, a pattern, a curve, a preset ...) files that picture.
function snapState() { const v = {}; for (const id in S.params) v[id] = S.params[id].v; return { v, pats: JSON.stringify(S.pats), curves: JSON.stringify(S.curves || []) }; }
function pushUndo(st) { S.undo.push(st); if (S.undo.length > 64) S.undo.shift(); S.redo = []; }
function armUndo() { if (S.undoing) return; S.pendingUndo = snapState(); S.gestureFiled = false; }
function fileUndo() { if (S.undoing || S.gestureFiled) return; S.gestureFiled = true; pushUndo(S.pendingUndo || snapState()); S.pendingUndo = null; }
function remember() { fileUndo(); }
function restoreState(u) {
  S.undoing = true;
  try {
    for (const id in u.v) { const p = S.params[id]; if (p && p.v !== u.v[id]) setParam(p, u.v[id]); }
    const old = JSON.parse(u.pats); old.forEach((p, s) => { if (JSON.stringify(p) !== JSON.stringify(S.pats[s])) { S.pats[s] = p; post(patMsg(s)); } });
    if (u.curves) { const c = JSON.parse(u.curves); c.forEach((pts, i) => { if (JSON.stringify(pts) !== JSON.stringify((S.curves || [])[i])) { S.curves[i] = pts; sendCurve(i); } }); }
  } finally { S.undoing = false; }
  S.pendingUndo = null; S.gestureFiled = true;
  refreshEditor(); if (typeof buildPage === 'function') buildPage(); KNOBS.forEach((f) => f());
}
function undo() { const u = S.undo.pop(); if (!u) { toast('Nothing to undo'); return; } (S.redo = S.redo || []).push(snapState()); restoreState(u); toast('Undone'); }
function redo() { const u = (S.redo || []).pop(); if (!u) { toast('Nothing to redo'); return; } S.undo.push(snapState()); const keep = S.redo; restoreState(u); S.redo = keep; toast('Redone'); }

// ----- the panels' parameters, for their dice and resets
const LFO = (n) => ['LFO ' + n + ' Rate', 'LFO ' + n + ' Shape', 'LFO ' + n + ' Sync', 'LFO ' + n + ' Division'];
const GROUPS = {
  echoes: ['Mix', 'Feedback', 'Low Cut', 'High Cut', 'Climb'],
  pitch: ['Transpose', 'Pitch Depth', 'Fine Tune', 'Detune', 'Glide', 'Grain', 'Keep Formants'],
  resonator: ['Resonator', 'Resonator Model', 'Resonator Tuning', 'Resonator Tune', 'Resonator Decay', 'Resonator Bright', 'Resonator Spread', 'Resonator Drive', 'Resonator Mix', 'Resonator Place'],
  space: ['Pan', 'Spread', 'Space', 'Space Mix', 'Space Size', 'Orbit', 'Space Height', 'Head Size', 'Head Shadow', 'Room', 'Air', 'Orbit Sync', 'Orbit Bars'],
  filter: ['Filter', 'Filter Shape', 'Filter Place', 'Filter Cutoff', 'Filter Reso', 'Filter Morph', 'Filter Send', 'Filter Mix'],
  character: ['Tape', 'Tape Drive', 'Tape Saturation', 'Tape Bias', 'Memory Rate', 'Drive Type', 'Drive', 'Bits', 'Grit Rate', 'Grit Mix', 'Grit Tilt', 'Grit Noise', 'Grit Smooth', 'Rate Follows Time', 'Grit Place', 'Clarity Bits'],
  follower: ['Follower Listens To', 'Follower Channel', 'Follower Low Cut', 'Follower High Cut', 'Follower Attack', 'Follower Release', 'Follower Gain', 'Follower Threshold', 'Follower Mode', 'Follower Output', 'Duck', 'Duck Amount', 'Duck Release'],
  weather: ['Weather', 'Weather Curve', 'Weather Drift', 'Weather Drift Range', 'Weather Drift Every'],
  droplet: ['Droplet', 'Droplet Rate', 'Droplet Slew', 'Droplet Follow', 'Droplet Depth', 'Droplet Speed Spread', 'Droplet Share', 'Droplet Motion', 'Droplet Sync', 'Droplet Sync Rate', ...[1, 2, 3, 4, 5, 6, 7].flatMap((k) => ['Droplet ' + k + ' Target', 'Droplet ' + k + ' Amount'])],
  mod: ['Random Rate', ...[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16].flatMap((k) => ['Mod ' + k + ' Source', 'Mod ' + k + ' Target', 'Mod ' + k + ' Amount'])],
  lfos: [1, 2, 3].flatMap((n) => [...LFO(n), 'LFO ' + n + ' Phase', 'LFO ' + n + ' Smooth', 'LFO ' + n + ' Output']),
  snap: ['Snap Seq On', 'Snap Seq Rate', 'Snap Seq Length', 'Snap Seq Order', 'Snap Seq Glide', 'Snap Seq Blank)PTHTML"
R"PTHTML( Steps', 'Snap Seq Variation'],
  spectral: ['Spectral Shift', 'Harmonize', 'Smear', 'Freeze', 'Spectral Tilt', 'Sparkle', 'Spectral Gate', 'Spectral Width', 'Spectral Resolution', 'Freeze Mode'],
  time: ['Sync', 'Free Length', 'Speed', 'Switch Glide'],
  velocity: ['Velocity to Level', 'Velocity to Cutoff', 'Velocity to Drive', 'Velocity to Distance', 'Velocity to Feedback', 'Velocity Curve', 'Click Velocity', 'TAP Velocity'],
};
// where a dice roll stays (so a roll never goes silent or runs away)
const SAFE = { Mix: [0.15, 0.7], Feedback: [0, 0.85], 'Low Cut': [20, 400], 'High Cut': [3000, 20000], 'Memory Rate': [6000, 48000], 'Grit Rate': [3000, 48000], Bits: [5, 16], 'Spectral Gate': [-90, -40], 'Free Length': [300, 4000],
  'Resonator Mix': [0, 0.7], 'Grit Mix': [0, 0.8], 'Glide': [0, 600], 'Pitch Depth': [0.5, 1.5], Transpose: [-7, 7], 'Space Mix': [0.5, 1], 'Filter Mix': [0.5, 1], 'Filter Send': [0.6, 1] };
const NOROLL = new Set(['Weather', 'Weather Drift', 'Freeze Memory', 'Random Freeze', 'Oversampling', 'Follower Listens To', 'Duck', 'Grit Noise', 'Sync', 'Snap Seq On', 'Click Velocity', 'TAP Velocity', 'Speed', 'Switch Glide', 'Mod 1 Source', 'Spectral Resolution']);
const rnd = Math.random;
function rollParam(p, wild) {
  if (!p || NOROLL.has(p.name)) return;
  let v;
  if (stepped(p)) { if (rnd() > wild) return; v = p.min + Math.floor(rnd() * (p.max - p.min + 1)); if (p.name === 'Filter Shape') v = Math.floor(rnd() * Math.max(1, (S.shapes[Math.round(P('Filter').v)] || ['']).length)); }
  else { const x = toPos(p, p.v); v = fromPos(p, x + (rnd() - x) * wild); }
  const s = SAFE[p.name]; if (s) v = Math.max(s[0], Math.min(s[1], v));
  setParam(p, v);
}
function rollGroup(g, wild) { (GROUPS[g] || []).forEach((n) => rollParam(P(n), wild)); }
function resetGroup(g) { (GROUPS[g] || []).forEach((n) => { const p = P(n); if (p) setParam(p, p.def); }); if (g === 'space') { S.pats.forEach((p, s) => { p.taps.forEach((t) => { t[14] = 0; t[15] = 0; t[17] = 0; }); post(patMsg(s)); }); refreshEditor(); } }
function dice(g, e) { remember(); const w = e && e.shiftKey ? S.wild * 0.3 : S.wild; if (g === 'tap') rollTap(w); else rollGroup(g, w); toast('Rolled ' + (TITLES[g] || g) + (e && e.shiftKey ? ' (gently)' : '') + ' · ↶ Undo at the top'); }
function resetG(g) { remember(); if (g === 'tap') resetTap(); else resetGroup(g); toast((TITLES[g] || g) + ' reset'); }
const TITLES = { follower: 'the Follower', weather: 'Weather', echoes: 'Echoes', pitch: 'Pitch', resonator: 'the Resonator', space: 'Pan & Space', filter: 'the filter', character: 'Character', droplet: 'Droplet', mod: 'the modulation', snap: 'the sequence', spectral: 'Spectral', time: 'Time', velocity: 'Velocity', tap: 'this tap' };
function rollTap(w) { const t = selTap(); if (!t) return; t[3] = snapSt(t[3] + Math.round((rnd() * 24 - 12) * w)); t[6] = Math.max(0.2, Math.min(1, t[6] + (rnd() - 0.5) * w)); t[7] = Math.max(0, Math.min(1, t[7] + (rnd() - 0.5) * w * 1.5)); if (rnd() < w * 0.5) t[12] = Math.round((0.4 + rnd() * 0.6) * 100) / 100; afterTap(); }
function resetTap() { const t = selTap(); if (!t) return; const n = newTap(t[1]); for (let i = 2; i < 27; ++i) t[i] = n[i]; afterTap(); }
function diceBtns(g) { return [h('button', { class: 'ib', text: '⚄', title: 'Randomize ' + (TITLES[g] || g) + ' (shift: gently)', 'aria-label': 'Randomize ' + (TITLES[g] || g), onclick: (e) => dice(g, e) })]; }

// randomizing the pattern itself
function rollPattern(what, wild) {
  const p = curPat(), steps = Math.max(1, Math.round(p.len * p.grid));
  if (what.Rhythm) {
    const n = S.keepCount && p.taps.length ? p.taps.length : Math.max(2, Math.min(steps, Math.round(3 + rnd() * Math.min(9, steps - 2))));
    const pool = [...Array(steps).keys()].map((k) => k + 1); for (let i = pool.length - 1; i > 0; --i) { const j = Math.floor(rnd() * (i + 1)); [pool[i], pool[j]] = [pool[j], pool[i]]; }
    const at = pool.slice(0, n).sort((a, b) => a - b), old = p.taps;
    p.taps = at.map((s, i) => { const t = old[i] ? old[i].slice() : newTap(0); t[16] = old[i] ? Object.assign({}, old[i][16]) : {}; t[1] = s / p.grid; return t; });
    S.sel = -1;
  }
  p.taps.forEach((t, i) => {
    if (what.Melody && rnd() < Math.max(0.35, wild)) { let st = Math.round(-12 + rnd() * 24 * (0.5 + wild)); st = Math.max(-24, Math.min(24, st)); t[3] = S.keepScale ? snapSt(st) : st; t[4] = 0; }
    if (what.Levels) t[6] = Math.round((0.35 + rnd() * 0.6) * 100) / 100;
    if (what.Space) { t[7] = Math.round(rnd() * 100) / 100; t[14] = Math.round((rnd() * 2 - 1) * wild * 100) / 100; t[15] = Math.round(rnd() * wild * 100) / 100; t[17] = rnd() < 0.3 * wild ? 1 : 0; }
    if (what.Locks && rnd() < 0.35) { t[16] = t[16] || {}; const k = [0, 6, 2][Math.floor(rnd() * 3)]; const pp = P(paramNameOfLock(k)); if (pp) { let v = fromPos(pp, rnd()); if (k === 0) v = snapSt(Math.round(-12 + rnd() * 24)); t[16][k] = v; } }
  });
  sortTaps(p); sendPat(); refreshEditor();
}
const paramNameOfLock = (k) => { const id = S.locks[k]; return id != null && S.params[id] ? S.params[id].name : ''; };
function roll(what, wild) {
  remember();
  rollPattern(what, wild);
  if (what.Space) rollGroup('space', wild);
  if (what.Filter) rollGroup('filter', wild);
  if (what.Droplet) rollGroup('droplet', wild);
  if (what.Character) rollGroup('character', wild);
  toast('Rolled: ' + Object.keys(what).filter((k) => what[k]).join(', ') + ' · ↶ Undo at the top');
}

// ----- MIDI Learn and lock menu
// ----- modulation from a knob (v0.4.1): what moves it, quick assign, and Bitwig-style depth
const MOD_ALIAS = { 'Switch Glide': 'Morph', 'Space Height': 'Height', 'Fine Tune': 'Fine Tune', 'Duck Amount': 'Duck Amount' };
const MOD_SOURCES = ['LFO 1', 'LFO 2', 'LFO 3', 'Random', 'Follower', 'Mod wheel', 'Velocity'];
function tgtOf(p) { const t = P('Mod 1 Target'); if (!t || !p) return -1; const n = MOD_ALIAS[p.name] || p.name; const i = t.labels.indexOf(n); return i > 0 ? i : -1; }
function routesOn(p) { const t = tgtOf(p), out = []; if (t < 0) return out;
  for (let k = 1; k <= 16; ++k) { const sp = P('Mod ' + k + ' Source'), tp = P('Mod ' + k + ' Target'); if (sp && tp && Math.round(tp.v) === t && Math.round(sp.v) > 0) out.push({ k, src: sp.labels[Math.round(sp.v)], amt: P('Mod ' + k + ' Amount').v }); }
  for (let i = 1; i <= 3; ++i) { const tp = P('LFO ' + i + ' Target'); if (tp && Math.round(tp.v) === t) out.push({ lfo: i, src: 'LFO ' + i + ' (its own)', amt: P('LFO ' + i + ' Amount').v }); }
  return out; }
function freeSlot() { for (let k = 1; k <= 16; ++k) { const sp = P('Mod ' + k + ' Source'), tp = P('Mod ' + k + ' Target'); if (Math.round(sp.v) === 0 || Math.round(tp.v) === 0) return k; } return -1; }
function startDial(p, k) { S.dial = { pid: p.id, k }; showDial(); KNOBS.forEach((f) => f()); }
function endDial() { S.dial = null; $('dial').style.display = 'none'; KNOBS.forEach((f) => f()); }
function showDial() { const d = $('dial'); if (!S.dial) return; const k = S.dial.k, sp = P('Mod ' + k + ' Source'), ap = P('Mod ' + k + ' Amount'), p = S.params[S.dial.pid];
  d.innerHTML = ''; d.append(h('span', { text: '◎ ' + sp.labels[Math.round(sp.v)] + ' → ' + p.name }), h('span', { style: 'font-size:15px', text: (ap.v >= 0 ? '+' : '') + Math.round(ap.v * 100) + ' %' }),
    h('span', { style: 'font-weight:400;opacity:.8', text: 'drag the knob for the depth (shift: fine)' }), h('button', { text: 'Remove', onclick: () => { setParam(P('Mod ' + k + ' Source'), 0); setParam(ap, 0); endDial(); } }), h('button', { text: 'Done', onclick: endDial }));
  d.style.display = 'flex'; }
document.addEventListener('keydown', (e) => { if (e.key === 'Escape' && S.dial) endDial(); });
function modMenuItems(p) {
  const t = tgtOf(p); if (t < 0) return [];
  const items = [{ head: 'MODULATION' }], rts = routesOn(p);
  rts.forEach((r) => items.push(r.lfo ? { label: r.src + '  ' + (r.amt >= 0 ? '+' : '') + Math.round(r.amt * 100) + ' %', small: 'on the LFOs page', fn: () => { S.tab = 'lfos'; S.lfo = r.lfo - 1; buildTabs(); buildPage(); } }
    : { label: '◎ ' + r.src + '  ' + (r.amt >= 0 ? '+' : '') + Math.round(r.amt * 100) + ' %', small: 'depth', fn: () => startDial(p, r.k) }));
  if (!rts.length) items.push({ label: 'Nothing moves this yet', disabled: true });
  MOD_SOURCES.forEach((sn) => items.push({ label: '+ Modulate with ' + sn, fn: () => { const k = freeSlot(); if (k < 0) return toast('All 16 routes are in use');
    remember(); setParam(P('Mod ' + k + ' Source'), P('Mod ' + k + ' Source').labels.indexOf(sn)); setParam(P('Mod ' + k + ' Target'), t); setParam(P('Mod ' + k + ' Amount'), 0); startDial(p, k); } }));
  items.push('-'); return items;
}
function learnMenu(p, x, y) {
  const mapped = S.learned[p.id], items = [...modMenuItems(p)];
  if (lockIdx(p) >= 0) {
    const t = selTap(), lv = tapLock(p);
    items.push({ head: t ? 'TAP ' + (S.sel + 1) + ' LOCK' : 'LOCKS: SELECT A TAP FIRST' });
    if (t) items.push({ label: lv != null ? 'Clear this lock (' + fmt(p, lv) + ')' : 'Lock tap ' + (S.sel + 1) + ' to ' + fmt(p, p.v), fn: () => (lv != null ? clearLock(p) : setLock(p, p.v)) });
    items.push('-');
  }
  items.push({ label: S.armed === p.id ? 'Cancel MIDI Learn' : 'MIDI Learn: move a control', fn: () => post(S.armed === p.id ? 'learn cancel' : 'learn ' + p.id) },
    { label: mapped ? 'Forget MIDI (' + mapped + ')' : 'No MIDI mapping', disabled: !mapped, fn: () => post('forget ' + p.id) }, '-',
    { label: 'Reset to default', fn: () => post('reset ' + p.id) }, { label: 'Save MIDI mappings as default', fn: () => { post('midi default save'); toast('New copies of Patter start with these mappings'); } });
  openMenu(x, y, items);
}

// ----- controls: knobs (an arc, a value pill under the name), toggles, segments, dropdowns
const isLog = (p) => (p.kind === KIND.hz || p.kind === KIND.rate || p.kind === KIND.ms) && p.min > 0;
const toPos = (p, v) => (isLog(p) ? Math.log(v / p.min) / Math.log(p.max / p.min) : (v - p.min) / (p.max - p.min));
const fromPos = (p, x) => { x = Math.max(0, Math.min(1, x)); return isLog(p) ? p.min * Math.pow(p.max / p.min, x) : p.min + x * (p.max - p.min); };
function arcPath(cx, cy, r, a0, a1) { const q = (a) => [cx + r * Math.cos(a), cy + r * Math.sin(a)]; const [x0, y0] = q(a0), [x1, y1] = q(a1); return 'M' + x0 + ' ' + y0 + ' A' + r + ' ' + r + ' 0 ' + (a1 - a0 > Math.PI ? 1 : 0) + ' 1 ' + x1 + ' ' + y1; }
const KNOBS = [];
function knob(p, label, color, help, size, width) {
  if (!p) return h('span', { class: 'hint', text: '?' + label });
  size = size || 34; color = color || 'var(--echo)';
  const el = h('div', { class: 'knob' + (size >= 52 ? ' big' : ''), style: width ? 'width:' + width + 'px' : '' }), r = size / 2 - 3, cx = size / 2, cy = size / 2, NS = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(NS, 'svg'); svg.setAttribute('width', size); svg.setAttribute('height', size);
  const a0 = Math.PI * 0.75, a1 = Math.PI * 2.25;
  const mk = (stroke, w) => { const e = document.createElementNS(NS, 'path'); e.setAttribute('stroke', stroke); e.setAttribute('stroke-width', w); e.setAttribute('fill', 'none'); e.setAttribute('stroke-linecap', 'round'); return e; };
  const face = document.createElementNS(NS, 'circle'); face.setAttribute('cx', cx); face.setAttribute('cy', cy); face.setAttribute('r', r - 4); face.setAttribute('fill', CV.raised); face.setAttribute('stroke', CV.line);
  const bg = mk(CV.line, 3.5); bg.setAttribute('d', arcPath(cx, cy, r, a0, a1));
  const fg = mk(color, 3.5), lk = mk(CV.lock, 2.5), needle = mk(CV.ink, 2);
  const mr = mk(CV.rain, 2.2), mr2 = mk(CV.spec, 2.2); mr.setAttribute('stroke-linecap', 'butt'); mr2.setAttribute('stroke-linecap', 'butt');
  svg.append(bg, fg, mr, mr2, lk, face, needle);
  const lv = h('div', { class: 'kv' }), ll = h('div', { class: 'kl', text: label || p.name });
  el.append(h('span', { class: 'mapped' }), h('span', { class: 'lk', text: '🔒' }), svg, ll, lv);
  const bip = p.min < 0 && p.max > 0;
  const draw = () => )PTHTML"
R"PTHTML({
    const lvv = tapLock(p), show = locking(p) && lvv != null ? lvv : p.v;
    const x = toPos(p, show), a = a0 + x * (a1 - a0), z = bip ? a0 + toPos(p, 0) * (a1 - a0) : a0;
    fg.setAttribute('d', Math.abs(a - z) < 0.01 ? '' : arcPath(cx, cy, r, Math.min(a, z), Math.max(a, z)));
    fg.setAttribute('stroke', locking(p) ? CV.lock : color);
    const nx = cx + (r - 6) * Math.cos(a), ny = cy + (r - 6) * Math.sin(a); needle.setAttribute('d', 'M' + (cx + 2 * Math.cos(a)) + ' ' + (cy + 2 * Math.sin(a)) + ' L' + nx + ' ' + ny);
    if (lvv != null && !locking(p)) { const la = a0 + toPos(p, lvv) * (a1 - a0); lk.setAttribute('d', arcPath(cx, cy, r + 2.4, la - 0.07, la + 0.07)); } else lk.setAttribute('d', '');
    lv.textContent = locking(p) && lvv != null ? fmt(p, lvv) : p.t || fmt(p, p.v);
    lv.style.opacity = locking(p) && lvv == null ? '0.6' : '';
    el.classList.toggle('locked', locking(p)); el.classList.toggle('learn', S.armed === p.id); el.classList.toggle('hasmap', !!S.learned[p.id]);
    el.classList.toggle('lockable', lockIdx(p) >= 0); el.classList.toggle('haslock', lvv != null);
    // modulation (v0.4.1): an outer arc per route's depth; the dial's route drawn bolder
    const rts = routesOn(p), dial = !!(S.dial && S.dial.pid === p.id);
    const ring = (path, a, w) => { if (!a) { path.setAttribute('d', ''); return; } const e = Math.max(0, Math.min(1, x + a * 0.5)); const aa = a0 + Math.min(x, e) * (a1 - a0), bb = a0 + Math.max(x, e) * (a1 - a0); path.setAttribute('d', Math.abs(bb - aa) < 0.02 ? '' : arcPath(cx, cy, r + 3.2, aa, bb)); path.setAttribute('stroke-width', w); };
    ring(mr, rts[0] ? rts[0].amt : 0, dial && S.dial.k === (rts[0] || {}).k ? 3.6 : 2.2); ring(mr2, rts[1] ? rts[1].amt : 0, dial && S.dial.k === (rts[1] || {}).k ? 3.6 : 2.2);
    el.classList.toggle('dialing', dial);
  };
  bind(p, draw); KNOBS.push(draw);
  let y0 = 0, x0 = 0;
  const wakeFilter = () => { // a filter knob with no filter picked: pick one, so the knob is heard
    if (!/^Filter (Cutoff|Reso|Morph|Send|Mix)$/.test(p.name) || !P('Filter') || Math.round(P('Filter').v) !== 0) return;
    const i = (S.models || []).indexOf('Vintage Ladder'); if (i > 0) { setParam(P('Filter'), i); setParam(P('Filter Shape'), 0); hint('No filter was picked: Vintage Ladder is on now (change it in the menu).'); }
  };
  el.onpointerdown = (e) => {
    if (e.button !== 0) return;
    if (S.dial && S.dial.pid === p.id) { // the depth dial: dragging sets the route's amount, not the knob
      e.preventDefault(); el.setPointerCapture(e.pointerId); const ap = P('Mod ' + S.dial.k + ' Amount'); let yy = e.clientY, a = ap.v; post('begin ' + ap.id);
      el.onpointermove = (ev) => { a = Math.max(-1, Math.min(1, a + (yy - ev.clientY) / 150 * (ev.shiftKey ? 0.1 : 1))); yy = ev.clientY; setParam(ap, a); showDial(); draw(); };
      el.onpointerup = () => { el.onpointermove = null; el.onpointerup = null; post('end ' + ap.id); }; return;
    }
    e.preventDefault(); el.setPointerCapture(e.pointerId); y0 = e.clientY; wakeFilter();
    const lockNow = locking(p);
    x0 = toPos(p, lockNow ? (tapLock(p) != null ? tapLock(p) : p.v) : p.v);
    if (!lockNow) post('begin ' + p.id);
    el.onpointermove = (ev) => { x0 += (y0 - ev.clientY) / 220 * (ev.shiftKey ? 0.1 : 1); y0 = ev.clientY; let v = fromPos(p, x0); if (stepped(p)) v = Math.round(v); if (lockNow) setLock(p, v); else setParam(p, v); };
    el.onpointerup = () => { el.onpointermove = null; el.onpointerup = null; if (!lockNow) post('end ' + p.id); };
  };
  el.ondblclick = () => (locking(p) ? clearLock(p) : setParam(p, p.def));
  el.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  el.onwheel = (e) => { e.preventDefault(); wakeFilter(); const d = -Math.sign(e.deltaY) * (e.shiftKey ? 0.005 : 0.03); if (locking(p)) setLock(p, fromPos(p, toPos(p, tapLock(p) != null ? tapLock(p) : p.v) + d)); else setParam(p, fromPos(p, toPos(p, p.v) + d)); };
  el.onmouseenter = () => hint((help || p.name) + (lockIdx(p) >= 0 ? '  ·  🔒 a tap can lock this' : '')); el.onmouseleave = () => hint();
  return el;
}
function toggle(p, label, help, small) {
  if (!p) return h('span');
  const b = h('button', { class: 'toggle' + (small ? ' sm' : ''), text: label || p.name });
  bind(p, () => b.classList.toggle('on', p.v >= 0.5));
  b.onclick = () => setParam(p, p.v >= 0.5 ? 0 : 1);
  b.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  b.onmouseenter = () => hint(help || p.name); b.onmouseleave = () => hint();
  return b;
}
function seg(p, labels, help, small) {
  if (!p) return h('span');
  const s = h('div', { class: 'seg' + (small ? ' sm' : '') });
  (labels || p.labels).forEach((l, i) => s.append(h('button', { text: l, onclick: () => setParam(p, p.min + i) })));
  bind(p, () => [...s.children].forEach((b, i) => b.classList.toggle('on', Math.round(p.v - p.min) === i)));
  s.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  s.onmouseenter = () => hint(help || p.name); s.onmouseleave = () => hint();
  return s;
}
function dropdown(p, width, help, labelsFn, small) {
  if (!p) return h('span');
  const b = h('button', { class: 'btn' + (small ? ' sm' : ''), style: 'width:' + (width || 120) + 'px;text-align:left;font-weight:600;overflow:hidden;text-overflow:ellipsis' });
  const labels = () => (labelsFn ? labelsFn() : p.labels);
  bind(p, () => (b.textContent = (labels()[Math.round(p.v)] || '–') + ' ▾'));
  b.onclick = () => menuFor(b, labels().map((l, i) => ({ label: (Math.round(p.v) === i ? '✓ ' : '   ') + l, fn: () => setParam(p, i) })));
  b.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  b.onmouseenter = () => hint(help || p.name); b.onmouseleave = () => hint();
  return b;
}
function labelled(text, el) { return h('div', { class: 'col', style: 'gap:2px;align-items:flex-start' }, h('span', { class: 'lbl', text }), el); }
function part(title, sub, color, extra, ...kids) {
  return h('div', { class: 'card part' }, h('div', { class: 'bar', style: barStyle(color) }, h('span', { class: 'ttl', text: title }), h('span', { style: 'opacity:.9;flex:1;white-space:nowrap;overflow:hidden', text: sub || '' }), ...(extra || [])), h('div', { class: 'body' }, ...kids));
}
function cardT(title, extra, style, ...kids) { return h('div', { class: 'card', style: style || 'flex:1' }, h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'ttl', text: title }), h('div', { class: 'sp' }), ...(extra || [])), ...kids); }
function stepper(p, help) {
  const v = h('span', { style: 'min-width:34px;text-align:center;font-weight:800' }), w = h('div', { class: 'seg sm' }, h('button', { text: '−', onclick: () => setParam(p, p.v - 1) }), h('button', { text: '+', onclick: () => setParam(p, p.v + 1) }));
  bind(p, () => (v.textContent = p.t || fmt(p, p.v)));
  const box = h('div', { class: 'row', style: 'gap:4px' }, v, w);
  box.onmouseenter = () => hint(help || p.name); box.onmouseleave = () => hint();
  box.ondblclick = () => setParam(p, p.def); box.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  return box;
}
function valuePill(p, help) { // a value you drag up or down (Gullay's small values)
  const b = h('span', { class: 'kv', style: 'background:var(--pill);color:#fff;border-radius:5px;padding:2px 8px;font-weight:700;cursor:ns-resize;white-space:nowrap;font-size:11px' }); bind(p, () => (b.textContent = p.t || fmt(p, p.v))); let y0 = 0, x0 = 0;
  b.onpointerdown = (e) => { e.preventDefault(); b.setPointerCapture(e.pointerId); y0 = e.clientY; x0 = toPos(p, p.v); post('begin ' + p.id);
    b.onpointermove = (ev) => { x0 += (y0 - ev.clientY) / 200 * (ev.shiftKey ? 0.1 : 1); y0 = ev.clientY; setParam(p, fromPos(p, x0)); }; b.onpointerup = () => { b.onpointermove = null; post('end ' + p.id); }; };
  b.ondblclick = () => setParam(p, p.def); b.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  if (help) { b.onmouseenter = () => hint(help); b.onmouseleave = () => hint(); }
  return b;
}
function miniKnob(label, get, set, min, max, def, show, opts) {
  opts = opts || {};
  const p = { min, max, kind: opts.log ? KIND.hz : 0, v: get() };
  const size = 28, el = h('div', { class: 'knob', style: 'width:' + (opts.w || 50) + 'px' }), r = size / 2 - 3, cx = size / 2, cy = size / 2, NS = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(NS, 'svg'); svg.setAttribute('width', size); svg.setAttribute('height', size);
  const a0 = Math.PI * 0.75, a1 = Math.PI * 2.25;
  const bg = document.createElementNS(NS, 'path'); bg.setAttribute('d', arcPath(cx, cy, r, a0, a1)); bg.setAttribute('stroke', CV.line); bg.setAttribute('stroke-width', '3.5'); bg.setAttribute('fill', 'none');
  const fg = document.createElementNS(NS, 'path'); fg.setAttribute('stroke', opts.color || 'var(--tap)'); fg.setAttribute('stroke-width', '3.5'); fg.setAttribute('fill', 'none');
  svg.append(bg, fg);
  const lv = h('div', { class: 'kv' });
  el.append(svg, h('div', { class: 'kl', text: label }), lv);
  const bip = min < 0 && max > 0;
  const draw = () => { p.v = get(); const x = toPos(p, p.v), a = a0 + x * (a1 - a0), z = bip ? a0 + toPos(p, 0) * (a1 - a0) : a0; fg.setAttribute('d', Math.abs(a - z) < 0.01 ? '' : arcPath(cx, cy, r, Math.min(a, z), Math.max(a, z))); lv.textContent = show(p.v); };
  draw();
  let y0 = 0, x0 = 0;
  el.onpointerdown = (e) => { e.preventDefault(); el.setPointerCapture(e.pointerId); y0 = e.clientY; x0 = toPos(p, get());
    el.onpointermove = (ev) => { x0 += (y0 - ev.clientY) / 200 * (ev.shiftKey ? 0.1 : 1); y0 = ev.clientY; let v = fromPos(p, x0); if (opts.step) v = Math.round(v / opts.step) * opts.step; set(v); draw(); drawEditor(); sendPat(); paintMini(); if (S.tab === 'space' && $('spTop')) { paintTop(); paintSide(); } };
    el.onpointerup = () => { el.onpointermove = null; if (S.tab === 'space') paintSpaceTable(); }; };
  el.ondblclick = () => { set(def); draw(); drawEditor(); sendPat(); };
  el.onwheel = (e) => { e.preventDefault(); let v = fromPos(p, toPos(p, get()) - Math.sign(e.deltaY) * 0.03); if (opts.step) v = Math.round(v / opts.step) * opts.step; set(v); draw(); drawEditor(); sendPat(); };
  if (opts.help) { el.onmouseenter = () => hint(opts.help); el.onmouseleave = () => hint(); }
  return el;
}

// ----- the parts (top): Echoes, Pitch (+ the Resonator), Pan & Space, the selected tap; the filter under them
const tapName = (t) => (S.names ? noteName(rootNow() + t[3]) : '') + '';
const stText = (st) => (st > 0 ? '+' : '') + Math.round(st);
function modeSeg() {
  const sg = h('div', { class: 'seg' });
  ['Crisp', 'Smooth', 'Spectral'].forEach((l, m) => sg.append(h('button', { text: l, onclick: () => { const p = curPat(); if (!p.taps.length) return; p.taps.forEach((t) => (t[5] = m)); sendPat(); refreshEditor(); toast('Every tap: ' + l); } })));
  MODESEGS.push(() => { const ts = curPat().taps, m = ts.length && ts.every((t) => t[5] === ts[0][5]) ? ts[0][5] : -1; [...sg.children].forEach((b, i) => b.classList.toggle('on', i === m)); });
  sg.onmouseenter = () => hint('Sets every tap of this pattern. Crisp: sampler-style, attacks sharp. Smooth: Signalsmith Stretch (a voice keeps its character). Spectral: the partials moved (Harmonize, Smear, Freeze on its page).'); sg.onmouseleave = () => hint();
  return sg;
}
const MODESEGS = [];
const FC_NAMES = ['As made', 'Sleet', 'Ice', 'Hail', 'Snow'];
const FC_HELP = ['The preset as made.', 'Sleet (frozen rain): pellet pairs, stiff on the grid; each tap its own filter in a zig-zag; short freezes catch at the end of bars.', 'Ice (slippery): the taps skid and slip a step; LFO 1 goes wonky and wobbles the tuning; notes slide.', 'Hail: bouncing ratchets, short hard hits, off-beat fills, hard left and right; each tap’s drive up, the loudest crushed.', 'Snow: thinner, the lowest an octave down, soft and long, far and above; darker, more room.'];
function pitc)PTHTML"
R"PTHTML(hOnBtn() { // v0.4.3: Pitch off plays every tap unshifted (its notes stay, for when you turn it back on)
  const p = P('Pitch On'), b = h('button', { class: 'btn sm', style: 'height:22px' });
  const paint = () => { const on = p.v >= 0.5; b.textContent = on ? '● On' : '○ Off'; b.classList.toggle('on', on); const body = $('pitchBody'); if (body) body.style.opacity = on ? '' : '0.4'; if (typeof drawEditor === 'function' && S.pats.length) drawEditor(); };
  b.onclick = () => setParam(p, p.v >= 0.5 ? 0 : 1);
  b.onmouseenter = () => hint('Pitch On/Off: Off plays every tap as a plain echo, with no pitch shifting (the notes stay for when you turn it back on).'); b.onmouseleave = () => hint();
  b.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  bind(p, paint); setTimeout(paint, 0); return b;
}
function resChip() { // v0.4.3: the Resonator lives on its own page; this shows whether it is on and opens it
  const on = P('Resonator'), b = h('button', { class: 'btn sm', style: 'width:170px;text-align:left;white-space:nowrap;overflow:hidden' });
  const paint = () => { const m = P('Resonator Model'); b.textContent = (on.v >= 0.5 ? '● ' : '○ ') + 'Resonator' + (on.v >= 0.5 && m ? ' · ' + m.labels[Math.round(m.v)] : '') + '  ›'; b.classList.toggle('on', on.v >= 0.5); };
  bind(on, paint); if (P('Resonator Model')) bind(P('Resonator Model'), paint);
  b.onclick = () => { S.tab = 'resonator'; buildTabs(); buildPage(); };
  b.onmouseenter = () => hint('The Resonator: each echo rings at its own note. Its controls are on the Resonator page below.'); b.onmouseleave = () => hint();
  return b;
}
function buildParts() {
  const pr = $('parts'); pr.innerHTML = ''; MODESEGS.length = 0;
  const col = 'var(--pitch)';
  pr.append(
    part('ECHOES', '', 'var(--echo)', diceBtns('echoes'),
      h('div', { style: 'flex:1;display:grid;grid-template-columns:repeat(3,minmax(0,1fr));align-content:space-evenly;justify-items:center;align-items:center' },
        knob(P('Mix'), 'Mix', null, 'Mix: the dry sound stays whole up to 50 %, the echoes reach full level at 50 %.', 40, 66), knob(P('Feedback'), 'Feedback', null, 'Feedback: how much of the pattern comes round again.', 40, 66),
        knob(P('Output'), 'Output', null, 'Output: the echoes’ level.', 40, 66), knob(P('Low Cut'), 'Low Cut', null, 'Low Cut, on every repeat.', 40, 66), knob(P('High Cut'), 'High Cut', null, 'High Cut, on every repeat.', 40, 66),
        h('div', null, toggle(P('Climb'), 'Climb', 'Climb on: the taps feed back, so pitches stack on each repeat (shimmer). Off: the pattern repeats at the pitches you set.', true)))),
    part('PITCH', '', col, [pitchOnBtn(), modeSeg(), ...diceBtns('pitch')],
      h('div', { id: 'pitchBody', style: 'display:flex;flex-direction:column;gap:4px;flex:1' },
        h('div', { style: 'flex:1;display:grid;grid-template-columns:repeat(3,minmax(0,1fr));align-content:space-evenly;justify-items:center' },
          knob(P('Transpose'), 'Transpose', col, 'Transpose every tap (with a scale on, it moves in scale steps).', 36, 74), knob(P('Pitch Depth'), 'Depth', col, 'Depth: scales every tap’s own pitch (0 % flat, 200 % twice as wide).', 36, 74),
          knob(P('Fine Tune'), 'Fine', col, 'Fine: every tap, in cents.', 36, 74), knob(P('Detune'), 'Detune', col, 'Detune: pulls the taps apart by up to this many cents (a chorus between the echoes).', 36, 74),
          knob(P('Glide'), 'Glide', col, 'Glide: a tap moving to a new pitch slides there (Crisp).', 36, 74), knob(P('Grain'), 'Grain', col, 'Grain: how long Crisp’s seams are. Short: tighter, more grainy. Long: smoother, softer attacks.', 36, 74)),
        h('div', { class: 'row', style: 'gap:6px' }, toggle(P('Keep Formants'), 'Keep formants', 'Keep formants (Smooth): a voice keeps its character as it is pitched, instead of chipmunking.', true), h('div', { class: 'sp' }), resChip()))),
    h('div', { class: 'card part', id: 'tapCard' }));
  showTap();
  buildFilterRow();
}

// ----- the tap card (v0.4, wider): its note by key or by semitone, what you hear, how it plays, its ratchets, LOCK
const transposeNow = () => (P('Transpose') ? Math.round(P('Transpose').v) : 0);
function heardSt(t) { // the note you hear: the tap's own, with Transpose (both on the scale unless set by semitone)
  const tr = transposeNow(), sc = SCALES[scaleNow()];
  if (!sc.length) return Math.round(t[3]) + tr;
  return t[21] ? Math.round(t[3]) + snapSt(tr) : snapSt(snapSt(t[3]) + snapSt(tr));
}
function showTap() {
  const c = $('tapCard'); if (!c) return; c.innerHTML = '';
  const t = selTap(), pct = (v) => Math.round(v * 100) + '%';
  const lockB = h('button', { class: 'btn lock sm' + (S.lockMode ? ' on' : ''), text: '🔒 LOCK' });
  lockB.onclick = () => { S.lockMode = !S.lockMode; if (S.lockMode && S.sel < 0) toast('Pick a tap, then turn any knob with 🔒'); showTap(); KNOBS.forEach((f) => f()); };
  lockB.onmouseenter = () => hint('LOCK (Elektron-style parameter locks): with a tap selected, turning any knob marked 🔒 sets that tap’s own value. Double-click a locked knob to clear its lock.'); lockB.onmouseleave = () => hint();
  const nl = t ? Object.keys(t[16] || {}).length : 0, root = rootNow(), tr = transposeNow();
  const heard = t ? heardSt(t) : 0;
  c.append(h('div', { class: 'bar', style: barStyle('var(--tap)') }, h('span', { class: 'ttl', text: t ? 'TAP ' + (S.sel + 1) : 'TAP' }),
    h('span', { style: 'opacity:.92;flex:1;white-space:nowrap;overflow:hidden;text-overflow:ellipsis', text: t ? stText(t[3]) + ' · ' + pcName(root + t[3]) + (tr ? ' → sounds ' + pcName(root + heard) : '') + (nl ? ' · ' + nl + ' locked' : '') : curPat().taps.length + ' in this pattern' }), ...diceBtns('tap'), lockB));
  if (!t) { // no tap picked: the pattern's taps, to pick from
    const ts = curPat().taps, g = h('div', { style: 'flex:1;display:grid;grid-template-columns:repeat(' + Math.max(4, Math.min(8, Math.ceil(ts.length / 2))) + ',minmax(0,1fr));grid-auto-rows:minmax(0,' + (ts.length <= 16 ? 66 : 34) + 'px);align-content:start;gap:' + (ts.length <= 8 ? 6 : 4) + 'px' });
    ts.forEach((x, i) => g.append(h('button', { class: 'btn', style: 'height:auto;padding:0 6px;display:flex;align-items:center;justify-content:space-between;gap:2px;min-width:0;overflow:hidden;font-size:' + (ts.length <= 8 ? '16px;padding:0 12px' : '12px') + (x[0] ? '' : ';opacity:.5'), title: 'Tap ' + (i + 1) + (x[0] ? '' : ' (muted)') + ': edit it', onclick: () => selectTap(i) },
      h('span', { class: 'hint', style: 'font-size:10px', text: i + 1 }), h('span', { text: S.names ? pcName(root + x[3]) : stText(x[3]) }))));
    c.append(h('div', { class: 'body', style: 'gap:7px' }, h('span', { class: 'hint', text: ts.length ? 'Pick a tap here, or click its drop in the pattern.' : 'No taps yet: click in the pattern to add one, or draw a melody with ✎ Draw.' }), g)); return; }
  const bySemi = !!S.editSemi;
  const setSt = (st, chroma) => { t[3] = Math.max(-24, Math.min(24, st)); t[4] = t[4] || 0; t[21] = chroma ? 1 : 0; afterTap(); };
  const sc = SCALES[scaleNow()], oct = Math.floor((root + t[3]) / 12) * 12;
  const pcs = !bySemi && sc.length ? sc.map((d) => ((root % 12) + d) % 12) : [...Array(12).keys()].map((k) => ((root % 12) + k) % 12);
  const notes = h('div', { style: 'display:grid;grid-template-columns:repeat(' + pcs.length + ',minmax(0,1fr));gap:3px' });
  pcs.forEach((pc) => { let n = oct + pc; if (n - root > t[3] + 6) n -= 12; if (n - root < t[3] - 6) n += 12; const st = n - root, inSc = !sc.length || sc.includes(((st % 12) + 12) % 12);
    notes.append(h('button', { class: 'btn', style: 'height:28px;padding:0;font-size:12.5px;' + (Math.round(t[3]) === st ? 'background:var(--lock);border-color:var(--lock);color:var(--onlock,#fff)' : inSc ? '' : 'color:var(--dim)'),
      text: NN[pc], title: noteName(n) + ' (' + stText(st) + ' st)' + (inSc ? '' : ': outside the scale, kept as you set it'), onclick: () => setSt(st, bySemi && !inSc) })); });
  const editSeg = h('div', { class: 'seg sm' }); ['Key', 'Semitone'].forEach((l, i) => editSeg.append(h('button', { text: l, class: (bySemi ? 1 : 0) === i ? 'on' : '', onclick: () => { S.editSemi = i === 1; showTap(); } })));
  editSeg.onmouseenter = () => hint('Edit by Key: ▴▾ and the buttons move along the scale. By Semitone: every note; one outside the scale stays where you put it.'); editSeg.onmouseleave = () => hint();
  const stepBy = (d, e) => { if (e.shiftKey) return setSt(t[3] + 12 * d, t[21]); if (bySemi) { const st = Math.round(t[3]) + d; setSt(st, sc.length && !sc.includes(((st % 12) + 12) % 12)); } else setSt(stepSt(t[3], d), 0); };
  const segOf = (labels, get, set, help) => { const sg = h('div', { class: 'seg sm' }); labels.forEach((l, i) => sg.append(h('button', { text: l, class: get() === i ? 'on' : '', onclick: () => { set(i); afterTap(); } }))); if (help) { sg.onmouseenter = () => hint(help); sg.onmouseleave = () => hint(); } return sg; };
  const pick = (labels, get, set, width, help) => { const b = h('button', { class: 'btn sm', style: 'width:' + width + 'px;text-align:left;font-weight:600;overflow:hidden', text: (labels[get()] || '') + ' ▾' });
    b.onclick = () => menuFor(b, labels.map((l, i) => ({ label: (get() === i ? '✓ ' : '   ') + l, fn: () => { set(i); afterTap(); } }))); if (help) { b.onmouseenter = () => hint(help); b.onmouseleave = () => hint(); } return b; };
  const more = h('button', { class: 'btn sm', text: '⋯', 'data-pop': '1', title: 'More of this tap: nudge, its own filter, height, distance, behind' });
  more.onclick = () => tapMore(more);
  const rc = Math.round(t[18] || 1), RC = [1, 2, 3, 4, 8];
  const rSeg = h('div', { class: 'seg sm' }); RC.forEach((n) => rSeg.append(h('button', { text: n === 1 ? 'Off' : n + '×', class: rc === n ? 'on' : '', onclick: () => { t[18] = n; afterTap(); } })));
  rSeg.onmouseenter = () => hint('Ratchets: the echo plays 2-8 times inside its step (rain rolls). Chance and conditions decide the whole roll.'); rSeg.onmouseleave = () => hint();
  const rRoll = h('button', { class: 'ib', text: '⚄', 'data-pop': '1', title: 'Ratchets across the pattern' }); rRoll.onclick = () => ratchetPop(rRoll);
  const left = h('div', { class: 'col', style: 'gap:6px;width:270px;flex:none;justify-content:space-between' },
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: 'NOTE' }), h('div', { class: 'sp' }), h('span', { class: 'hint', text: 'edit by' }), editSeg),
    h('div', { class: 'row', style: 'gap:8px;justify-content:center' },
      h('button', { class: 'ib', style: 'width:32px;height:30px', text: '▾', 'aria-label': 'Down one step', title: 'Down a ' + (bySemi ? 'semitone' : 'scale step') + ' (shift: an octave)', onclick: (e) => stepBy(-1, e) }),
      h('div', { class: 'col', style: 'gap:0;align-items:center;min-width:128px' }, h('span', { style: 'font-size:21px;font-weight:800;line-height:1.1', text: stText(t[3]) + (S.names ? ' · ' + pcName(root + t[3]) : ' st') }),
        h('span', { class: 'hint', style: 'font-size:10.5px', text: tr ? 'you hear ' + pcName(root + heard) + ' (Transpose ' + stText(tr) + ')' : (t[21] ? 'set by semitone' : 'you hear ' + pcName(root + heard)) })),
      h('button', { class: 'ib', style: 'width:32px;height:30px', text: '▴', 'aria-label': 'Up one step', title: 'Up a ' + (bySemi ? 'semitone' : 'scale step') + ' (shift: an octave)', onclick: (e) => stepBy(1, e) })),
    notes,
    h('div', { class: 'row', style: 'justify-content:space-around;gap:0' },
      miniKnob('Fine (this tap)', () => t[4], (v) => (t[4] = Math.round(v)), -50, 50, 0, (v) => (v > 0 ? '+' : '') + Math.round(v) + ' ct', { color: 'var(--pitch)', w: 84, help: 'Fine (this tap): this tap a little off its note, in cents (the Pitch card’s Fine moves every tap; they add).' }),
      miniKnob('Level', () => t[6], (v) => (t[6] = v), 0, 1, 0.8, pct, { help: 'Level (its velocity): also its stem in the pattern.' })));
  const right = h('div', { class: 'col', style: 'gap:5px;flex:)PTHTML"
R"PTHTML(1;min-width:0;justify-content:space-between' },
    h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'lbl', text: 'PLAY' }), h('button', { class: 'toggle sm' + (t[0] ? ' on' : ''), text: t[0] ? 'On' : 'Muted', onclick: () => { t[0] = t[0] ? 0 : 1; afterTap(); } }),
      h('div', { class: 'sp' }), h('span', { class: 'hint', text: 'plays' }), pick(S.conds, () => t[13], (v) => (t[13] = v), 88, 'Condition: which cycles the tap plays (1:2 the first of every two; First only the first after you press play).'), more),
    h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'pitch' }), segOf(['Crisp', 'Smooth', 'Spectral'], () => t[5], (v) => (t[5] = v), 'This tap’s pitch: Crisp (sharp attacks), Smooth (Signalsmith; needs ' + Math.round(S.smoothMs || 120) + ' ms of delay) or Spectral (needs ' + Math.round(S.specMs || 43) + ' ms).')),
    h('div', { class: 'row', style: 'justify-content:space-around;gap:0' },
      miniKnob('Length', () => t[11], (v) => (t[11] = Math.max(0.02, v)), 0, 1, 1, (v) => (v >= 0.999 ? 'Hold' : pct(v)), { help: 'Length: the share of the cycle the tap stays open after its step. Hold: an ordinary echo.' }),
      miniKnob('Chance', () => t[12], (v) => (t[12] = v), 0, 1, 1, pct, { help: 'Chance: how likely the tap plays each cycle.' }),
      miniKnob('Fade', () => (t[20] != null ? t[20] : 0.3), (v) => (t[20] = v), 0, 1, 0.3, pct, { help: 'Ratchet fade: each repeat this much quieter.' })),
    h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'lbl', text: 'RATCHET' }), rSeg, rRoll),
    h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'shape' }), segOf(['Even', 'Speeding up', 'Slowing down'], () => Math.round(t[19] || 0), (v) => (t[19] = v), 'How the repeats are spread inside the step.')));
  c.append(h('div', { class: 'body', style: 'flex-direction:row;gap:12px' }, left, h('div', { style: 'width:1px;background:var(--line);flex:none' }), right));
}
function ratchetPop(anchor) {
  const box = h('div', { class: 'col', style: 'gap:7px;width:330px' });
  const roll = () => { remember(); const p = curPat(), amt = P('Ratchets How Many').v, mx = [2, 4, 8][Math.round(P('Ratchets Up To').v)];
    p.taps.forEach((t) => { t[18] = rnd() < amt ? Math.min(mx, [2, 3, 4, 8][Math.floor(rnd() * 4)]) : 1; t[19] = Math.floor(rnd() * 3); t[20] = Math.round(rnd() * 60) / 100; }); sendPat(); refreshEditor(); toast('Ratchets rolled across the pattern'); };
  box.append(h('div', { class: 'row' }, h('span', { class: 'ttl', text: 'RATCHETS' }), h('div', { class: 'sp' }), h('button', { class: 'btn sm on', text: '⚄ Roll across the pattern', onclick: roll })),
    h('div', { class: 'row', style: 'gap:6px' }, knob(P('Ratchets How Many'), 'How many', null, 'How many taps get ratchets.', 28, 58), h('div', { class: 'col', style: 'gap:5px' },
      h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'up to' }), seg(P('Ratchets Up To'), ['2×', '4×', '8×'], 'The most repeats a roll gives.', true)),
      h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'each cycle' }), seg(P('Ratchets Each Cycle'), ['Fixed', 'New every cycle'], 'New every cycle: each tap rolls its own ratchets again every cycle, with How many as its chance.', true)))),
    h('span', { class: 'hint', text: 'Roll gives the taps of this pattern ratchets, shapes and fades. New every cycle keeps changing them as it plays.' }));
  openPop(anchor, box);
}
function tapMore(anchor) {
  const t = selTap(); if (!t) return;
  const box = h('div', { class: 'col', style: 'gap:8px;width:330px' }, h('span', { class: 'lbl', text: 'TAP ' + (S.sel + 1) + ': MORE' }));
  const pick = (labels, get, set) => { const sg = h('div', { class: 'seg sm' }); labels.forEach((l, i) => sg.append(h('button', { text: l, class: get() === i ? 'on' : '', onclick: () => { set(i); afterTap(); tapMore(anchor); } }))); return sg; };
  box.append(h('div', { class: 'row', style: 'gap:2px;flex-wrap:wrap' },
    miniKnob('Nudge', () => t[2], (v) => (t[2] = v), -0.5, 0.5, 0, (v) => (v > 0 ? '+' : '') + Math.round(v * 100) + '%', { help: 'Nudge: micro-timing, up to half a 1/16 early or late.' }),
    miniKnob('Cutoff', () => t[9], (v) => (t[9] = v), 20, 20000, 2000, (v) => (v >= 1000 ? (v / 1000).toFixed(1) + 'k' : Math.round(v)), { log: true }),
    miniKnob('Reso', () => t[10], (v) => (t[10] = v), 0, 1, 0.2, (v) => Math.round(v * 100) + '%'),
    miniKnob('Height', () => t[14], (v) => (t[14] = v), -1, 1, 0, (v) => (v > 0 ? '+' : '') + Math.round(v * 100), { color: 'var(--space)' }),
    miniKnob('Distance', () => t[15], (v) => (t[15] = v), 0, 1, 0, (v) => Math.round(v * 100) + '%', { color: 'var(--space)' })),
    h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'hint', text: 'Its own filter' }), pick(['Off', 'Low', 'High', 'Band'], () => t[8], (v) => (t[8] = v)),
      h('span', { class: 'hint', text: 'Space' }), pick(['Front', 'Behind'], () => (t[17] ? 1 : 0), (v) => (t[17] = v))));
  openPop(anchor, box);
}

// ----- the filter row, its picture, and the filter menu (picture and a description of each)
const FDESC = {
  'None': ['no filter', 'The echoes pass untouched.'],
  'Vember Classic': ['Surge’s classic state-variable filter', 'Clean and versatile: low, high, band, notch and all-pass at 12 or 24 dB. Standard is round, Clean is neutral, Driven pushes a little grit into the resonance. A good first choice for any echo.'],
  'Vember Ladder': ['Surge’s 4-pole ladder', 'A ladder with 6 to 24 dB slopes: smooth and musical, the resonance rich but well behaved. Good for warm, darker repeats.'],
  'OB-Xd 2-pole': ['the OB-X’s 12 dB filter', 'Open and airy with a soft, singing resonance; Pushed is hotter. Gentle on echoes, never harsh.'],
  'OB-Xd 4-pole': ['the OB-X’s 24 dB filter', 'Steeper and fatter than the 2-pole; Morph sweeps between its slopes. Lush pads and creamy, rounded repeats.'],
  'OB-Xd Xpander': ['the Xpander’s many modes', 'Fifteen shapes: low, high, band, notch and phaser responses, some combined. A box of colours for echoes that change character.'],
  'K35': ['the Korg MS-20’s filter', 'Aggressive and squelchy: turned up, the resonance screams and the sound gets dirtier. Saturation from None to Extreme. For bold, edgy echoes.'],
  'Diode Ladder': ['the TB-303’s style of ladder', 'Rubbery and acidic, the resonance a little uneven; thins the bass as it rings. Great for squelchy, melodic repeats.'],
  'Vintage Ladder': ['4-pole Moog-style ladder', 'Warm and round. Lets the lows through and rolls off the highs at 24 dB an octave; turned up, the resonance sings a note at the cutoff and thins the bass a little, as a ladder does. Good for darker, older-sounding echoes and slow sweeps.'],
  'Cutoff Warp': ['saturation inside the filter', 'Each stage saturates (tanh, soft clip or OJD), so the filter grows grit as it closes. Low, high, band, notch and all-pass, 1 to 4 stages.'],
  'Resonance Warp': ['saturation in the resonance', 'The resonance itself is driven: it growls rather than whistles. A good partner for Drive and Tape.'],
  'Fast SVF': ['a light, precise state-variable filter', 'Neutral and cheap: low, high, band, notch, peak, all-pass, shelves and a bell. The surgeon’s choice, and the lightest on the processor.'],
  'Tri-pole': ['three poles in a row', 'Three stages mixed as lows and highs: unusual band shapes that shift as you turn Cutoff. Odd, vocal colours.'],
  'Comb': ['a tuned comb', 'Peaks (or notches) at the cutoff and its harmonics: metallic, flanged, resonant. Turn Reso up and the echoes ring at a pitch.'],
  'Sample & Hold': ['sample-rate reduction as a filter', 'Holds each sample for a while: aliased, lo-fi and gritty, the cutoff sets how coarse.'],
  'Cascade SVF': ['four SVF stages in a row', 'Steep 24 dB responses with a strong, focused resonance; Compensated keeps the level up as it rings.'],
  'Z-Plane': ['Gullay’s morphing formant filter', 'Two shapes and a path between them: vowels, bells, talking basses. Morph moves along the path, Cutoff shifts it, Reso sharpens it. Echoes that speak.'],
};
const FGROUP = (n) => (/Ladder|OB-Xd 4|K35|Diode/.test(n) ? 'LADDERS AND CLASSICS' : /Comb|Z-Plane|Tri-pole|Sample|Warp/.test(n) ? 'CHARACTER' : n === 'None' ? '' : 'STATE-VARIABLE AND MULTI-MODE');
// a filter's response: magnitude in dB over 20 Hz .. 20 kHz (an approximation, drawn from the model's shape and settings)
function fResponse(model, shape, cutSemi, reso, morph, npts) {
  const fc = 440 * Math.pow(2, cutSemi / 12), out = [];
  const L = (shape || '').toLowerCase();
  let type = /highpass/.test(L) ? 'hp' : /bandpass/.test(L) ? 'bp' : /notch/.test(L) ? 'notch' : /allpass/.test(L) ? 'ap' : /phaser/.test(L) ? 'phaser' : /peak|bell/.test(L) ? 'peak' : /low shelf/.test(L) ? 'ls' : /high shelf/.test(L) ? 'hs' : 'lp';
  if (model === 'None') type = 'flat'; if (model === 'Comb') type = 'comb'; if (model === 'Z-Plane') type = 'z'; if (model === 'Sample & Hold') type = 'sh';
  if (model === 'Tri-pole') type = /^high/.test(L) ? 'hp' : /\/high/.test(L) ? 'bp' : 'lp';
  let order = 2; const m = L.match(/(\d+) dB/); if (m) order = Math.max(1, Math.round(+m[1] / 6));
  if (/Vintage Ladder|Diode|OB-Xd 4|Cascade/.test(model) && !m) order = 4; if (/(\d) Stage/.test(L)) order = 2 * +L.match(/(\d) Stage/)[1] / 2 + 1;
  if (model === 'OB-Xd 4-pole' && /Morph/.test(L)) order = 1 + Math.round(morph * 3);
  const Q = 0.55 + reso * reso * 14;
  for (let i = 0; i < npts; ++i) {
    const f = 20 * Math.pow(1000, i / (npts - 1)), r = f / fc;
    const den = Math.sqrt((1 - r * r) * (1 - r * r) + (r / Q) * (r / Q));
    const lp1 = 1 / Math.sqrt(1 + r * r), lp2n = 1 / Math.sqrt((1 - r * r) * (1 - r * r) + r * r * 2); // a plain (unresonant) stage
    let g = 1;
    if (type === 'lp') g = Math.pow(lp2n, Math.max(0, order / 2 - 1)) * (order % 2 ? lp1 : 1) * (1 / den) * (order >= 4 ? 1 / (1 + reso * 0.8) : 1);
    else if (type === 'hp') { const ri = 1 / r, d2 = Math.sqrt((1 - ri * ri) * (1 - ri * ri) + (ri / Q) * (ri / Q)), p2 = 1 / Math.sqrt((1 - ri * ri) * (1 - ri * ri) + ri * ri * 2); g = Math.pow(p2, Math.max(0, order / 2 - 1)) / d2; }
    else if (type === 'bp') g = Math.pow((r / Q) / den, Math.max(1, order / 2)) * Math.max(1, Q * 0.5);
    else if (type === 'notch') g = Math.max(1e-3, Math.abs(1 - r * r) / den);
    else if (type === 'peak') g = 1 + (Q * 0.6) * ((r / Q) / den);
    else if (type === 'ls') g = 1 + 1.5 * lp1; else if (type === 'hs') g = 1 + 1.5 * (r / Math.sqrt(1 + r * r));
    else if (type === 'phaser') g = 0.5 + 0.5 * Math.abs(Math.cos(Math.PI * Math.log2(r + 1e-9) * 1.5));
    else if (type === 'comb') { const fb = 0.2 + reso * 0.75, ph = 2 * Math.PI * f / fc; g = 1 / Math.sqrt(1 + fb * fb - 2 * fb * Math.cos(ph)) * (1 - fb * 0.5); }
    else if (type === 'z') { const sIdx = (S.shapes[16] || []).indexOf(shape); const a = 300 * Math.pow(2, (sIdx % 5) * 0.4 + morph * 1.5 + cutSemi / 24), b = a * (2.6 + (sIdx % 3) * 0.7 - morph); const bump = (c, q) => 1 / Math.sqrt(1 + Math.pow(q * (f / c - c / f), 2)); g = 0.08 + (bump(a, 2 + reso * 8) + 0.8 * bump(b, 2.5 + reso * 8)) * (1 + reso); }
    else if (type === 'sh') g = r < 1 ? 1 : 0.6 + 0.4 * Math.abs(Math.sin(Math.PI * r)) / Math.max(1, r * 0.5);
    out.push(20 * Math.log10(Math.max(1e-4, g)));
  }
  return out;
}
function drawCurve(cv, model, shape, cut, reso, morph, opts) {
  opts = opts || {}; const g = cv.getContext('2d'), W = cv.width, H = cv.height, n = Math.max(40, Math.floor(W / 3));
  g.clearRect(0, 0, W, H);
  if (opts.grid) { g.strokeStyle = CV.page; g.lineWidth = 1; for (let k = 1; k < 4; ++k) { g.beginPath(); g.moveTo(W * k / 4, 0); g.lineTo(W * k / 4, H); g.moveTo(0, H * k / 4); g.lineTo(W, H * k / 4); g.stroke(); } }
  const db = fResponse(model, shape, cut, reso, morph, n), top = 18, bot = -42, y = (d) => 2 + (top - Math.max(bot, Math.min(top, d))) / (top - bot) * (H - 4);
  g.beginPath(); db.forEach((d, i) => { const x = i / (n -)PTHTML"
R"PTHTML( 1) * W; i ? g.lineTo(x, y(d)) : g.moveTo(x, y(d)); });
  g.strokeStyle = opts.color || CV.echo; g.lineWidth = opts.lw || 2; g.stroke();
  g.lineTo(W, H); g.lineTo(0, H); g.closePath(); g.fillStyle = 'rgba(74,134,173,.13)'; g.fill();
  if (opts.marker && model !== 'None') { const x = W * Math.log(440 * Math.pow(2, cut / 12) / 20) / Math.log(1000); g.setLineDash([4, 4]); g.strokeStyle = CV.lock; g.lineWidth = 1.5; g.beginPath(); g.moveTo(x, 4); g.lineTo(x, H - 4); g.stroke(); g.setLineDash([]); }
}
const modelName = () => (S.models[Math.round(P('Filter').v)] || 'None');
const shapeName = () => (S.shapes[Math.round(P('Filter').v)] || [''])[Math.round(P('Filter Shape').v)] || '';
function buildFilterRow() {
  const fr = $('filterRow'); fr.innerHTML = '';
  const modelP = P('Filter'), shapeP = P('Filter Shape');
  const mb = h('button', { class: 'btn', 'data-pop': '1', style: 'width:150px;text-align:left;overflow:hidden;text-overflow:ellipsis' });
  bind(modelP, () => (mb.textContent = modelName() + ' ▾'));
  mb.onclick = () => filterMenu(mb);
  mb.onmouseenter = () => hint('The filter: every model from Gullay. Click for the list, with a picture and a description of how each one works and sounds.'); mb.onmouseleave = () => hint();
  const cv = h('canvas', { width: 360, height: 88, style: 'flex:1 1 0;min-width:0;width:0;height:48px;border-radius:6px;border:1px solid var(--line);background:var(--raised)' });
  const paint = () => { if (cv.clientWidth > 0) { const w = Math.round(cv.clientWidth * 2), hh = Math.round(cv.clientHeight * 2); if (cv.width !== w) cv.width = w; if (cv.height !== hh) cv.height = hh; } drawCurve(cv, modelName(), shapeName(), P('Filter Cutoff').v, P('Filter Reso').v, P('Filter Morph').v, { marker: true, lw: 3 }); };
  setTimeout(paint, 0);
  ['Filter', 'Filter Shape', 'Filter Cutoff', 'Filter Reso', 'Filter Morph'].forEach((n) => bind(P(n), paint));
  fr.append(h('span', { class: 'ttl', text: 'FILTER' }), mb, cv,
    dropdown(shapeP, 150, 'Shape: the chosen filter’s variant.', () => S.shapes[Math.round(modelP.v)] || ['Default']),
    ...[['Filter Cutoff', 'Cutoff'], ['Filter Reso', 'Reso'], ['Filter Morph', 'Morph'], ['Filter Send', 'Send'], ['Filter Mix', 'Mix']].map(([n, l]) => knob(P(n), l, 'var(--echo)', n.replace('Filter ', 'Filter: ') + (n === 'Filter Send' ? ' (how much goes into the filter; 0 % bypasses it)' : n === 'Filter Mix' ? ' (how much of its result you hear)' : '') + '. The picture follows.', 30, 54)),
    seg(P('Filter Place'), ['Out', 'In', 'Loop'], 'Place. Out: on every tap’s echo, each with its own filter (so taps can lock it). In: before the memory. Loop: in the repeats.'),
    tapFiltChip(), ...diceBtns('filter'));
  bind(modelP, () => fire(shapeP.id));
}
function tapFiltChip() { // v0.4.6: how many taps of this pattern have their own filter, and what they do with the Filter
  const p = P('Tap Filters'), b = h('button', { class: 'btn sm', 'data-pop': '1', style: 'white-space:nowrap' });
  const paint = () => { const n = curPat().taps.filter((t) => t[8]).length, m = Math.round(p.v); b.textContent = n ? n + ' tap filters · ' + ['as made', 'follow', 'off'][m] + ' ▾' : 'Tap filters ▾'; b.classList.toggle('on', n > 0 && m !== 2); };
  bind(p, paint); S.tapFiltPaint = paint;
  b.onclick = () => menuFor(b, [{ head: 'THE TAPS’ OWN FILTERS' }, ...p.labels.map((l, k) => ({ label: (Math.round(p.v) === k ? '✓ ' : '   ') + l, small: ['each tap’s filter as the pattern made it', 'Cutoff moves them too (the default)', 'every tap unfiltered'][k], fn: () => setParam(p, k) })),
    '-', { label: 'Clear them from this pattern', small: curPat().taps.filter((t) => t[8]).length + ' taps', fn: () => { remember(); curPat().taps.forEach((t) => (t[8] = 0)); sendPat(); paint(); toast('The taps’ own filters cleared'); } }]);
  b.onmouseenter = () => hint('Some patterns (Tapographic, Juba, Sleet) give each tap its own filter, before the Filter here. Follow: Cutoff moves them too. Off: none. Each tap’s is in its ⋯ menu.'); b.onmouseleave = () => hint();
  return b;
}
function filterMenu(anchor) { // v0.4.6: a compact list; hover shows the curve, a click picks it and closes
  const modelP = P('Filter'), shapeP = P('Filter Shape'), cur = Math.round(modelP.v);
  const prev = h('canvas', { width: 600, height: 120, style: 'width:300px;height:60px;border-radius:6px;border:1px solid var(--line);background:var(--raised)' });
  const about = h('div', { class: 'hint', style: 'font-size:11px;min-height:28px;line-height:1.35' });
  const show = (i) => { const n = S.models[i] || 'None', d = FDESC[n] || ['', '']; drawCurve(prev, n, i === cur ? shapeName() : (S.shapes[i] || [''])[0], i === cur ? P('Filter Cutoff').v : 24, i === cur ? P('Filter Reso').v : 0.45, i === cur ? P('Filter Morph').v : 0, { marker: true, lw: 3 }); about.textContent = n + (d[0] ? ': ' + d[0] : ''); };
  const list = h('div', { style: 'max-height:300px;overflow:auto;margin-top:4px' });
  let lastGrp = null;
  const order = ['', 'STATE-VARIABLE AND MULTI-MODE', 'LADDERS AND CLASSICS', 'CHARACTER'];
  S.models.map((n, i) => [n, i]).sort((x, y) => order.indexOf(FGROUP(x[0])) - order.indexOf(FGROUP(y[0])) || x[1] - y[1]).forEach(([n, i]) => {
    const gname = FGROUP(n); if (gname !== lastGrp && gname) list.append(h('div', { class: 'fgrp', text: gname })); lastGrp = gname;
    const mc = h('canvas', { width: 64, height: 28, style: 'width:32px;height:14px' }); drawCurve(mc, n, (S.shapes[i] || [''])[0], 24, 0.45, 0, { lw: 3 });
    const it = h('div', { class: 'fitem' + (i === cur ? ' on' : ''), style: 'padding:3px 6px' }, mc, h('span', { text: n }), h('span', { class: 'hint', style: 'margin-left:auto;font-size:10px', text: (S.shapes[i] || []).length > 1 ? (S.shapes[i].length + ' shapes') : '' }));
    it.onmouseenter = () => show(i);
    it.onclick = () => { setParam(modelP, i); setParam(shapeP, 0); closePop(); toast(n + ((S.shapes[i] || []).length > 1 ? ': pick its shape beside it' : '')); };
    list.append(it);
  });
  show(cur);
  openPop(anchor, h('div', { class: 'col', style: 'width:300px;gap:4px' }, prev, about, list));
}

// ----- the pages (bottom)
const TABS = [['character', 'Character'], ['roll', 'Piano roll'], ['resonator', 'Resonator'], ['space', 'Space'], ['weather', 'Weather'], ['droplet', 'Droplet'], ['lfos', 'LFOs'], ['mod', 'Modulation'], ['follower', 'Follower'], ['snap', 'Snapshots'], ['spectral', 'Spectral'], ['time', 'Time & MIDI']];
const anySpectral = () => S.pats.some((p) => p.taps.some((t) => t[5] === 2));
function buildTabs() {
  const t = $('tabs'); t.innerHTML = '';
  if (S.tab === 'spectral' && !anySpectral()) S.tab = 'character';
  S.tabSpec = anySpectral();
  TABS.forEach(([k, l]) => { if (k === 'spectral' && !S.tabSpec) return; t.append(h('button', { class: 'tab' + (S.tab === k ? ' on' : ''), text: l, onclick: () => { S.tab = k; buildTabs(); buildPage(); } })); });
  t.append(h('div', { class: 'sp' }), h('span', { class: 'hint', style: 'white-space:nowrap', text: 'each section has its own ⚄' }));
}
const MODBARS = [], SNAPPAINT = [];
let views = {};
function buildPage() {
  const pg = $('page'); pg.innerHTML = ''; MODBARS.length = 0; SNAPPAINT.length = 0; views = {};
  const k = S.tab;
  if (k === 'character') pageCharacter(pg);
  else if (k === 'space') pageSpace(pg);
  else if (k === 'droplet') pageDroplet(pg);
  else if (k === 'follower') pageFollower(pg);
  else if (k === 'lfos') pageLfos(pg);
  else if (k === 'resonator') pageResonator(pg);
  else if (k === 'weather') pageWeather(pg);
  else if (k === 'roll') pageRoll(pg);
  else if (k === 'mod') pageMod(pg);
  else if (k === 'snap') buildSnap(pg);
  else if (k === 'spectral') pageSpectral(pg);
  else if (k === 'time') pageTime(pg);
}
// ----- v0.4.3: the Resonator, its own page (laid out like Gullay's Hymn: what rings, how it rings, how much)
function pageResonator(pg) {
  const col = 'var(--pitch)', K = (n, l, help) => knob(P(n), l, col, help, 54, 76);
  const cv = h('canvas', { id: 'resCv', width: 900, height: 220, style: 'width:100%;flex:1 1 0;min-height:0;height:0;border-radius:8px;border:1px solid var(--line)' });
  pg.append(cardT('RING', [toggle(P('Resonator'), 'On', 'The Resonator (after Gullay’s Tune): each echo rings at its own note.', true), ...diceBtns('pitch')], 'flex:0 0 300px',
      h('div', { class: 'row', style: 'gap:8px' }, h('span', { class: 'lbl', style: 'width:58px', text: 'MODEL' }), dropdown(P('Resonator Model'), 110, 'String: a plucked string. Modal: a struck bar (bell-like). Comb: metallic, brighter.', null, true)),
      h('div', { class: 'row', style: 'gap:8px' }, h('span', { class: 'lbl', style: 'width:58px', text: 'WHERE' }), seg(P('Resonator Place'), ['Taps', 'Loop'], 'Taps: each echo rings at its note. Loop: one ring in the repeats, on the Root.', true)),
      h('div', { class: 'row', style: 'gap:8px' }, h('span', { class: 'lbl', style: 'width:58px', text: 'NOTE' }), seg(P('Resonator Tuning'), ['Fixed', 'Tap’s note'], 'Tap’s note: it rings at each tap’s pitch (above the Root). Fixed: always the Root plus Tune.', true)),
      h('div', { class: 'row', style: 'gap:8px;align-items:center' }, K('Resonator Tune', 'Tune', 'Tune: the ring above or below the note.'), h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Each echo rings at its note; turn Tune to ring a fifth or an octave away.' }))),
    cardT('SHAPE', [h('span', { class: 'hint', text: 'how it rings' })], 'flex:1', cv,
      h('div', { class: 'row', style: 'gap:6px;justify-content:space-evenly' }, K('Resonator Decay', 'Decay', 'Decay: how long it rings.'), K('Resonator Bright', 'Bright', 'Bright: how much of the ring’s top end lasts.'), K('Resonator Spread', 'Spread', 'Spread: each tap’s ring a little off the others.'))),
    cardT('OUTPUT', [], 'flex:0 0 220px', h('div', { class: 'row', style: 'gap:6px;justify-content:space-evenly;flex:1;align-items:center' }, K('Resonator Drive', 'Drive', 'Drive: saturation in the ring.'), K('Resonator Mix', 'Mix', 'Mix: how much of the ring you hear.')),
      h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Mix at 100\u00a0% is all ring.' })));
  ['Resonator', 'Resonator Model', 'Resonator Decay', 'Resonator Bright', 'Resonator Spread', 'Resonator Tune', 'Resonator Drive'].forEach((n) => P(n) && bind(P(n), () => drawRes()));
  setTimeout(drawRes, 0);
}
function drawRes() {
  const cv = $('resCv'); if (!cv || S.tab !== 'resonator') return;
  if (cv.clientWidth > 0) { const hh = Math.max(80, Math.round(cv.clientHeight * cv.width / cv.clientWidth)); if (hh !== cv.height) cv.height = hh; }
  const g = cv.getContext('2d'), W = cv.width, H = cv.height, on = P('Resonator').v >= 0.5, pos = (n) => toPos(P(n), P(n).v);
  const model = Math.round(P('Resonator Model').v), dec = 0.08 + 0.9 * pos('Resonator Decay'), br = pos('Resonator Bright'), sp = pos('Resonator Spread'), dr = pos('Resonator Drive');
  g.fillStyle = CV.lane; g.fillRect(0, 0, W, H); g.strokeStyle = CV.line; g.lineWidth = 1; g.beginPath(); g.moveTo(0, H / 2); g.lineTo(W, H / 2); g.stroke();
  const parts = model === 1 ? [[1, 1], [2.76, 0.6], [5.4, 0.4], [8.9, 0.25]] : model === 2 ? [[1, 1], [3, 0.5], [5, 0.33], [7, 0.25], [9, 0.2]] : [[1, 1], [2, 0.5], [3, 0.33], [4, 0.25], [5, 0.2], [6, 0.16]];
  const wave = (x, det) => { let v = 0; parts.forEach(([f, a], k) => { const keep = Math.exp(-x * (1 - br) * k * 2.2 / dec); v += a * keep * Math.sin(2 * Math.PI * f * x * 26 * det); }); return v; };
  const env = (x) => Math.exp(-x * 3.2 / dec);
  // the envelope
  g.fillStyle = CV.pitch; g.globalAlpha = on ? 0.13 : 0.06; g.beginPath(); g.moveTo(0, H / 2); for (let i = 0; i <= W; i += 4) g.lineTo(i, H / 2 - env(i / W) * H * 0.44); for (let i = W; i >= 0; i -= 4) g.lineTo(i, H / 2 + env(i / W) * H * 0.44); g.fill(); g.globalAlpha = 1;
  // a few taps' rings, spread apart
  const copies = sp > 0.02 ? 3 : 1;
  for (let c = 0; c < copies; ++c) { const det = 1 + (c - 1) * sp * 0.06; g.strokeStyle = CV.pitch; g.globalAlpha = (on ? 1 : )PTHTML"
R"PTHTML(0.35) * (c === 1 || copies === 1 ? 1 : 0.35); g.lineWidth = c === 1 || copies === 1 ? 2.2 : 1.4; g.beginPath();
    for (let i = 0; i <= W; i += 2) { const x = i / W; let v = wave(x, det) * env(x) * 0.62; v = Math.tanh(v * (1 + dr * 4)) / Math.tanh(1 + dr * 4) ; const y = H / 2 - v * H * 0.44; i ? g.lineTo(i, y) : g.moveTo(i, y); } g.stroke(); }
  g.globalAlpha = 1; g.fillStyle = CV.dim; g.font = '600 ' + Math.round(H * 0.075) + 'px -apple-system,sans-serif';
  g.fillText((P('Resonator Model').labels[model] || '') + (on ? '' : ' · off'), 10, Math.round(H * 0.11));
}
function pageCharacter(pg) { // v0.4.3: four cards, big knobs
  const mini = (g) => h('button', { class: 'ib', style: 'width:22px;height:20px;font-size:11px', text: '⚄', title: 'Randomize ' + g, onclick: (e) => { remember(); const w = e.shiftKey ? S.wild * 0.3 : S.wild; (CHAR_PARTS[g] || []).forEach((n) => rollParam(P(n), w)); toast('Rolled ' + g); } });
  const K = (p, l, help) => knob(p, l, null, help, 62, 74);
  const knobs = (...k) => h('div', { class: 'row', style: 'gap:6px;justify-content:space-evenly;flex:1;align-items:center' }, ...k);
  const foot = (...k) => h('div', { class: 'row', style: 'gap:6px;justify-content:center;flex-wrap:wrap;min-height:20px' }, ...k);
  pg.append(
    cardT('CLARITY', [mini('Clarity')], 'flex:1.15',
      modeKnobs(P('Clarity Bits'), () => { const m = Math.round(P('Clarity Bits').v);
        return [K(P('Memory Rate'), 'Rate', 'Clarity Rate: the memory runs slower (darker, grainier repeats). 48 kHz: clear.'),
          ...(m === 1 ? [K(P('16-bit Headroom'), 'Headroom', '16-bit Headroom: where it clips. Lower: it clips sooner (harder, crunchier repeats); 0 dB as before.')] : []),
          ...(m === 2 ? [K(P('12-bit Roll-off'), 'Roll-off', '12-bit Roll-off: where the top end goes (12 kHz as before; lower is darker, like older units).'), K(P('12-bit Grain'), 'Grain', '12-bit Grain: the hiss and grain under the 12 bits (25 % as before).')] : [])]; }),
      foot(seg(P('Clarity Bits'), ['Clean', '16-bit', '12-bit'], 'Clarity: Clean; 16-bit (clips hard at full level, as the Dual Looping Delay keeps it); 12-bit (an early digital delay: a 12 kHz roll-off, 12 bits with a little grain).', true))),
    cardT('GRIT', [mini('Grit')], 'flex:2',
      knobs(K(P('Bits'), 'Bits'), K(P('Grit Rate'), 'Rate'), K(P('Grit Mix'), 'Mix'), K(P('Grit Tilt'), 'Tilt', 'Tilt: which end of the spectrum takes the grit.'), K(P('Grit Noise'), 'Noise', 'Noise: hiss with the grit (the dice never raise it).')),
      foot(seg(P('Grit Place'), ['Loop', 'Out', 'In', 'Both'], 'Where the grit sits. Out: on every tap (taps can lock Bits, Rate and Mix). Loop: in the repeats. In: before the memory. Both: In and Out.', true),
        toggle(P('Grit Smooth'), 'Smooth', 'Smooth: softer steps.', true), toggle(P('Rate Follows Time'), 'Rate follows time', 'The sample rate drops as a tap’s delay gets longer (Gullay’s Chip).', true))),
    cardT('TAPE', [toggle(P('Tape'), 'On', 'Tape: every repeat through CHOW Tape’s hysteresis model (Drive, Sat, Bias). Its switch lives here only.', true), mini('Tape')], 'flex:1.25',
      knobs(K(P('Tape Drive'), 'Drive'), K(P('Tape Saturation'), 'Sat'), K(P('Tape Bias'), 'Bias')),
      foot(h('span', { class: 'hint', style: 'font-size:10.5px', text: 'CHOW Tape on every repeat' }))),
    cardT('DRIVE', [mini('Drive')], 'flex:1.6',
      modeKnobs(P('Drive Type'), () => { const t = Math.round(P('Drive Type').v), own = { 3: ['Fuzz Bias', 'Bias', 'Bias: pushes the fuzz off centre, so the quiet parts gate and sputter.'], 4: ['Fold Symmetry', 'Symmetry', 'Symmetry: one side folds sooner than the other (more even harmonics).'],
          5: ['Rectify Half/Full', 'Half/Full', 'Half: only the top of the wave flips up (gnarly, octave-ish). Full: both halves (a clean octave up).'], 6: ['Crush Bits', 'Bits', 'Bits: a ceiling on the bit depth; Drive crushes further below it (16: Drive alone sets it).'] }[t];
        return [K(P('Drive'), 'Drive', 'Drive, on every tap (taps can lock it); level-matched.'), K(P('Drive Tone'), 'Tone', 'Tone: after the drive, darker (left) or brighter (right).'), ...(own ? [K(P(own[0]), own[1], own[2])] : [])]; }),
      foot(seg(P('Drive Type'), null, 'Three’s Company’s drives: Warm, Push, Bite, Fuzz, Fold, Rectify, Crush.', true))));
}
// v0.4.3: a row of knobs that changes with a mode (Drive's type, Clarity's bits)
function modeKnobs(p, make) {
  const row = h('div', { class: 'row', style: 'gap:6px;justify-content:space-evenly;flex:1;align-items:center' });
  let last = null; const fill = () => { const m = Math.round(p.v); if (m === last) return; last = m; row.innerHTML = ''; row.append(...make()); };
  bind(p, fill); fill(); return row;
}
const CHAR_PARTS = { Clarity: ['Clarity Bits', 'Memory Rate', '16-bit Headroom', '12-bit Roll-off', '12-bit Grain'], Grit: ['Bits', 'Grit Rate', 'Grit Mix', 'Grit Tilt', 'Grit Smooth', 'Rate Follows Time', 'Grit Place'], Tape: ['Tape Drive', 'Tape Saturation', 'Tape Bias'], Drive: ['Drive', 'Drive Type', 'Drive Tone', 'Fuzz Bias', 'Fold Symmetry', 'Rectify Half/Full', 'Crush Bits'] };
// ----- Follower (v0.4): how loud something is, as a moving control; the sidechain; Duck
const FOL = { inH: [], fH: [], dH: [] };
function pageFollower(pg) {
  const sc = S.sc != null ? S.sc : -1;
  const scLine = h('span', { class: 'hint', id: 'scState' });
  const paintSc = () => { const e = $('scState'); if (!e) return; const v = S.sc != null ? S.sc : -1; e.textContent = v < 0 ? 'none from the host yet' : v > 0.0005 ? 'receiving' : 'connected, silent'; };
  void sc;
  pg.append(cardT('LISTENS TO', diceBtns('follower'), 'flex:0 0 300px',
    seg(P('Follower Listens To'), ['Input', 'Sidechain (DAW)', 'Both'], 'Input: what comes into Patter. Sidechain: another track in your DAW, through Patter’s sidechain input. Both: the louder of the two.'),
    h('div', { style: 'border:1px dashed var(--faint);border-radius:8px;padding:6px 8px;display:flex;flex-direction:column;gap:3px' }, h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'lbl', text: 'SIDECHAIN' }), scLine),
      h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Send a track to Patter’s sidechain input (Bitwig: the device header).' })),
    h('div', { class: 'row', style: 'gap:2px;align-items:center;margin-top:auto' }, // v0.4.7: one row (the card ran over)
      h('div', { class: 'col', style: 'gap:3px' }, h('span', { class: 'lbl', text: 'CHANNEL' }), seg(P('Follower Channel'), ['L+R', 'Left', 'Right', 'Side'], 'Which channel it listens to.', true)),
      h('div', { class: 'sp' }),
      knob(P('Follower Low Cut'), 'Low cut', null, 'Only hear part of it: a low cut on what it listens to (only the hats: 6 kHz).', 30, 56), knob(P('Follower High Cut'), 'High cut', null, 'Only hear part of it: a high cut on what it listens to (only the kick: 150 Hz).', 30, 66))));
  const cv = h('canvas', { class: 'view', id: 'folView', width: 1140, height: 250, style: 'width:100%;flex:1 1 0;height:0;min-height:0' });
  pg.append(cardT('ENVELOPE', [h('span', { class: 'hint', text: 'grey: what it hears · blue: the follower' })], 'flex:1', cv,
    h('div', { class: 'row', style: 'justify-content:space-evenly' }, knob(P('Follower Attack'), 'Attack'), knob(P('Follower Release'), 'Release'), knob(P('Follower Gain'), 'Gain'), knob(P('Follower Threshold'), 'Threshold', null, 'Threshold: below this it reads 0; Gate mode opens above it.')),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: 'MODE' }), seg(P('Follower Mode'), ['Smooth', 'Gate', 'Peak hold'], 'Smooth: follows the level. Gate: on or off at the threshold. Peak hold: up at once, held a moment, then the release.', true),
      h('span', { class: 'lbl', text: 'OUTPUT' }), seg(P('Follower Output'), ['Rises when loud', 'Falls when loud'], 'Which way it moves.', true))));
  const routes = h('div', { class: 'col', style: 'gap:4px' });
  const paintRoutes = () => { routes.innerHTML = ''; let n = 0;
    for (let k = 1; k <= 8; ++k) { const sp = P('Mod ' + k + ' Source'); if (!sp || sp.labels[Math.round(sp.v)] !== 'Follower') continue; ++n;
      routes.append(h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'hint', text: '→' }), dropdown(P('Mod ' + k + ' Target'), 130, 'Where route ' + k + ' goes.', null, true), bipBar(P('Mod ' + k + ' Amount'), k))); }
    if (!n) routes.append(h('span', { class: 'hint', text: 'No routes from the Follower yet.' })); };
  paintRoutes();
  const dcv = h('canvas', { class: 'view', id: 'duckView', width: 600, height: 90, style: 'width:100%;height:45px;flex:none;margin-top:auto' });
  pg.append(cardT('WHERE IT GOES', [h('button', { class: 'btn sm', text: '+ Route', onclick: () => { addRoute('Follower', 'Filter Cutoff', 0.4); paintRoutes(); } })], 'flex:0 0 340px',
    h('span', { class: 'hint', style: 'font-size:10.5px', text: '“Follower” is a source in Modulation: these are the same routes.' }), routes,
    h('div', { style: 'height:1px;background:var(--line)' }),
    h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'ttl', text: 'DUCK' }), h('div', { class: 'sp' }), toggle(P('Duck'), 'On', 'Duck: the echoes step back while the follower is up (with Sidechain: under another track).', true)),
    h('div', { class: 'row', style: 'gap:6px' }, knob(P('Duck Amount'), 'Amount'), h('div', { class: 'col', style: 'gap:4px' }, h('span', { class: 'hint', text: 'release' }), seg(P('Duck Release'), ['Fast', 'Medium', 'Slow', 'Very slow'], 'How fast the echoes come back.', true))), dcv));
  paintSc();
  S.folPaint = () => { paintSc(); drawFollower(); };
}
function drawFollower() {
  const cv = $('folView'); if (!cv) return; { const hh = Math.round(cv.clientHeight * cv.width / Math.max(1, cv.clientWidth)); if (hh > 40 && hh !== cv.height) cv.height = hh; } const g = cv.getContext('2d'), W = cv.width, H = cv.height;
  g.fillStyle = CV.raised; g.fillRect(0, 0, W, H);
  const thr = P('Follower Threshold'), y = (v) => H - 8 - Math.max(0, Math.min(1, v)) * (H - 16);
  const ty = y((thr.v + 72) / 72); g.strokeStyle = CV.lock; g.setLineDash([8, 8]); g.lineWidth = 2; g.beginPath(); g.moveTo(0, ty); g.lineTo(W, ty); g.stroke(); g.setLineDash([]);
  g.fillStyle = CV.lock; g.font = '20px -apple-system,sans-serif'; g.fillText('threshold', 10, ty - 6);
  const n = FOL.fH.length, dx = W / 180;
  g.beginPath(); g.moveTo(W - n * dx, H - 8); FOL.inH.forEach((v, i) => g.lineTo(W - (n - i) * dx, y(v))); g.lineTo(W, H - 8); g.closePath(); g.fillStyle = CV.lane; g.fill(); g.strokeStyle = CV.faint; g.lineWidth = 1.5; g.stroke();
  g.beginPath(); FOL.fH.forEach((v, i) => (i ? g.lineTo : g.moveTo).call(g, W - (n - i) * dx, y(v))); g.strokeStyle = CV.rain; g.lineWidth = 4; g.stroke();
  const d = $('duckView'); if (!d) return; const gd = d.getContext('2d'), w = d.width, hh = d.height; gd.fillStyle = CV.raised; gd.fillRect(0, 0, w, hh);
  const on = P('Duck').v >= 0.5, amt = P('Duck Amount').v;
  gd.beginPath(); FOL.fH.forEach((v, i) => (i ? gd.lineTo : gd.moveTo).call(gd, w - (n - i) * (w / 180), 10 + (on ? amt * v : 0) * (hh - 20))); gd.strokeStyle = CV.pitch || CV.smooth; gd.lineWidth = 3; gd.stroke();
  gd.fillStyle = CV.dim; gd.font = '18px -apple-system,sans-serif'; gd.fillText('the echoes’ level', 10, hh - 8);
}

// ----- Space: the umbrella from above, the person under it from the side
const tapAz = (t) => ((t[22] || 0) * Math.PI) / 180; // v0.4.2: each tap's own direction (Pan no longer moves it)
function drawDropShape(g, x, y, r, col, sel, alpha) {
  g.globalAlpha = alpha == null ? 1 : alpha; g.fillStyle = col; g.beginPath(); g.moveTo(x, y - r * 1.9); g.bezierCurveTo(x + r * 0.35, y - r * 1.2, x + r, y - r * 0.4, x + r, y + r * 0.1);
  g.arc(x, y + r * 0.1, r, 0, Math.PI, false); g.bezierCurveTo(x - r, y - r * 0.4, x - r * 0.35, y - r * 1.2, x, y - r * 1.9); g.fill();
  if (sel) { g.strokeStyle = CV.ink; g.lineWidth = 3; g.stroke(); } g.globalAlpha = 1;
}
function umbrellaTop(g, cx, cy,)PTHTML"
R"PTHTML( R) {
  for (let k = 0; k < 8; ++k) { const a0 = k * Math.PI / 4 - Math.PI / 2, a1 = a0 + Math.PI / 4; g.beginPath(); g.moveTo(cx, cy); g.lineTo(cx + R * Math.cos(a0), cy + R * Math.sin(a0)); g.lineTo(cx + R * Math.cos(a1), cy + R * Math.sin(a1)); g.closePath(); g.fillStyle = k % 2 ? '#e4e7f6' : '#c9cdee'; g.fill(); g.strokeStyle = CV.space; g.lineWidth = 2; g.stroke(); }
  g.fillStyle = CV.space; g.beginPath(); g.arc(cx, cy, R * 0.07, 0, Math.PI * 2); g.fill();
}
const tapCol = (t) => (t[5] === 1 ? CV.smooth : t[5] === 2 ? CV.spec : CV.rain);
function paintMini() {
  const cv = $('miniSpace'); if (!cv) return; const g = cv.getContext('2d'), W = cv.width, H = cv.height; g.clearRect(0, 0, W, H);
  g.fillStyle = CV.raised; g.fillRect(0, 0, W, H);
  const on = P('Space') && P('Space').v >= 0.5; g.globalAlpha = on ? 1 : 0.5; umbrellaTop(g, W / 2, H / 2, 34); g.globalAlpha = 1;
  curPat().taps.forEach((t, i) => { const a = tapAz(t), f = 0.7 + 0.3 * t[15]; drawDropShape(g, W / 2 + 88 * f * Math.sin(a), H / 2 - 44 * f * Math.cos(a) + 5, 6, tapCol(t), i === S.sel, on ? 1 : 0.5); });
}
function paintSpace() { paintMini(); if (S.tab === 'space') paintSpacePage(); }
const SPM = (d) => 0.5 * Math.pow(40, d); // a tap's distance (0..1) in metres
const SP_RIM = 40; // the 20 m ring sits this far inside the edge, clear of the front/back/L/R labels
const SP_HEAD = 34; // the listener's head on the top view (canvas px): the nearest place (0.5 m) is just outside it
const spR = (m, R) => SP_HEAD + (Math.log(Math.max(0.5, m) / 0.5) / Math.log(40)) * (R - SP_HEAD); // metres to radius (a log scale)
function pageSpace(pg) {
  const top = h('canvas', { class: 'view', id: 'spTop', width: 420, height: 420, style: 'width:206px;height:206px;cursor:crosshair;touch-action:none' });
  const side = h('canvas', { class: 'view', id: 'spSide', width: 260, height: 420, style: 'width:128px;height:206px;cursor:crosshair;touch-action:none' });
  views.top = top, views.side = side;
  const pt = (cv, e) => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * cv.width / r.width, (e.clientY - r.top) * cv.height / r.height]; };
  const snapA = (a) => { const sn = S.spSnap || 0; return sn ? Math.round(a / sn) * sn : Math.round(a); };
  top.onpointerdown = (e) => { e.preventDefault(); try { top.setPointerCapture(e.pointerId); } catch (x) {} const W = top.width, c = W / 2, R = W / 2 - SP_RIM; const [x, y] = pt(top, e);
    const near = []; curPat().taps.forEach((t, i) => { const a = tapAz(t), r = spR(SPM(t[15]), R); const d = Math.hypot(c + r * Math.sin(a) - x, c - r * Math.cos(a) - y); if (d < 40) near.push([d, i]); });
    near.sort((p, q) => p[0] - q[0]); let best = near.length ? near[0][1] : -1;
    { const stack = near.filter((n) => n[0] - near[0][0] < 4).map((n) => n[1]).sort((p, q) => p - q); if (stack.length > 1) { const k = stack.indexOf(S.sel); best = stack[(k + 1) % stack.length]; } } // drops on one spot: each click takes the next
    if (best >= 0) { S.sel = best; showTap(); drawEditor(); paintSpacePage(); } const t = selTap(); if (!t) return; remember();
    const mv = (ev) => { const [mx, my] = pt(top, ev), dx = mx - c, dy = c - my; t[22] = snapA(Math.atan2(dx, dy) * 180 / Math.PI); t[15] = Math.max(0, Math.min(1, (Math.hypot(dx, dy) - SP_HEAD) / (R - SP_HEAD))); spDragPaint(); };
    if (best < 0) mv(e); top.onpointermove = mv; top.onpointerup = top.onpointercancel = () => { top.onpointermove = null; afterTap(); paintSpacePage(); }; };
  side.onpointerdown = (e) => { e.preventDefault(); try { side.setPointerCapture(e.pointerId); } catch (x) {} const t = selTap(); if (!t) return toast('Pick a tap first'); remember();
    const mv = (ev) => { const [mx, my] = pt(side, ev), cx = 40, cy = side.height / 2; t[14] = Math.max(-1, Math.min(1, Math.atan2(cy - my, Math.max(1, mx - cx)) / (Math.PI / 2))); spDragPaint(); };
    mv(e); side.onpointermove = mv; side.onpointerup = side.onpointercancel = () => { side.onpointermove = null; afterTap(); paintSpacePage(); }; };
  const snapSeg = h('div', { class: 'seg sm' }); [[0, 'Off'], [15, '15°'], [30, '30°']].forEach(([v, l]) => snapSeg.append(h('button', { text: l, class: (S.spSnap || 0) === v ? 'on' : '', onclick: () => { S.spSnap = v; buildPage(); } })));
  pg.append(cardT('PLACES', [h('span', { class: 'hint', text: 'snap' }), snapSeg, toggle(P('Space'), 'Space', 'Space: the echoes placed around your head (each tap its own place; Pan is not used while Space is on). Top view: drag a drop for direction and distance (rings at 1, 4 and 20 m). Side: drag for height.', true), ...diceBtns('space')], 'flex:0 0 368px',
    h('div', { class: 'row', style: 'gap:8px;align-items:flex-start' }, top, side)));
  const sel = h('div', { class: 'col', style: 'gap:8px;flex:1;justify-content:space-between', id: 'spSel' });
  pg.append(h('div', { class: 'card', style: 'flex:0 0 312px' }, sel));
  const table = h('div', { id: 'spTable', class: 'col', style: 'gap:2px;overflow:auto;flex:1 1 0;min-height:44px' });
  pg.append(cardT('ROOM AND LISTENER', [], 'flex:1', h('div', { style: 'flex:1 1 0;min-height:0;display:grid;grid-template-columns:minmax(0,1fr) 1px 252px;gap:10px' },
    h('div', { style: 'display:flex;flex-direction:column;justify-content:space-between' }, h('div', { style: 'display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:8px 0;justify-items:center' }, knob(P('Space Mix'), 'Mix', 'var(--space)', null, 30), knob(P('Room'), 'Reflections', 'var(--space)', 'Reflections: four close walls around you.', 30, 62), knob(P('Space Size'), 'Size', 'var(--space)', 'Size: every distance scaled.', 30), knob(P('Room Size'), 'Room size', 'var(--space)', null, 30, 58), knob(P('Air'), 'Air', 'var(--space)', 'Air: far taps lose their highs.', 30),
      knob(P('Head Size'), 'Head', 'var(--space)', 'Head size: how far apart your ears are (the time between them).', 30), knob(P('Front/Back'), 'Front/back', 'var(--space)', 'How much darker a tap is behind you.', 30, 60), knob(P('Head Shadow'), 'Shadow', 'var(--space)', 'Head shadow: how much your head darkens the far ear.', 30), knob(P('Room Damping'), 'Damping', 'var(--space)', null, 30, 56), knob(P('Orbit'), 'Orbit', 'var(--space)', 'Orbit: turns every tap around you.', 30)),
    h('div', { class: 'row', style: 'gap:8px;justify-content:space-between' }, labelled('DISTANCE', seg(P('Distance Law'), ['Real', 'Gentle', 'Flat'], 'How level falls with distance. Real: as in a room (1/r). Gentle: softer. Flat: distance only darkens.', true),
      ), toggle(P('Doppler'), 'Doppler', 'Doppler: the sound takes time to travel, so a tap that moves bends its pitch.', true))),
    h('div', { style: 'background:var(--line)' }), h('div', { style: 'display:flex;flex-direction:column;gap:4px;min-height:0' }, h('span', { class: 'lbl', text: 'EVERY TAP' }), table))));
  paintSpacePage();
}
// while dragging: only the two views, the readouts and the pattern message, once a frame
function spDragPaint() { if (spDragPaint.f) return; spDragPaint.f = requestAnimationFrame(() => { spDragPaint.f = 0; paintTop(); paintSide(); spReadouts(); sendPat(); }); }
function spReadouts() { const t = selTap(); if (!t) return; document.querySelectorAll('#spSel [data-rd]').forEach((e) => { const f = SP_RD[e.dataset.rd]; if (f) e.textContent = f(t); }); }
const SP_RD = { a: (t) => { const v = Math.round(t[22] || 0); return (v > 0 ? 'R ' : v < 0 ? 'L ' : '') + Math.abs(v) + '°' + (Math.abs(v) > 90 ? ' (back)' : ''); }, e: (t) => Math.round((t[14] || 0) * 90) + '°', d: (t) => { const m = SPM(t[15] || 0); return (m < 10 ? m.toFixed(1) : Math.round(m)) + ' m'; } };
function paintSpacePage() { paintTop(); paintSide(); paintSpaceSel(); paintSpaceTable(); }
function paintTop() {
  const cv = $('spTop'); if (!cv) return; const g = cv.getContext('2d'), W = cv.width, c = W / 2, R = W / 2 - SP_RIM, on = P('Space') && P('Space').v >= 0.5;
  g.fillStyle = CV.raised; g.fillRect(0, 0, W, W);
  [1, 4, 20].forEach((m) => { const r = spR(m, R); g.strokeStyle = CV.line; g.lineWidth = 2; g.setLineDash([6, 8]); g.beginPath(); g.arc(c, c, r, 0, 7); g.stroke(); g.setLineDash([]); g.fillStyle = CV.dim; g.font = '18px -apple-system,sans-serif'; g.fillText(m + ' m', c + r * 0.72 + 3, c - r * 0.72 - 3); });
  g.fillStyle = CV.dim; g.font = '700 18px -apple-system,sans-serif'; g.fillText('front', c - 22, 18); g.fillText('back', c - 18, W - 4); g.fillText('L', 4, c + 6); g.fillText('R', W - 14, c + 6);
  g.globalAlpha = on ? 1 : 0.5; umbrellaTop(g, c, c, 26); g.globalAlpha = 1;
  curPat().taps.forEach((t, i) => { const a = tapAz(t), r = spR(SPM(t[15]), R), x = c + r * Math.sin(a), y = c - r * Math.cos(a), sel = i === S.sel;
    if (sel && t[23] > 0.01) { const w = t[23] * Math.PI / 4; g.fillStyle = CV.space; g.globalAlpha = 0.18; g.beginPath(); g.moveTo(c, c); g.arc(c, c, r + 16, a - w - Math.PI / 2, a + w - Math.PI / 2); g.closePath(); g.fill(); g.globalAlpha = 1; }
    if (sel && t[24] === 1) { g.strokeStyle = CV.space; g.lineWidth = 2; g.setLineDash([4, 6]); g.beginPath(); g.arc(c, c, r, 0, 7); g.stroke(); g.setLineDash([]); }
    drawDropShape(g, x, y + 8, sel ? 10 : 8, tapCol(t), sel, on ? (t[0] ? 1 : 0.4) : 0.45);
    g.fillStyle = CV.ink; g.font = '700 17px -apple-system,sans-serif'; g.fillText(String(i + 1), x + 12, y - 4); });
}
function paintSide() {
  const cv = $('spSide'); if (!cv) return; const g = cv.getContext('2d'), W = cv.width, H = cv.height, cx = 40, cy = H / 2, R = Math.min(W - 60, H / 2 - 20);
  g.fillStyle = CV.raised; g.fillRect(0, 0, W, H);
  g.strokeStyle = CV.line; g.lineWidth = 2; g.beginPath(); g.arc(cx, cy, R, -Math.PI / 2, Math.PI / 2); g.stroke(); g.beginPath(); g.moveTo(cx, cy); g.lineTo(cx + R, cy); g.stroke();
  g.fillStyle = CV.space; g.beginPath(); g.arc(cx, cy, 16, 0, 7); g.fill(); g.fillStyle = CV.dim; g.font = '700 17px -apple-system,sans-serif'; g.fillText('above', cx + 4, 20); g.fillText('below', cx + 4, H - 6);
  curPat().taps.forEach((t, i) => { const el = (t[14] || 0) * Math.PI / 2, x = cx + R * Math.cos(el), y = cy - R * Math.sin(el); drawDropShape(g, x, y + 8, i === S.sel ? 10 : 7, tapCol(t), i === S.sel, t[0] ? 1 : 0.4); });
}
function paintSpaceSel() {
  const box = $('spSel'); if (!box) return; box.innerHTML = ''; const t = selTap();
  if (!t) { box.append(h('div', { class: 'col', style: 'gap:8px' }, h('span', { class: 'ttl', text: 'SELECTED TAP' }), h('span', { class: 'hint', text: 'Click a drop (or a row of the table) to place that tap.' }))); return; }
  const step = (label, get, set, d, fmtv, help) => h('div', { class: 'row', style: 'gap:3px' }, h('span', { class: 'lbl', style: 'width:62px;font-size:9.5px', text: label }),
    h('button', { class: 'ib', text: '−', onclick: (e) => { remember(); set(get() - d * (e.shiftKey ? 0.2 : 1)); afterTap(); paintSpacePage(); } }),
    h('span', { style: 'min-width:50px;text-align:center;font-weight:700;font-size:11px', text: fmtv(get()), title: help || '' }),
    h('button', { class: 'ib', text: '+', onclick: (e) => { remember(); set(get() + d * (e.shiftKey ? 0.2 : 1)); afterTap(); paintSpacePage(); } }));
  const cl = (v, a, b) => Math.max(a, Math.min(b, v));
  const wrapA = (a) => ((((a + 180) % 360) + 360) % 360) - 180;
  const moves = h('div', { class: 'seg sm' }); ['Static', 'Orbit', 'Swing', 'Rise', 'Approach'].forEach((l, i) => moves.append(h('button', { text: l, class: (t[24] || 0) === i ? 'on' : '', onclick: () => { remember(); t[24] = i; afterTap(); paintSpacePage(); } })));
  box.append(h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'ttl', text: 'TAP ' + (S.sel + 1) }), h('div', { class: 'sp' }),
      h('button', { class: 'btn sm', text: 'Copy', onclick: () => { S.spClip = [t[22], t[14], t[15], t[23], t[24], t[25], t[26]]; toast('Place copied'); } }),
      h('button', { class: 'btn sm', text: 'Paste', onclick: () => { if (!S.spClip) return; remember(); [t[22], t[14], t[15], t[23], t[24], t[25], t[26]] = S.spClip; afterTap(); paintSpacePage(); } }),
      h('button',)PTHTML"
R"PTHTML( { class: 'btn sm', text: 'Mirror', title: 'Left becomes right', onclick: () => { remember(); t[22] = -(t[22] || 0); afterTap(); paintSpacePage(); } }),
      h('button', { class: 'ib', text: '⚄', title: 'A random place for this tap', onclick: () => { remember(); t[22] = Math.round(rnd() * 360 - 180); t[14] = Math.round((rnd() * 1.4 - 0.5) * 100) / 100; t[15] = Math.round(rnd() * 80) / 100; afterTap(); paintSpacePage(); } })),
    h('div', { class: 'row', style: 'gap:8px;align-items:center' },
      ...[['ANGLE', 'a'], ['HEIGHT', 'e'], ['DISTANCE', 'd']].map(([l, k]) => h('div', { class: 'col', style: 'gap:1px;min-width:64px' }, h('span', { class: 'lbl', style: 'font-size:9.5px', text: l }), h('span', { 'data-rd': k, style: 'font-weight:800;font-size:13px', text: SP_RD[k](t) }))),
      h('div', { class: 'sp' }),
      miniKnob('Width', () => t[23] || 0, (v) => (t[23] = v), 0, 1, 0, (v) => Math.round(v * 100) + ' %', { color: 'var(--space)', help: 'Width: how wide this tap spreads around its place.' })),
    h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Drag a drop: top view for direction and distance, side view for height.' }),
    h('div', { style: 'height:1px;background:var(--line)' }),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: 'MOVE' }), moves),
    h('div', { class: 'row', style: 'gap:10px;justify-content:center' }, miniKnob('Speed', () => (t[25] != null ? t[25] : 0.3), (v) => (t[25] = v), 0, 1, 0.3, (v) => (0.05 * Math.pow(2, v * 5.32)).toFixed(2) + ' Hz', { color: 'var(--space)', help: 'How fast it moves.' }),
      miniKnob('Range', () => (t[26] != null ? t[26] : 0.5), (v) => (t[26] = v), 0, 1, 0.5, (v) => Math.round(v * 100) + ' %', { color: 'var(--space)', help: 'How far it moves (Swing: ±90° at full; Rise: up and down; Approach: how near it comes).' })));
}
function paintSpaceTable() {
  const box = $('spTable'); if (!box) return; box.innerHTML = '';
  const MV = ['Static', 'Orbit', 'Swing', 'Rise', 'Approach'];
  box.append(h('div', { style: 'display:grid;grid-template-columns:16px 37px 46px 42px 42px minmax(0,1fr);gap:4px;font-size:10px;color:var(--dim);font-weight:700' }, ...['#', 'ANGLE', 'HEIGHT', 'DIST', 'WIDTH', 'MOVE'].map((x) => h('span', { text: x }))));
  curPat().taps.forEach((t, i) => box.append(h('div', { style: 'display:grid;grid-template-columns:16px 37px 46px 42px 42px minmax(0,1fr);gap:4px;font-size:11px;cursor:pointer;padding:1px 0;border-radius:4px;' + (i === S.sel ? 'background:var(--sel);font-weight:700' : ''), onclick: () => { selectTap(i); paintSpacePage(); } },
    h('span', { text: i + 1 }), h('span', { text: Math.round(t[22] || 0) + '°' }), h('span', { text: Math.round((t[14] || 0) * 90) + '°' }), h('span', { text: SPM(t[15] || 0).toFixed(1) + ' m' }), h('span', { text: Math.round((t[23] || 0) * 100) + '%' }), h('span', { text: MV[t[24] || 0] }))));
}
function drawWindow() { // Droplet's panes (v0.4.3): every tap's drop falls like rain; the puddle under it shows how far it moves that tap now
  if (S.tab !== 'droplet') return;
  // the drops fall at the droplets' own speed (v0.4.4): Rate (0.02-2.56 Hz, as the engine), or Sync's bars at the song's tempo
  const t = performance.now() / 1000, sync = P('Droplet Sync') && P('Droplet Sync').v >= 0.5;
  const hz = sync ? ((S.bpm || 120) / 60) / ([0.25, 0.5, 1, 2, 4, 8, 16][Math.round(P('Droplet Sync Rate').v)] * 4) : 0.02 * Math.pow(2, P('Droplet Rate').v * 7);
  const cyc = Math.max(0.06, Math.min(5, hz * 2)), spread = P('Droplet Speed Spread') ? P('Droplet Speed Spread').v : 0.4;
  S.dropPh = S.dropPh || {}; const dt = Math.min(0.2, t - (S.dropT || t)); S.dropT = t;
  for (let d = 0; d < 7; ++d) {
    const cv = $('pane' + d); if (!cv) continue; const g = cv.getContext('2d'), W = cv.width, H = cv.height, ground = H - 22;
    g.fillStyle = CV.lane; g.fillRect(0, 0, W, H); g.strokeStyle = CV.line; g.lineWidth = 2; g.strokeRect(1, 1, W - 2, H - 2);
    g.beginPath(); g.moveTo(0, ground); g.lineTo(W, ground); g.stroke();
    const taps = curPat().taps, n = Math.max(1, taps.length), on = Math.round(P('Droplet ' + (d + 1) + ' Target').v) > 0, dir = Math.round((P('Droplet ' + (d + 1) + ' Direction') || { v: 0 }).v);
    for (let i = 0; i < taps.length; ++i) {
      let v = (S.dv || [])[i * 7 + d] || 0; v = dir === 1 ? 0.5 * (v + 1) : dir === 2 ? -0.5 * (v + 1) : v;
      const key = i * 7 + d; S.dropPh[key] = ((S.dropPh[key] != null ? S.dropPh[key] : wxHash(i + d * 13)) + dt * cyc * Math.pow(2, spread * (2 * wxHash(i * 3 + 1) - 1))) % 1; // phase advances, so a Rate change takes effect at once
      const x = (i + 0.5) / n * W, colW = W / n, ph = S.dropPh[key], y = 10 + ph * (ground - 22);
      const col = on ? CV.rain : CV.faint;
      // the puddle: left of the drop when it pulls the setting down, right when it pushes it up
      const pw = Math.max(-1, Math.min(1, v)) * (colW / 2 - 6); g.fillStyle = col; g.globalAlpha = on ? 0.85 : 0.4; g.fillRect(Math.min(x, x + pw), ground + 6, Math.abs(pw), 7); g.globalAlpha = 1;
      g.fillStyle = CV.line; g.fillRect(x - 1, ground + 3, 2, 13);
      // the ripple where the last drop landed
      if (on && ph < 0.25) { g.strokeStyle = col; g.globalAlpha = 1 - ph * 4; g.lineWidth = 2; g.beginPath(); g.ellipse(x, ground, 6 + ph * 60 * (0.3 + Math.abs(v)), 3 + ph * 10, 0, 0, 7); g.stroke(); g.globalAlpha = 1; }
      drawDropShape(g, x, y, i === S.sel ? 9 : 7, col, i === S.sel, on ? 1 : 0.6); }
  }
}
const modUsesDrops = () => false;
function addRoute(srcName, tgtName, amt) {
  for (let k = 1; k <= 16; ++k) { const s = P('Mod ' + k + ' Source'), t = P('Mod ' + k + ' Target'); if (Math.round(s.v) === 0 || Math.round(t.v) === 0) {
    remember(); setParam(s, Math.max(0, s.labels.indexOf(srcName))); if (tgtName) setParam(t, Math.max(0, t.labels.indexOf(tgtName))); setParam(P('Mod ' + k + ' Amount'), amt == null ? 0.5 : amt);
    toast('Route ' + k + ': ' + srcName + (tgtName ? ' → ' + tgtName : ' (pick its target)')); if (S.tab === 'mod') buildPage(); return k; } }
  toast('All 16 routes are in use'); return -1;
}
// ----- Weather (v0.4.1: its own tab)
// ----- v0.4.3: the Weather picture, from a clear sky through showers to a hurricane (header and the Weather page)
const WX_STAGES = [[0.04, 'Clear'], [0.18, 'Light shower'], [0.34, 'Shower'], [0.5, 'Rain'], [0.66, 'Downpour'], [0.82, 'Storm'], [1.01, 'Hurricane']];
const wxStage = (w) => { for (const [t, n] of WX_STAGES) if (w < t) return n; return 'Hurricane'; };
const wxNow = () => (S.weatherNow != null ? S.weatherNow : P('Weather') ? P('Weather').v : 0);
const wxHash = (i) => { const x = Math.sin(i * 127.1 + 311.7) * 43758.5453; return x - Math.floor(x); };
function drawWeather(cv, w, t) {
  const g = cv.getContext('2d'), W = cv.width, H = cv.height, sm = W < 200;
  const dark = Math.min(1, w * 1.25);
  const sky = g.createLinearGradient(0, 0, 0, H);
  sky.addColorStop(0, mixHex(mixHex(CV.raised, '#9fd0f0', 0.55), '#2b3440', dark)); sky.addColorStop(1, mixHex(mixHex(CV.raised, '#e8f4fb', 0.6), '#46525e', dark));
  g.fillStyle = sky; g.fillRect(0, 0, W, H);
  // the sun, fading as the clouds come in
  const sunA = Math.max(0, 1 - w / 0.22);
  if (sunA > 0) { const sx = W * 0.72, sy = H * 0.34, sr = H * 0.16; g.globalAlpha = sunA; g.fillStyle = '#ffd25a'; g.beginPath(); g.arc(sx, sy, sr, 0, 7); g.fill();
    g.strokeStyle = '#ffd25a'; g.lineWidth = Math.max(1.5, H * 0.025); for (let k = 0; k < 8; ++k) { const a = k * Math.PI / 4 + t * 0.3; g.beginPath(); g.moveTo(sx + Math.cos(a) * sr * 1.35, sy + Math.sin(a) * sr * 1.35); g.lineTo(sx + Math.cos(a) * sr * 1.75, sy + Math.sin(a) * sr * 1.75); g.stroke(); } g.globalAlpha = 1; }
  // the hurricane: a turning spiral behind the clouds
  if (w > 0.82) { const k = (w - 0.82) / 0.18, cx = W * 0.5, cy = H * 0.42; g.save(); g.translate(cx, cy); g.rotate(-t * (1.5 + 3 * k)); g.globalAlpha = 0.25 + 0.5 * k; g.strokeStyle = '#dfe6ec'; g.lineWidth = Math.max(2, H * 0.05);
    for (let arm = 0; arm < 3; ++arm) { g.beginPath(); for (let s = 0; s <= 40; ++s) { const u = s / 40, a = arm * 2.094 + u * 4.2, r = u * H * 0.62; s ? g.lineTo(Math.cos(a) * r, Math.sin(a) * r) : g.moveTo(Math.cos(a) * r, Math.sin(a) * r); } g.stroke(); }
    g.restore(); g.globalAlpha = 1; }
  // clouds: more of them, lower and darker with the weather
  const nc = w < 0.04 ? 0 : 1 + Math.round(w * 4), cloud = mixHex('#ffffff', '#3d4752', Math.min(1, w * 1.1));
  for (let c = 0; c < nc; ++c) { const drift = (t * (6 + 30 * w) * (sm ? 0.4 : 1) + wxHash(c) * W * 2) % (W * 1.5) - W * 0.25, cy = H * (0.12 + 0.18 * wxHash(c + 9)) + w * H * 0.06, s = H * (0.13 + 0.07 * wxHash(c + 3));
    g.fillStyle = cloud; g.globalAlpha = 0.6 + 0.4 * Math.min(1, w * 2); g.beginPath(); g.arc(drift, cy, s, 0, 7); g.arc(drift + s * 0.9, cy - s * 0.35, s * 1.1, 0, 7); g.arc(drift + s * 1.9, cy, s * 0.95, 0, 7); g.rect(drift, cy, s * 1.9, s * 0.7); g.fill(); }
  g.globalAlpha = 1;
  // rain, always falling (slanting with the wind)
  const n = Math.round(Math.pow(w, 1.2) * (sm ? 40 : 140)), wind = w > 0.45 ? (w - 0.45) * (w > 0.82 ? 3.2 : 1.6) : 0, len = H * (0.05 + 0.12 * w), spd = H * (0.9 + 2.6 * w);
  g.strokeStyle = mixHex('#7fb6e6', '#cfe3f3', dark); g.lineWidth = Math.max(1, H * (sm ? 0.03 : 0.012)); g.lineCap = 'round';
  for (let i = 0; i < n; ++i) { const ph = (t * spd / H * (0.8 + 0.4 * wxHash(i + 50)) + wxHash(i)) % 1, y = ph * (H + len) - len, x = ((wxHash(i + 7) * (W + H)) - wind * y * 0.6 + W * 0.2) % (W + 20) - 10;
    g.beginPath(); g.moveTo(x, y); g.lineTo(x - wind * len * 0.6, y + len); g.stroke(); }
  // splashes on the ground
  if (w > 0.12 && !sm) { g.strokeStyle = mixHex('#7fb6e6', '#cfe3f3', dark); g.lineWidth = 1; const ns = Math.round(w * 10);
    for (let i = 0; i < ns; ++i) { const ph = (t * 1.3 + wxHash(i + 90)) % 1, x = wxHash(i + 40) * W, r = 2 + ph * 10; g.globalAlpha = 1 - ph; g.beginPath(); g.ellipse(x, H - 6, r, r * 0.3, 0, 0, 7); g.stroke(); } g.globalAlpha = 1; }
  // lightning in a storm
  if (w > 0.66) { const slot = Math.floor(t * (0.7 + 1.5 * (w - 0.66) * 3)), on = wxHash(slot) < 0.35 + 0.4 * (w - 0.66) && (t * 4) % 1 < 0.45;
    if (on) { g.fillStyle = 'rgba(255,255,255,0.18)'; g.fillRect(0, 0, W, H); g.strokeStyle = '#fff4b0'; g.lineWidth = Math.max(1.5, H * 0.03); g.beginPath(); let x = W * (0.2 + 0.6 * wxHash(slot + 3)), y = H * 0.25; g.moveTo(x, y);
      while (y < H * 0.85) { x += (wxHash(slot * 7 + y) - 0.5) * H * 0.2; y += H * 0.12; g.lineTo(x, y); } g.stroke(); } }
  if (!sm) { g.fillStyle = w > 0.4 ? '#ffffff' : CV.ink; g.font = '800 ' + Math.round(H * 0.11) + 'px -apple-system,sans-serif'; g.fillText(wxStage(w), 10, H - 10); }
}
function wxCanvas(id, w, h, css) { const cv = h_('canvas', { class: 'wx', id, width: w, height: h, style: css }); return cv; }
const h_ = (t, a) => h(t, a);
function wxLoop() {
  const list = document.querySelectorAll('canvas.wx'); if (list.length) { const t = performance.now() / 1000, w = wxNow(); list.forEach((cv) => drawWeather(cv, w, t)); }
  setTimeout(() => requestAnimationFrame(wxLoop), 33);
}
function pageWeather(pg) {
  const big = knob(P('Weather'), 'Weather', 'var(--rain)', 'Weather: one knob from a clear sky to a storm; it moves everything ticked here, each by its own depth.', 64, 96);
  const name = h('span', { style: 'font-size:15px;font-weight:800' });
  const paintName = () => { name.textContent = wxStage(wxNow()); if (S.wxHeadName) S.wxHeadName(); };
  bind(P('Weather'), paintName); S.weatherName = paintName;
  const what = h('div', { class: 'seg sm', style: 'flex:none' }); ['Depths', 'Moves', 'Both'].forEach((l, i) => what.append(h('button', { text: l, class: (S.wRoll || 0) === i ? 'on' : '', onclick: () => { S.wRoll = i; buildPage(); } })));
  const wild = h('input', { type: 'range', min: 0, max: 100, value: Math.round((S.wWild != null ? S.wWild : 0.5) * 100), style: 'width:90px', 'aria-label': 'How wild' }); wild.oninput = () => (S.wWild = wild.value / 100);
  const roll = () => )PTHTML"
R"PTHTML({ remember(); const wl = S.wWild != null ? S.wWild : 0.5; WNAMES.forEach((n) => { const dp = P('Weather Depth ' + n), on = P('Weather Moves ' + n);
    if ((S.wRoll || 0) !== 1) setParam(dp, Math.max(0, Math.min(1, dp.v + (rnd() * 2 - 1) * wl))); if ((S.wRoll || 0) !== 0) setParam(on, rnd() < 0.25 * wl ? 0 : 1); }); buildPage(); };
  pg.append(cardT('WEATHER', [], 'flex:0 0 320px',
    h('div', { class: 'row', style: 'gap:10px;align-items:center' }, big, h('canvas', { class: 'wx', width: 420, height: 224, style: 'flex:1;min-width:0;height:100px;border-radius:9px;border:1px solid var(--line)' })),
    h('div', { class: 'row', style: 'gap:8px;flex-wrap:wrap' }, seg(P('Weather Curve'), ['Gentle', 'Even', 'Quick'], 'Curve: how fast the weather comes in as you turn the knob.', true), h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Clear: exactly as set.' })),
    h('div', { style: 'height:1px;background:var(--line)' }),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: 'DRIFT' }), toggle(P('Weather Drift'), 'On', 'Drift: the sky changes by itself, a slow random walk around the knob.', true), knob(P('Weather Drift Range'), 'Range', 'var(--rain)', 'How far it drifts from the knob.', 30, 52),
      h('div', { class: 'col', style: 'gap:3px' }, h('span', { class: 'hint', text: 'every' }), seg(P('Weather Drift Every'), ['1 bar', '4', '8', '16'], 'How often the drift picks a new place (it glides there).', true)))));
  const bars = h('div', { style: 'flex:1;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:4px 18px;align-content:space-evenly' });
  const paint = () => { bars.innerHTML = ''; const w = S.weatherNow != null ? S.weatherNow : P('Weather').v, c = Math.round(P('Weather Curve').v), amt = c === 0 ? w * w : c === 2 ? Math.sqrt(w) : w;
    WNAMES.forEach((n) => { const dp = P('Weather Depth ' + n), on = P('Weather Moves ' + n), isOn = on.v >= 0.5;
      const bar = h('div', { class: 'wbar', style: 'height:18px' }, h('i', { style: 'width:' + (isOn ? dp.v * 100 : 0) + '%' }), h('b', { style: 'top:5px;height:8px;width:' + (isOn ? dp.v * amt * 100 : 0) + '%' }));
      const setFrom = (e) => { const r = bar.getBoundingClientRect(); setParam(dp, Math.max(0, Math.min(1, (e.clientX - r.left) / r.width))); paint(); };
      bar.onpointerdown = (e) => { bar.setPointerCapture(e.pointerId); setFrom(e); bar.onpointermove = setFrom; bar.onpointerup = () => (bar.onpointermove = null); };
      bars.append(h('div', { style: 'display:grid;grid-template-columns:100px minmax(0,1fr) 38px auto;gap:5px;align-items:center;' + (isOn ? '' : 'opacity:.5') },
        h('button', { class: 'btn sm', style: 'text-align:left;overflow:hidden;white-space:nowrap;font-size:11px;padding:0 6px;' + (isOn ? '' : 'text-decoration:line-through'), text: n, onclick: () => { setParam(on, isOn ? 0 : 1); paint(); } }), bar,
        h('span', { class: 'kv', style: 'background:var(--pill);color:var(--onpill);border-radius:5px;padding:0 5px;font-size:10.5px;font-weight:700;text-align:center', text: Math.round(dp.v * 100) + '%' }),
        wayPick(P('Weather Way ' + n), [1, 2, 0], n + ': → the usual way as the storm grows, ← the other way, ↔ both ways (it swings).', true))); }); };
  paint(); S.weatherBars = paint;
  pg.append(cardT('WHAT IT MOVES', [h('span', { class: 'hint', text: 'light: depth · dark: now · click a name to leave it out' })], 'flex:1', bars,
    h('div', { class: 'row', style: 'gap:6px;margin-top:2px' }, h('span', { class: 'lbl', style: 'white-space:nowrap', text: '⚄ ROLL' }), what, h('span', { class: 'hint', style: 'white-space:nowrap', text: 'how wild' }), wild, h('button', { class: 'btn sm on', text: '⚄ Roll', onclick: roll }))));
  pg.append(cardT('YOUR OWN', [h('button', { class: 'btn sm', text: '+ Add', onclick: () => { if (addRoute('Weather', null, 0.5) > 0) buildPage(); } })], 'flex:0 0 290px', weatherOwn()));
}
// v0.4.3: Weather's own destinations: Modulation routes whose source is Weather (they show on the Modulation page too)
function weatherOwn() {
  const box = h('div', { class: 'col', style: 'gap:5px;overflow:auto;flex:1 1 0;min-height:0' }), src = P('Mod 1 Source'), wi = src ? src.labels.indexOf('Weather') : -1;
  let n = 0;
  for (let k = 1; k <= 16; ++k) { const sp = P('Mod ' + k + ' Source'), tp = P('Mod ' + k + ' Target'), ap = P('Mod ' + k + ' Amount'), wp = P('Mod ' + k + ' Swing');
    if (!sp || Math.round(sp.v) !== wi) continue; ++n;
    const way = h('div', { class: 'seg sm', style: 'flex:none' }), cur = () => (Math.round(wp.v) === 1 ? 1 : ap.v < 0 ? 0 : 2);
    ['←', '↔', '→'].forEach((l, i) => way.append(h('button', { text: l, style: 'min-width:0;padding:0 4px;font-size:11px', onclick: () => { if (i === 1) setParam(wp, 1); else { setParam(wp, 0); setParam(ap, (i === 0 ? -1 : 1) * Math.abs(ap.v || 0.5)); } paintW(); } })));
    const paintW = () => [...way.children].forEach((b, i) => b.classList.toggle('on', cur() === i)); bind(ap, paintW); bind(wp, paintW);
    box.append(h('div', { style: 'display:grid;grid-template-columns:100px minmax(0,1fr) auto 22px;gap:5px;align-items:center' }, dropdown(tp, 100, 'Where this goes as the weather turns.', null, true), bipBar(ap, k - 1), way,
      h('button', { class: 'ib', style: 'width:22px;height:22px', text: '×', title: 'Remove', onclick: () => { remember(); setParam(sp, 0); setParam(tp, 0); setParam(ap, 0); buildPage(); } }))); }
  if (!n) box.append(h('span', { class: 'hint', text: 'Anything else the weather should move: + Add, pick where it goes and how far. ← lowers it as the storm grows, → raises it, ↔ swings it both ways.' }));
  else box.append(h('span', { class: 'hint', style: 'font-size:10.5px', text: 'These are Modulation routes from Weather; the nine on the left are always here.' }));
  return box;
}
// ----- the piano roll (v0.4.1): the pattern's notes as blocks, by key or by semitone
let PRL = { W: 2480, H: 540, kw: 120, top: 28, vel: 80 };
function pageRoll(pg) {
  { const ts = curPat().taps.map((t) => Math.round(t[3])); if (S.rollLo == null || S.rollFor !== S.slotEdit) { S.rollFor = S.slotEdit; S.rollLo = ts.length ? Math.min(...ts) - 2 : -7; } }
  const bySemi = !!S.editSemi, editSeg = h('div', { class: 'seg sm' });
  ['Key', 'Semitone'].forEach((l, i) => editSeg.append(h('button', { text: l, class: (bySemi ? 1 : 0) === i ? 'on' : '', onclick: () => { S.editSemi = i === 1; buildPage(); showTap(); } })));
  const cv = h('canvas', { id: 'rollCv', width: PRL.W, height: PRL.H, style: 'width:100%;flex:1 1 0;min-height:0;height:0;border-radius:8px;border:1px solid var(--line);touch-action:none;cursor:crosshair' });
  const card = cardT('PIANO ROLL', [h('span', { class: 'hint', text: 'edit by' }), editSeg, h('button', { class: 'btn sm', text: '▾', title: 'Lower', onclick: () => { S.rollLo -= bySemi ? 3 : 2; drawRoll(); } }), h('button', { class: 'btn sm', text: '▴', title: 'Higher', onclick: () => { S.rollLo += bySemi ? 3 : 2; drawRoll(); } }),
    h('button', { class: 'ib', text: '⚄', title: 'A random melody on the scale (rhythm stays)', onclick: () => { remember(); rollPattern({ Melody: 1 }, S.wild); } })], 'flex:1', cv,
  );
  card.firstChild.insertBefore(h('span', { class: 'hint', style: 'margin-left:8px', text: 'click: a note · drag: pitch and step · right edge: how long · double-click: delete · scroll: up and down · bottom strip: velocity' }), card.firstChild.children[1]);
  pg.append(card);
  rollInput(cv);
  setTimeout(drawRoll, 0);
}
function rollRows() { // the rows shown: scale notes (Key) or every semitone, from S.rollLo up
  const sc = SCALES[scaleNow()], bySemi = !!S.editSemi || !sc.length, rows = [];
  let st = S.rollLo; while (rows.length < (bySemi ? 13 : 9)) { if (bySemi || sc.includes(((st % 12) + 12) % 12)) rows.push(st); ++st; }
  return rows.reverse(); // top first
}
function rollGeom() { const p = curPat(), rows = rollRows(), rh = (PRL.H - PRL.top - PRL.vel) / rows.length, iw = PRL.W - PRL.kw - 10;
  return { p, rows, rh, iw, xOfB: (b) => PRL.kw + (b / p.len) * iw, bOfX: (x) => ((x - PRL.kw) / iw) * p.len, yOfSt: (st) => { let i = rows.indexOf(st); if (i < 0) { let best = 0; rows.forEach((r, k) => { if (Math.abs(r - st) < Math.abs(rows[best] - st)) best = k; }); i = best; } return PRL.top + i * rh; } }; }
function drawRoll() {
  const cv = $('rollCv'); if (!cv || S.tab !== 'roll') return; if (cv.clientWidth > 0) { const hh = Math.max(240, Math.round(cv.clientHeight * PRL.W / cv.clientWidth)); if (hh !== PRL.H) { PRL.H = hh; cv.height = hh; } } const g = cv.getContext('2d'), G = rollGeom(), p = G.p, root = rootNow(), sc = SCALES[scaleNow()];
  g.clearRect(0, 0, PRL.W, PRL.H); g.fillStyle = CV.lane; g.fillRect(0, 0, PRL.W, PRL.H);
  G.rows.forEach((st, i) => { const y = PRL.top + i * G.rh, inSc = !sc.length || sc.includes(((st % 12) + 12) % 12), isRoot = ((st % 12) + 12) % 12 === 0;
    g.fillStyle = isRoot ? CV.sel : inSc ? CV.raised : CV.lane; g.fillRect(PRL.kw, y, PRL.W - PRL.kw, G.rh); g.strokeStyle = CV.line; g.lineWidth = 1; g.beginPath(); g.moveTo(PRL.kw, y); g.lineTo(PRL.W, y); g.stroke();
    const black = [1, 3, 6, 8, 10].includes(((root + st) % 12 + 12) % 12);
    g.fillStyle = black ? CV.ink : CV.raised; g.fillRect(0, y + 1, PRL.kw - 6, G.rh - 2); g.fillStyle = black ? CV.raised : CV.ink; g.font = '700 ' + Math.min(26, Math.round(G.rh * 0.6)) + 'px -apple-system,sans-serif';
    g.fillText(noteName(root + st), 10, y + G.rh * 0.72); });
  const steps = Math.round(p.len * p.grid);
  for (let k = 0; k <= steps; ++k) { const x = G.xOfB(k / p.grid); g.strokeStyle = onBeat(k / p.grid) ? CV.faint : CV.line; g.lineWidth = onBeat(k / p.grid / 4) ? 3 : 1; g.beginPath(); g.moveTo(x, PRL.top); g.lineTo(x, PRL.H - PRL.vel); g.stroke();
    if (onBeat(k / p.grid) && k < steps) { g.fillStyle = CV.dim; g.font = '20px -apple-system,sans-serif'; g.fillText(String(Math.round(k / p.grid) + 1), x + 4, 20); } }
  const stepW = G.iw / Math.max(1, steps);
  p.taps.forEach((t, i) => { const x = G.xOfB(t[1] - 1 / p.grid), y = G.yOfSt(Math.round(t[3])), hold = t[11] >= 0.999, w = hold ? stepW : Math.max(stepW * 0.6, t[11] * G.iw), sel = i === S.sel;
    g.globalAlpha = t[0] ? 1 : 0.4; g.fillStyle = sel ? CV.lock : t[5] === 1 ? CV.smooth : t[5] === 2 ? CV.spec : CV.rain; g.fillRect(x + 2, y + 2, w - 4, G.rh - 4);
    if (hold) { g.fillStyle = g.fillStyle; g.globalAlpha = 0.25; g.fillRect(x + w - 2, y + G.rh * 0.35, Math.min(stepW * 2, PRL.W - x - w), G.rh * 0.3); g.globalAlpha = t[0] ? 1 : 0.4; }
    g.fillStyle = '#fff'; g.font = '700 ' + Math.min(24, Math.round(G.rh * 0.55)) + 'px -apple-system,sans-serif'; g.fillText(pcName(root + heardSt(t) - transposeNow()) + (t[21] ? '•' : ''), x + 8, y + G.rh * 0.7);
    const vh = (PRL.vel - 16) * t[6]; g.fillStyle = sel ? CV.lock : CV.tap; g.fillRect(x + stepW * 0.3, PRL.H - 6 - vh, stepW * 0.4, vh); g.globalAlpha = 1; });
  g.strokeStyle = CV.line; g.beginPath(); g.moveTo(PRL.kw, PRL.H - PRL.vel + 4); g.lineTo(PRL.W, PRL.H - PRL.vel + 4); g.stroke();
  g.fillStyle = CV.dim; g.font = '20px -apple-system,sans-serif'; g.fillText('velocity', 10, PRL.H - 30);
  const px = G.xOfB((S.pos || 0) * p.len); g.strokeStyle = CV.smooth; g.lineWidth = 2; g.beginPath(); g.moveTo(px, PRL.top); g.lineTo(px, PRL.H); g.stroke();
}
function rollInput(cv) {
  let drag = null;
  const pos = (e) => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * PRL.W / r.width, (e.clientY - r.top) * PRL.H / r.height]; };
  const hitNote = (mx, my) => { const G = rollGeom(), steps = Math.round(G.p.len * G.p.grid), stepW = G.iw / Math.max(1, steps);
    for (let i = G.p.taps.length - 1; i >= 0; --i) { const t = G.p.taps[i], x = G.xOfB(t[1] - 1 / G.p.grid), y = G.yOfSt(Math.round(t[3])), w = t[11] >= 0.999 ? stepW : Math.max(stepW * 0.6, t[11] * G.iw);
      if (mx >= x && mx <= x + w && my >= y && my <= y + G.rh) return { i, edge: mx > x + w - 14 }; } return null; };
  const rowAt = (my) => { const G = rollGeom(); const k = Math.max(0, Math.min)PTHTML"
R"PTHTML((G.rows.length - 1, Math.floor((my - PRL.top) / G.rh))); return G.rows[k]; };
  cv.onpointerdown = (e) => { const [mx, my] = pos(e), G = rollGeom(), p = G.p; cv.setPointerCapture(e.pointerId);
    if (my > PRL.H - PRL.vel) { const hn = p.taps.findIndex((t) => Math.abs(G.xOfB(t[1] - 0.5 / p.grid) - mx) < G.iw / Math.max(1, Math.round(p.len * p.grid)) / 2); if (hn >= 0) { remember(); drag = { kind: 'vel', i: hn }; S.sel = hn; cv.onpointermove(e); } return; }
    const hit = hitNote(mx, my);
    if (hit) { S.sel = hit.i; const t = p.taps[hit.i]; remember(); drag = hit.edge ? { kind: 'len', i: hit.i } : { kind: 'move', i: hit.i, mx, my, b0: t[1], st0: t[3] }; showTap(); drawRoll(); drawEditor(); return; }
    if (mx < PRL.kw) return;
    const b = Math.max(1, Math.min(Math.round(p.len * p.grid), Math.floor(G.bOfX(mx) * p.grid) + 1)) / p.grid, st = rowAt(my);
    if (p.taps.some((t) => Math.abs(t[1] - b) < 1e-4)) return;
    remember(); const t = newTap(b); t[3] = st; t[21] = SCALES[scaleNow()].length && !SCALES[scaleNow()].includes(((st % 12) + 12) % 12) ? 1 : 0; p.taps.push(t); sortTaps(p); S.sel = p.taps.indexOf(t); afterTap(); drawRoll(); };
  cv.onpointermove = (e) => { if (!drag) return; const [mx, my] = pos(e), G = rollGeom(), p = G.p, t = p.taps[drag.i]; if (!t) return;
    if (drag.kind === 'vel') t[6] = Math.max(0.05, Math.min(1, (PRL.H - 6 - my) / (PRL.vel - 16)));
    else if (drag.kind === 'len') { const end = G.bOfX(mx), startB = t[1] - 1 / p.grid; t[11] = Math.max(0.02, Math.min(1, (end - startB) / p.len)); if (t[11] > 0.97) t[11] = 1; }
    else { const db = Math.round((G.bOfX(mx) - G.bOfX(drag.mx)) * p.grid) / p.grid, nb = Math.max(1 / p.grid, Math.min(p.len, drag.b0 + db)); if (!p.taps.some((o, k) => k !== drag.i && Math.abs(o[1] - nb) < 1e-4)) t[1] = nb;
      const st = rowAt(my); t[3] = st; t[21] = S.editSemi && SCALES[scaleNow()].length && !SCALES[scaleNow()].includes(((st % 12) + 12) % 12) ? 1 : 0; }
    drawRoll(); drawEditor(); };
  cv.onpointerup = () => { if (drag) { if (drag.kind === 'move') sortTaps(curPat()); drag = null; afterTap(); drawRoll(); } };
  cv.ondblclick = (e) => { const [mx, my] = pos(e), hit = hitNote(mx, my); if (!hit) return; remember(); curPat().taps.splice(hit.i, 1); S.sel = -1; afterTap(); drawRoll(); };
  cv.onwheel = (e) => { e.preventDefault(); S.rollLo += (e.deltaY < 0 ? 1 : -1) * (e.shiftKey ? 12 : 1); drawRoll(); };
}
function pageDroplet(pg) {
  S.dvHist = {};
  const sync = P('Droplet Sync'), rateBox = h('div');
  const fill = () => { rateBox.innerHTML = ''; rateBox.append(sync.v >= 0.5 ? labelled('RATE', dropdown(P('Droplet Sync Rate'), 74, 'One slow cycle per this many bars, locked to the song.', null, true)) : knob(P('Droplet Rate'), 'Rate', 'var(--rain)', 'Rate: the speed of the slowest movement.')); };
  bind(sync, fill);
  pg.append(cardT('DROPLET', diceBtns('droplet'), 'flex:0 0 330px',
    h('div', { class: 'row', style: 'gap:6px' }, toggle(sync, 'Sync', 'Sync: locked to the song (one slow cycle per the bars set); off: Free, at Rate.', true), seg(P('Droplet Motion'), ['Smooth', 'Stepped'], 'Smooth: it glides. Stepped: it holds, then jumps (8 steps a cycle).', true)),
    h('div', { style: 'display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:2px 0;justify-items:center' }, knob(P('Droplet'), 'Droplet', 'var(--rain)', 'Droplet: how much of it there is (taps can lock it).', 30), rateBox, knob(P('Droplet Slew'), 'Slew', 'var(--rain)', 'Slew: in Stepped, how much of a step the jump takes.', 30),
      knob(P('Droplet Depth'), 'Depth', 'var(--rain)', 'Depth: how far every droplet reaches.', 30), knob(P('Droplet Follow'), 'Follow', 'var(--rain)', 'Follow: louder input, more movement (the Follower).', 30),
      knob(P('Droplet Speed Spread'), 'Spread', 'var(--rain)', 'Speed spread (per tap): each tap a little faster or slower than the others.', 30), knob(P('Droplet Share'), 'Share', 'var(--rain)', 'Share (per tap): 0 every tap moves on its own; 100 % they all move together.', 30)),
    h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Gullay’s Sway as rain on a window: every tap has slow movements at rates that never line up.' })));
  const grid = h('div', { style: 'display:grid;grid-template-columns:repeat(4,minmax(0,1fr));grid-template-rows:repeat(2,minmax(0,1fr));gap:6px 8px;flex:1 1 0;min-height:0' }); // v0.4.7: two rows that fit (the second ran under the footer)
  for (let d = 0; d < 7; ++d) {
    grid.append(h('div', { class: 'col', style: 'gap:3px;min-width:0;min-height:0' }, h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'lbl', text: (d + 1) + '' }), dropdown(P('Droplet ' + (d + 1) + ' Target'), 96, 'Droplet ' + (d + 1) + ': where it goes (each tap’s own setting).', null, true), h('div', { class: 'sp' }), wayPick(P('Droplet ' + (d + 1) + ' Direction'), [2, 0, 1], 'Which way it moves the setting. ←: only down (left on its slider). ↔: both ways. →: only up.')),
      bipBar(P('Droplet ' + (d + 1) + ' Amount'), -1), h('canvas', { id: 'pane' + d, width: 520, height: 130, style: 'width:100%;flex:1 1 0;min-height:24px;height:0;border-radius:7px' })));
  }
  grid.append(h('div', { class: 'col', style: 'gap:4px;justify-content:center' }, h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Each pane is one droplet; every tap’s drop falls in it. The puddle under a drop shows how far it moves that tap’s setting now: left, down; right, up. ← ↔ →: only down, both ways, only up.' })));
  pg.append(cardT('THE SEVEN DROPLETS', [h('span', { class: 'hint', text: 'each its own destination and amount' })], 'flex:1', grid));
  setTimeout(drawWindow, 0);
}
// v0.4.3: which way a slider's movement goes: ← one way (down), ↔ both, → the other (up); vals: the value each arrow sets
function wayPick(p, vals, help, tight) {
  const sg = h('div', { class: 'seg sm', style: 'flex:none' }); if (!p) return sg;
  ['←', '↔', '→'].forEach((l, i) => sg.append(h('button', { text: l, style: tight ? 'min-width:0;padding:0 4px;font-size:11px' : 'min-width:22px', onclick: () => setParam(p, vals[i]) })));
  bind(p, () => [...sg.children].forEach((b, i) => b.classList.toggle('on', Math.round(p.v) === vals[i])));
  if (help) { sg.onmouseenter = () => hint(help); sg.onmouseleave = () => hint(); }
  return sg;
}
// ----- Modulation
function bipBar(p, k) {
  const el = h('div', { class: 'bip' }), fill = h('i'), live = h('b'), txt = h('span');
  el.append(fill, live, txt);
  bind(p, () => { const x = (p.v + 1) / 2; fill.style.left = (Math.min(x, 0.5) * 100) + '%'; fill.style.width = (Math.abs(x - 0.5) * 100) + '%'; txt.textContent = p.t || fmt(p, p.v); });
  MODBARS.push(() => { const m = S.mod[k] || 0; live.style.left = ((m + 1) / 2 * 100) + '%'; live.style.display = Math.abs(m) > 0.0005 ? 'block' : 'none'; });
  el.onpointerdown = (e) => { e.preventDefault(); el.setPointerCapture(e.pointerId); post('begin ' + p.id); const set = (ev) => { const r = el.getBoundingClientRect(); setParam(p, ((ev.clientX - r.left) / r.width) * 2 - 1); }; set(e); el.onpointermove = set; el.onpointerup = () => { el.onpointermove = null; post('end ' + p.id); }; };
  el.ondblclick = () => setParam(p, p.def);
  el.oncontextmenu = (e) => { e.preventDefault(); learnMenu(p, e.clientX, e.clientY); };
  return el;
}
function pageMod(pg) {
  const depth = h('div', { class: 'row', style: 'gap:0;flex-wrap:wrap' }, ...['LFO 1', 'LFO 2', 'LFO 3', 'Random', 'Follower', 'Wheel', 'Velocity'].map((n) => knob(P(n + ' Depth'), n, 'var(--rain)', n + ' Depth: every route from it, scaled (0-200 %).', 28, 54)));
  const rows = h('div', { style: 'flex:1;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:2px 16px;align-content:space-between' });
  const clip = S.modClip;
  for (let i = 1; i <= 16; ++i) {
    const sp = P('Mod ' + i + ' Source'), tp = P('Mod ' + i + ' Target'), ap = P('Mod ' + i + ' Amount'), wp = P('Mod ' + i + ' Swing');
    const roll = h('button', { class: 'ib', style: 'width:22px;height:22px;font-size:12px', text: '⚄', title: 'A random route here', onclick: () => { remember(); setParam(sp, 1 + Math.floor(rnd() * (sp.labels.length - 1))); setParam(tp, 1 + Math.floor(rnd() * (tp.labels.length - 1))); setParam(ap, Math.round((rnd() * 1.2 - 0.6) * 100) / 100); } });
    const cp = h('button', { class: 'ib', style: 'width:22px;height:22px;font-size:11px', text: '⧉', title: 'Copy this route (click another’s ⧉ with shift to paste)', onclick: (e) => { if (e.shiftKey && S.modClip) { remember(); setParam(sp, S.modClip[0]); setParam(tp, S.modClip[1]); setParam(ap, S.modClip[2]); setParam(wp, S.modClip[3]); toast('Pasted into route ' + i); } else { S.modClip = [sp.v, tp.v, ap.v, wp.v]; toast('Route ' + i + ' copied: shift-click another ⧉ to paste'); } } });
    rows.append(h('div', { style: 'display:grid;grid-template-columns:16px 92px 118px minmax(0,1fr) 76px 22px 22px;gap:4px;align-items:center' }, h('span', { class: 'hint', text: i }),
      dropdown(sp, 92, null, null, true), dropdown(tp, 118, null, null, true), bipBar(ap, i - 1), seg(wp, ['→', '↔', '↑'], 'Swing. →: as the source moves. ↔: both ways around the knob. ↑: one way, up from the knob.', true), roll, cp));
  }
  void clip;
  pg.append(cardT('SOURCES', [], 'flex:0 0 250px', h('span', { class: 'lbl', text: 'DEPTH OF EACH SOURCE' }), depth,
      h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'lbl', text: 'RANDOM' }), valuePill(P('Random Rate')), h('span', { class: 'hint', text: 'how often' })),
      h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Right-click any knob to modulate it, then drag it for the depth.' })),
    cardT('ROUTES', [h('span', { class: 'hint', text: 'the green line: each route moving now' }), ...diceBtns('mod')], 'flex:1', rows));
}
// ----- LFOs (Gullay's): made shapes or a drawn curve; its own target, and the Modulation page
const LFO_SHAPES = ['Drawn', 'Sine', 'Triangle', 'Ramp', 'Square', 'Pump', 'Swell', 'Bounce', 'Stairs', 'S&H', 'Steps'];
const LFO_PTS = { 2: [[0, 0, 1], [0.25, 1, 1], [0.75, -1, 1], [1, 0, 1]], 3: [[0, -1, 1], [1, 1, 1]], 4: [[0, 1, 1], [0.5, 1, 1], [0.5, -1, 1], [1, -1, 1]], 5: [[0, -1, 1], [0.85, 1, 0.35], [1, 1, 1]],
  6: [[0, -1, 1], [0.9, 1, 3], [0.9, -1, 1], [1, -1, 1]], 7: [[0, 1, 1], [0.28, -1, 2], [0.46, 0.35, 0.5], [0.62, -1, 2], [0.74, -0.35, 0.5], [0.84, -1, 2], [0.92, -0.75, 0.5], [1, -1, 2]],
  8: [[0, -1, 1], [0.25, -1, 1], [0.25, -0.33, 1], [0.5, -0.33, 1], [0.5, 0.33, 1], [0.75, 0.33, 1], [0.75, 1, 1], [1, 1, 1]],
  9: [[0, 0.42, 1], [0.125, 0.42, 1], [0.125, -0.81, 1], [0.25, -0.81, 1], [0.25, 0.13, 1], [0.375, 0.13, 1], [0.375, 0.95, 1], [0.5, 0.95, 1], [0.5, -0.37, 1], [0.625, -0.37, 1], [0.625, 0.66, 1], [0.75, 0.66, 1], [0.75, -0.58, 1], [0.875, -0.58, 1], [0.875, -0.12, 1], [1, -0.12, 1]] };
function curveValue(pts, x) { if (pts.length < 2) return 0; let k = 0; while (k < pts.length - 2 && x > pts[k + 1].x) ++k; const a = pts[k], b = pts[k + 1], w = b.x - a.x, u = w > 1e-6 ? Math.min(1, Math.max(0, (x - a.x) / w)) : 1; return a.y + (b.y - a.y) * Math.pow(u, Math.min(20, Math.max(0.05, b.t))); }
function shapePts(i) { if (i === 1) { const a = []; for (let k = 0; k <= 64; ++k) a.push({ x: k / 64, y: Math.sin(2 * Math.PI * k / 64), t: 1 }); return a; } return (LFO_PTS[i] || []).map(([x, y, t]) => ({ x, y, t })); }
function toDrawn(pts) { if (pts.length <= 32) return pts.map((p) => ({ x: p.x, y: p.y, t: p.t })); const a = []; for (let k = 0; k <= 16; ++k) a.push({ x: k / 16, y: curveValue(pts, k / 16), t: 1 }); return a; }
function fixPts(q) { q = q.slice(0, 32).sort((a, b) => a.x - b.x); if (q.length < 2) q = [{ x: 0, y: 0, t: 1 }, { x: 1, y: 0, t: 1 }]; q[0].x = 0; q[q.length - 1].x = 1; return q; }
function sendCurve(i) { const pts = S.curves[i]; post('curve ' + i + ' ' + pts.length + ' ' + pts.map((q) => q.x.toFixed(4) + ' ' + q.y.toFixed(4) + ' ' + q.t.toFixed(3)).join(' ')); }
const LC = { W: 1200, H: 360, M: 16 };
const lx = (x) => LC.M + x * (LC.W - 2 * LC.M), ly = (y) => LC.)PTHTML"
R"PTHTML(M + (1 - (y + 1) / 2) * (LC.H - 2 * LC.M);
function pageLfos(pg) {
  S.lfo = S.lfo || 0; const i = S.lfo, pre = 'LFO ' + (i + 1) + ' ', shape = P(pre + 'Shape');
  const tabs = h('div', { class: 'col', style: 'gap:6px' });
  for (let k = 0; k < 3; ++k) tabs.append(h('div', { class: 'row', style: 'gap:4px' }, h('button', { class: 'btn' + (k === i ? ' on' : ''), style: 'flex:1;height:40px;text-align:left', onclick: () => { S.lfo = k; buildPage(); } }, 'LFO ' + (k + 1) + '  ', h('span', { style: 'font-weight:400;opacity:.8', text: LFO_SHAPES[Math.round(P('LFO ' + (k + 1) + ' Shape').v)] })),
    h('button', { class: 'ib', text: '⚄', title: 'Randomize LFO ' + (k + 1) + ' (its target and amount stay)', onclick: () => { remember(); const q = 'LFO ' + (k + 1) + ' '; ['Rate', 'Shape', 'Sync', 'Division', 'Phase', 'Smooth', 'Output'].forEach((n) => rollParam(P(q + n), S.wild)); if (k === S.lfo) buildPage(); toast('Rolled LFO ' + (k + 1)); } })));
  tabs.append(h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Each LFO has its own target; the Modulation page (or a knob’s right-click) sends it anywhere else too.' }));
  const cv = h('canvas', { id: 'lfoCv', width: LC.W, height: LC.H, style: 'width:100%;flex:1 1 0;min-height:0;height:0;border-radius:8px;border:1px solid var(--line);cursor:crosshair;touch-action:none' });
  const shapes = h('div', { class: 'row', style: 'gap:3px;flex-wrap:wrap' }, ...LFO_SHAPES.map((n, k) => h('button', { class: 'btn sm' + (Math.round(shape.v) === k ? ' on' : ''), text: n, onclick: () => { setParam(shape, k); buildPage(); } })));
  const drawn = Math.round(shape.v) === 0;
  const tool = (n, f) => h('button', { class: 'btn sm', text: n, style: drawn ? '' : 'opacity:.4', onclick: () => { if (!drawn) return; S.curves[i] = fixPts(f(S.curves[i])); sendCurve(i); drawLfo(); } });
  const tools = h('div', { class: 'row', style: 'gap:3px' }, tool('Invert', (q) => q.map((p) => ({ x: p.x, y: -p.y, t: p.t }))), tool('Reverse', (q) => q.map((p) => ({ x: 1 - p.x, y: p.y, t: 1 / p.t })).reverse()),
    tool('Mirror', (q) => { const a = q.map((p) => ({ x: p.x / 2, y: p.y, t: p.t })); const b = q.slice(0, -1).reverse().map((p) => ({ x: 1 - p.x / 2, y: p.y, t: 1 })); return a.concat(b); }), tool('Flatten bends', (q) => q.map((p) => ({ x: p.x, y: p.y, t: 1 }))),
    h('button', { class: 'btn sm', text: drawn ? '⚄ Randomize curve' : 'Edit as drawn', onclick: () => { if (drawn) { const n = 4 + Math.floor(rnd() * 6), q = []; for (let k = 0; k < n; ++k) q.push({ x: k / (n - 1), y: Math.round((rnd() * 2 - 1) * 100) / 100, t: [0.4, 1, 1, 2.2][Math.floor(rnd() * 4)] }); S.curves[i] = fixPts(q); sendCurve(i); drawLfo(); } else { S.curves[i] = toDrawn(shapePts(Math.round(shape.v))); sendCurve(i); setParam(shape, 0); buildPage(); } } }));
  let drag = null;
  const pos = (e) => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * LC.W / r.width, (e.clientY - r.top) * LC.H / r.height]; };
  const hit = (mx, my) => { const pts = S.curves[i]; for (let k = 0; k < pts.length; ++k) if (Math.hypot(lx(pts[k].x) - mx, ly(pts[k].y) - my) < 16) return { kind: 'pt', i: k };
    for (let k = 1; k < pts.length; ++k) { const xm = (pts[k - 1].x + pts[k].x) / 2; if (Math.abs(lx(xm) - mx) < 14 && Math.abs(ly(curveValue(pts, xm)) - my) < 14) return { kind: 'bend', i: k }; } return null; };
  cv.onpointerdown = (e) => { if (Math.round(shape.v) !== 0) return; const [mx, my] = pos(e), pts = S.curves[i]; let t = hit(mx, my);
    if (!t && pts.length < 32) { const x = Math.min(1, Math.max(0, (mx - LC.M) / (LC.W - 2 * LC.M))), y = Math.min(1, Math.max(-1, 1 - 2 * (my - LC.M) / (LC.H - 2 * LC.M))); let k = pts.findIndex((p) => p.x > x); if (k <= 0) k = pts.length - 1; pts.splice(k, 0, { x, y, t: 1 }); t = { kind: 'pt', i: k }; }
    if (t) { drag = Object.assign(t, { y0: my, t0: pts[t.i].t }); cv.setPointerCapture(e.pointerId); drawLfo(); } };
  cv.onpointermove = (e) => { if (!drag) return; const [mx, my] = pos(e), pts = S.curves[i], p = pts[drag.i];
    if (drag.kind === 'pt') { const lo = drag.i === 0 ? 0 : pts[drag.i - 1].x, hi = drag.i === pts.length - 1 ? 1 : pts[drag.i + 1].x; p.x = drag.i === 0 ? 0 : drag.i === pts.length - 1 ? 1 : Math.min(hi, Math.max(lo, (mx - LC.M) / (LC.W - 2 * LC.M))); p.y = Math.min(1, Math.max(-1, 1 - 2 * (my - LC.M) / (LC.H - 2 * LC.M))); }
    else { const up = pts[drag.i].y >= pts[drag.i - 1].y ? 1 : -1; p.t = Math.min(20, Math.max(0.05, drag.t0 * Math.pow(2, up * (my - drag.y0) / 60))); } drawLfo(); };
  cv.onpointerup = cv.onpointercancel = () => { if (drag) { drag = null; sendCurve(i); drawLfo(); } };
  cv.ondblclick = (e) => { if (Math.round(shape.v) !== 0) return; const [mx, my] = pos(e), t = hit(mx, my), pts = S.curves[i]; if (t && t.kind === 'pt' && t.i > 0 && t.i < pts.length - 1) { pts.splice(t.i, 1); sendCurve(i); drawLfo(); } else if (t && t.kind === 'bend') { pts[t.i].t = 1; sendCurve(i); drawLfo(); } };
  const syncP = P(pre + 'Sync'), rate = h('div');
  bind(syncP, () => { rate.innerHTML = ''; rate.append(syncP.v >= 0.5 ? labelled('LENGTH', dropdown(P(pre + 'Division'), 80, 'Its length when synced to the song.', null, true)) : knob(P(pre + 'Rate'), 'Rate', 'var(--rain)')); });
  pg.append(cardT('LFOs', [], 'flex:0 0 180px', tabs),
    cardT('LFO ' + (i + 1), [tools], 'flex:1', Math.round(shape.v) === 10 ? lfoStepsBox(i) : cv, shapes,
      h('span', { class: 'hint', style: 'font-size:10.5px', text: Math.round(shape.v) === 10 ? 'Steps: drag the bars (double-click: zero), or press an arpeggio. Scale snaps them to notes.' : drawn ? 'Drawn: click to add a point, drag to move it, double-click to remove; drag a line’s small square to bend it.' : 'A made shape. “Edit as drawn” copies it into your own curve.' })),
    cardT('TIMING AND OUTPUT', [], 'flex:0 0 280px',
      h('div', { class: 'row', style: 'gap:6px' }, toggle(syncP, 'Sync', 'Sync: the LFO follows the song (its length); off: Free, at its Rate.', true)),
      h('div', { class: 'row', style: 'gap:0;align-items:flex-end' }, rate, knob(P(pre + 'Phase'), 'Phase', 'var(--rain)'), knob(P(pre + 'Smooth'), 'Smooth', 'var(--rain)'), knob(P(pre + 'Droplet'), 'Droplet', 'var(--rain)', 'Droplet: the shared droplet movement pushes its phase ahead and behind.')),
      h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'lbl', text: 'OUTPUT' }), seg(P(pre + 'Output'), ['Bipolar', 'Unipolar'], 'Bipolar: -1 to 1. Unipolar: 0 to 1.', true)),
      h('div', { style: 'height:1px;background:var(--line)' }),
      h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'lbl', text: 'TARGET' }), dropdown(P(pre + 'Target'), 150, 'Its own destination (besides the Modulation page).', null, true)),
      h('div', { class: 'row', style: 'gap:6px' }, h('span', { class: 'lbl', text: 'AMOUNT' }), h('div', { style: 'flex:1' }, bipBar(P(pre + 'Amount'), -1)))));
  setTimeout(drawLfo, 0);
}
// the Steps shape (Hydrasynth-style): draw the steps, or press an arpeggio
function lfoStepsBox(i) {
  const pre = 'LFO ' + (i + 1) + ' ', cnt = P(pre + 'Steps');
  const cv = h('canvas', { id: 'lfoSteps', width: 1200, height: 300, style: 'width:100%;flex:1 1 0;min-height:0;height:0;border-radius:8px;border:1px solid var(--line);cursor:ns-resize;touch-action:none' });
  const setAt = (e) => { const r = cv.getBoundingClientRect(), k = Math.floor((e.clientX - r.left) / r.width * 16); if (k < 0 || k > 15) return; setParam(P(pre + 'Step ' + (k + 1)), Math.max(-1, Math.min(1, 1 - 2 * (e.clientY - r.top) / r.height))); drawSteps(i); };
  cv.onpointerdown = (e) => { cv.setPointerCapture(e.pointerId); remember(); setAt(e); cv.onpointermove = setAt; cv.onpointerup = () => (cv.onpointermove = null); };
  cv.ondblclick = (e) => { const r = cv.getBoundingClientRect(), k = Math.floor((e.clientX - r.left) / r.width * 16); setParam(P(pre + 'Step ' + (k + 1)), 0); drawSteps(i); };
  const oct = S.arpOct || 1;
  const octSeg = h('div', { class: 'seg sm' }); [1, 2].forEach((o) => octSeg.append(h('button', { text: o + ' oct', class: oct === o ? 'on' : '', onclick: () => { S.arpOct = o; buildPage(); } })));
  const arp = (kind, t) => h('button', { class: 'btn sm', text: t, onclick: () => { remember();
    const sc = [[0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11], [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 8, 10], [0, 2, 4, 7, 9], [0]][Math.round(P(pre + 'Step Scale').v)] || [0, 2, 4, 5, 7, 9, 11];
    const degs = []; for (let o = 0; o < oct; ++o) sc.forEach((d) => degs.push(d + 12 * o)); degs.push(12 * oct); const D = degs.length;
    for (let k = 0; k < 16; ++k) { let d; if (kind === 'up') d = degs[k % D]; else if (kind === 'down') d = degs[D - 1 - (k % D)]; else if (kind === 'updown') { const per = Math.max(1, 2 * D - 2), q = k % per; d = degs[q < D ? q : per - q]; } else if (kind === 'random') d = degs[Math.floor(rnd() * D)]; else d = 0;
      setParam(P(pre + 'Step ' + (k + 1)), Math.min(1, d / 24)); }
    drawSteps(i); } });
  setTimeout(() => drawSteps(i), 0);
  return h('div', { class: 'col', style: 'gap:6px;flex:1;min-height:0' }, h('div', { class: 'row', style: 'gap:6px;flex-wrap:wrap' }, h('span', { class: 'lbl', text: 'STEPS' }), valuePill(cnt, 'How many steps (drag up or down).'), knob(P(pre + 'Step Glide'), 'Glide', 'var(--rain)', 'Glide: slides into the next step.', 26, 48),
    h('span', { class: 'lbl', text: 'SCALE' }), dropdown(P(pre + 'Step Scale'), 98, 'Snap the steps to notes (24 semitones = full; on a pitch target at 100 %, one step is one note).', null, true),
    h('div', { class: 'sp' }), h('span', { class: 'lbl', text: 'ARP' }), arp('up', 'Up'), arp('down', 'Down'), arp('updown', 'Up-Down'), arp('random', 'Random'), octSeg, arp('clear', 'Clear')), cv);
}
function drawSteps(i) {
  const cv = $('lfoSteps'); if (!cv) return; if (cv.clientWidth > 0) { const hh = Math.max(120, Math.round(cv.clientHeight * cv.width / cv.clientWidth)); if (hh !== cv.height) cv.height = hh; } const g = cv.getContext('2d'), W = cv.width, H = cv.height, pre = 'LFO ' + (i + 1) + ' ', n = Math.round(P(pre + 'Steps').v), w = W / 16;
  g.fillStyle = CV.lane; g.fillRect(0, 0, W, H); g.strokeStyle = CV.faint; g.beginPath(); g.moveTo(0, H / 2); g.lineTo(W, H / 2); g.stroke();
  for (let k = 0; k < 16; ++k) { const v = P(pre + 'Step ' + (k + 1)).v, y = H / 2 - v * (H / 2 - 8); g.globalAlpha = k < n ? 1 : 0.25; g.fillStyle = CV.rain; g.fillRect(k * w + 6, Math.min(y, H / 2), w - 12, Math.max(3, Math.abs(y - H / 2)));
    g.fillStyle = CV.dim; g.font = '18px -apple-system,sans-serif'; g.fillText(String(k + 1), k * w + 8, H - 6); g.globalAlpha = 1; }
  const ph = (S.lfoPh || [])[i]; if (ph != null) { const x = ph * n * w; g.strokeStyle = CV.lock; g.lineWidth = 3; g.beginPath(); g.moveTo(x, 0); g.lineTo(x, H); g.stroke(); }
}
function drawLfo() {
  if (S.tab === 'lfos' && $('lfoSteps')) return drawSteps(S.lfo);
  const cv = $('lfoCv'); if (!cv || S.tab !== 'lfos') return; const g = cv.getContext('2d'), i = S.lfo, sh = Math.round(P('LFO ' + (i + 1) + ' Shape').v);
  const pts = sh === 0 ? S.curves[i] : shapePts(sh);
  g.fillStyle = CV.lane; g.fillRect(0, 0, LC.W, LC.H);
  for (let k = 0; k <= 16; ++k) { g.strokeStyle = k % 4 ? CV.line : CV.faint; g.lineWidth = k % 4 ? 1 : 2; g.beginPath(); g.moveTo(lx(k / 16), LC.M); g.lineTo(lx(k / 16), LC.H - LC.M); g.stroke(); }
  g.strokeStyle = CV.faint; g.beginPath(); g.moveTo(LC.M, ly(0)); g.lineTo(LC.W - LC.M, ly(0)); g.stroke();
  g.beginPath(); for (let k = 0; k <= 400; ++k) { const x = k / 400, y = curveValue(pts, x); (k ? g.lineTo : g.moveTo).call(g, lx(x), ly(y)); }
  g.strokeStyle = CV.rain; g.lineWidth = 5; g.stroke();
  if (sh === 0) { pts.forEach((p) => { g.fillStyle = CV.raised; g.strokeStyle = CV.ink; g.lineWidth = 3; g.beginPath(); g.arc(lx(p.x), ly(p.y), 9, 0, 7); g.fill(); g.stroke(); });
    for (let k = 1; k < pts.length; ++k) { const xm = (pts[k - 1].x + pts[k].x) / 2; g.fillStyle = CV.lock; g.fillRect(lx(xm) - 6, ly(curveValue(pts, xm)) - 6,)PTHTML"
R"PTHTML( 12, 12); } }
  const ph = (S.lfoPh || [])[i]; if (ph != null) { g.strokeStyle = CV.lock; g.lineWidth = 3; g.beginPath(); g.moveTo(lx(ph), LC.M); g.lineTo(lx(ph), LC.H - LC.M); g.stroke(); g.fillStyle = CV.lock; g.beginPath(); g.arc(lx(ph), ly(curveValue(pts, ph)), 10, 0, 7); g.fill(); }
}
// ----- Snapshots (Gullay's): each keeps the knobs and its own pattern
S.snap = { pos: -1, cur: -1, loaded: -1, valid: [0, 0, 0, 0, 0, 0, 0, 0] };
function paintSnapThumb(cv, k) { const g = cv.getContext('2d'), W = cv.width, H = cv.height; g.clearRect(0, 0, W, H); const taps = S.snapPats[k] || [];
  g.strokeStyle = CV.line; g.lineWidth = 2; g.beginPath(); g.moveTo(0, H / 2); g.lineTo(W, H / 2); g.stroke();
  taps.forEach((t) => { const x = 4 + t[0] * (W - 8), y = H / 2 - t[1] / 24 * (H / 2 - 4); g.fillStyle = CV.rain; g.globalAlpha = 0.4 + 0.6 * t[2]; g.beginPath(); g.arc(x, y, 4, 0, Math.PI * 2); g.fill(); }); g.globalAlpha = 1; }
function buildSnap(pg) {
  const big = h('div', { style: 'font-size:15px;font-weight:800' }), sub = h('div', { class: 'hint' });
  const updBtn = h('button', { class: 'btn sm', text: 'Update', title: 'Store the knobs and the pattern into the snapshot that is loaded' });
  updBtn.onclick = () => { const k = S.snap.loaded; if (k >= 0) { post('snap store ' + (k + 1)); toast('Snapshot ' + (k + 1) + ' updated: knobs and pattern'); } };
  const freeSlot = () => { for (let k = 0; k < 8; ++k) if (!S.snap.valid[k]) return k + 1; return 0; };
  const slots = h('div', { style: 'flex:1;min-height:0;display:grid;grid-template-columns:repeat(4,minmax(0,1fr));grid-auto-rows:minmax(0,1fr);gap:6px' }), sb = [], thumbs = [];
  for (let k = 1; k <= 8; ++k) {
    const cv = h('canvas', { width: 120, height: 48 }), b = h('button', { class: 'sslot' }, h('span', { text: 'S' + k }), cv);
    b.onclick = () => { if (!S.snap.valid[k - 1]) { post('snap store ' + k); toast('Snapshot ' + k + ': the knobs and this pattern'); } else { post('snap recall ' + k); toast('Snapshot ' + k + ' is back: knobs and pattern. Turn them, then Update'); } };
    b.oncontextmenu = (e) => { e.preventDefault(); const full = !!S.snap.valid[k - 1];
      openMenu(e.clientX, e.clientY, [{ label: 'Load (knobs and pattern)', disabled: !full, fn: () => post('snap recall ' + k) }, { label: full ? 'Overwrite with the knobs and pattern' : 'Store the knobs and pattern', fn: () => post('snap store ' + k) },
        { label: 'Clear', disabled: !full, fn: () => { post('snap clear ' + k); for (let i = 1; i <= 16; ++i) if (Math.round(P('Snap Step ' + i).v) === k) setParam(P('Snap Step ' + i), 0); } }]); };
    b.onmouseenter = () => hint('Snapshot ' + k + ': click an empty slot to store the knobs and the pattern playing; click a full one to load it. Right-click for more.'); b.onmouseleave = () => hint();
    sb.push(b); thumbs.push(cv); slots.append(b);
  }
  const len = P('Snap Seq Length'), steps = h('div', { style: 'flex:1;min-height:0;display:grid;grid-template-columns:repeat(16,minmax(0,1fr));align-items:center;gap:5px' }), cells = [];
  const stepMenu = (c, i, x, y) => { const p = P('Snap Step ' + i), v = Math.round(p.v), items = [{ head: 'STEP ' + i }];
    for (let k = 1; k <= 8; ++k) if (S.snap.valid[k - 1]) items.push({ label: (v === k ? '✓ ' : '   ') + 'Snapshot ' + k, fn: () => { setParam(p, k); if (i > Math.round(len.v)) setParam(len, i); } });
    items.push({ label: (v === 0 ? '✓ ' : '   ') + '– Blank', fn: () => setParam(p, 0) }, '-', { label: 'New snapshot from the knobs here', fn: () => { const k = freeSlot(); if (!k) { toast('All 8 snapshots are full'); return; } post('snap store ' + k); setParam(p, k); if (i > Math.round(len.v)) setParam(len, i); } });
    const chP = P('Snap Step ' + i + ' Chance'); items.push('-'); [100, 75, 50, 25].forEach((pc) => items.push({ label: (Math.round(chP.v * 100) === pc ? '✓ ' : '   ') + 'Chance ' + pc + '%', fn: () => setParam(chP, pc / 100) }));
    openMenu(x, y, items); };
  for (let i = 1; i <= 16; ++i) {
    const p = P('Snap Step ' + i), chP = P('Snap Step ' + i + ' Chance'), c = h('button', { class: 'sstep' }), bar = h('i'), tx = document.createTextNode('');
    c.append(tx, bar);
    c.onclick = () => { const r = c.getBoundingClientRect(); stepMenu(c, i, r.left, r.bottom + 2); };
    c.oncontextmenu = (e) => { e.preventDefault(); stepMenu(c, i, e.clientX, e.clientY); };
    c.onwheel = (e) => { e.preventDefault(); setParam(chP, chP.v - Math.sign(e.deltaY) * 0.05); };
    cells.push([c, bar, tx]); steps.append(c); bind(p, () => paint()); bind(chP, () => paint());
  }
  function paint() { cells.forEach(([c, bar, tx], j) => { const i = j + 1, v = Math.round(P('Snap Step ' + i).v), ok = v > 0 && S.snap.valid[v - 1];
    tx.textContent = ok ? 'S' + v : '–'; c.classList.toggle('blank', !ok); c.classList.toggle('off', i > Math.round(len.v)); c.classList.toggle('now', P('Snap Seq On').v >= 0.5 && j === S.snap.pos); bar.style.width = Math.round(P('Snap Step ' + i + ' Chance').v * 100) + '%'; }); }
  const used = () => { const u = []; S.snap.valid.forEach((x, k) => { if (x) u.push(k + 1); }); return u; };
  const fill = (kind) => { const L = Math.round(len.v), u = used(); if (!u.length && kind !== 'clear') { toast('Store a snapshot first'); return; }
    for (let i = 0; i < 16; ++i) { let v = 0; if (i < L && kind !== 'clear') v = kind === 'order' ? u[i % u.length] : (Math.random() < 0.2 ? 0 : u[Math.floor(Math.random() * u.length)]); setParam(P('Snap Step ' + (i + 1)), v); } };
  pg.append(cardT('SNAPSHOTS', [updBtn], 'flex:none;width:420px', h('div', { class: 'row', style: 'gap:8px;align-items:baseline' }, big, sub), slots,
      h('span', { class: 'hint', text: 'A snapshot is the whole sound: every knob and the pattern playing (its taps, pitches and locks). The sequence moves between melodies.' })),
    cardT('SEQUENCE', [...diceBtns('snap')], 'flex:1', h('div', { class: 'row', style: 'gap:8px;justify-content:space-between' }, toggle(P('Snap Seq On'), 'Run', 'Run: steps through the snapshots in time with the song.'),
        labelled('STEP', dropdown(P('Snap Seq Rate'), 66, null, null, true)), labelled('STEPS', stepper(len)), labelled('ORDER', dropdown(P('Snap Seq Order'), 84, null, null, true)), knob(P('Snap Seq Glide'), 'Glide', null, 'Glide: knobs glide into the next snapshot over this share of a step; switches and patterns change on the step.', 38),
        knob(P('Snap Seq Variation'), 'Variation', null, 'Variation: how much the steps’ chances count (0 %: every step plays).', 38), labelled('BLANK STEPS', seg(P('Snap Seq Blank Steps'), ['Hold last', 'Revert'], null, true))),
      steps, h('div', { class: 'row' }, h('span', { class: 'lbl', text: 'FILL' }), h('button', { class: 'btn sm', text: 'In order', onclick: () => fill('order') }), h('button', { class: 'btn sm', text: 'Random', onclick: () => fill('random') }), h('button', { class: 'btn sm', text: 'Clear', onclick: () => fill('clear') }),
        h('span', { class: 'hint', text: 'Click a step for a snapshot or a blank (Steps grows to reach it); the bar under it is its chance (scroll on it).' }))));
  SNAPPAINT.push(() => { const run = P('Snap Seq On').v >= 0.5, sn = S.snap;
    sb.forEach((b, k) => { b.classList.toggle('full', !!sn.valid[k]); b.classList.toggle('playing', run && sn.cur === k); b.classList.toggle('loaded', !run && sn.loaded === k); paintSnapThumb(thumbs[k], k); });
    if (run && sn.cur >= 0 && sn.cur < 8) { big.textContent = 'Snapshot ' + (sn.cur + 1); sub.textContent = 'playing from the sequence, with its own pattern'; }
    else if (run && sn.cur === 8) { big.textContent = 'Preset'; sub.textContent = 'a blank step reverted to the preset'; }
    else if (sn.loaded >= 0) { big.textContent = 'Snapshot ' + (sn.loaded + 1); sub.textContent = 'on the knobs and in the pattern: change them, then Update'; }
    else { big.textContent = 'Knobs'; sub.textContent = 'no snapshot loaded'; }
    updBtn.style.display = sn.loaded >= 0 && !run ? '' : 'none'; paint(); });
  bind(P('Snap Seq On'), () => SNAPPAINT.forEach((f) => f())); bind(len, paint);
}

// ----- Spectral
function drawSpec() {
  const cv = views.spec; if (!cv) return; const g = cv.getContext('2d'), W = cv.width, H = cv.height; g.clearRect(0, 0, W, H);
  g.strokeStyle = CV.lane; g.lineWidth = 2; for (let k = 1; k < 4; ++k) { g.beginPath(); g.moveTo(0, H * k / 4); g.lineTo(W, H * k / 4); g.stroke(); }
  const n = S.spec.length || 64, bw = W / 64, any = curPat().taps.some((t) => t[5] === 2);
  for (let b = 0; b < 64; ++b) { const v = S.spec[b] || 0; g.fillStyle = any ? CV.spec : '#c9c0dc'; g.fillRect(b * bw + 2, H - 22 - v * (H - 40), bw - 4, v * (H - 40)); }
  g.fillStyle = CV.dim; g.font = '600 18px -apple-system,sans-serif'; g.textAlign = 'left'; g.fillText('40 Hz', 8, H - 4); g.textAlign = 'right'; g.fillText('16 kHz', W - 8, H - 4);
  if (!any) { g.textAlign = 'center'; g.fillStyle = CV.ink; g.font = '700 20px -apple-system,sans-serif'; g.fillText('No taps are Spectral: set them in the tap card, or with the button here', W / 2, H / 2); }
  void n;
}
function pageSpectral(pg) {
  const cv = h('canvas', { class: 'view', width: 900, height: 360, style: 'width:450px;height:180px' }); views.spec = cv;
  const c = 'var(--spec)';
  const all = (m) => { remember(); curPat().taps.forEach((t) => (t[5] = m)); sendPat(); refreshEditor(); toast(m === 2 ? 'Every tap of this pattern is Spectral' : 'Every tap back to Crisp'); };
  pg.append(cardT('SPECTRAL', [h('button', { class: 'btn sm', text: 'Every tap Spectral', onclick: () => all(2) }), h('button', { class: 'btn sm', text: 'Back to Crisp', onclick: () => all(0) })], 'flex:none;width:476px', cv,
      h('span', { class: 'hint', id: 'specLat', text: 'The first Spectral lane, live. Spectral adds about ' + Math.round(S.specMs || 43) + ' ms, taken off each Spectral tap’s delay.' })),
    cardT('PARTIALS', [...diceBtns('spectral')], 'flex:1',
      h('div', { class: 'row', style: 'justify-content:space-between' }, knob(P('Spectral Shift'), 'Shift', c, 'Shift: every Spectral tap moved up or down, on top of its own pitch (its length stays).'), knob(P('Harmonize'), 'Harmonize', c, 'Harmonize: each partial pulled onto the scale (pick one above the pattern). A chord out of anything.'),
        knob(P('Smear'), 'Smear', c, 'Smear: the partials blurred over time, into a pad.'), knob(P('Freeze'), 'Freeze', c, 'Freeze: holds the spectrum still; the amount blends the held sound with the live one.'),
        knob(P('Spectral Tilt'), 'Tilt', c, 'Tilt: darker or brighter, in dB per octave around 1 kHz.'), knob(P('Sparkle'), 'Sparkle', c, 'Sparkle: the phases scattered: shimmer, glassy, a little unreal.'),
        knob(P('Spectral Gate'), 'Gate', c, 'Gate: drops the partials this far under the loudest: thinner, purer, a ghost of the sound.'), knob(P('Spectral Width'), 'Width', c, 'Width: the Spectral taps spread apart left and right.')),
      h('div', { class: 'row', style: 'gap:8px' }, h('span', { class: 'lbl', text: 'RESOLUTION' }), seg(P('Spectral Resolution'), ['Fast · 1024', 'Balanced · 2048', 'Lush · 4096'], 'Fast: tighter in time, less exact in pitch, a short delay. Lush: smoother and more exact, a longer delay.', true),
        h('span', { class: 'lbl', text: 'FREEZE' }), seg(P('Freeze Mode'), ['Hold', 'Each cycle'], 'Hold: Freeze holds what was playing when you turned it up. Each cycle: a new hold every pattern cycle.', true)),
      h('span', { class: 'hint', text: 'Spectral pulls each echo apart into its partials and moves those. Glassier and softer than Crisp; Harmonize and Freeze turn echoes into chords and pads.' })));
  drawSpec();
}

// ----- Time, MIDI and velocity
function pageTime(pg) {
  pg.append(cardT('TIME', [...diceBtns('time')], 'flex:none;width:300px', h('div', { class: 'row' }, toggle(P('Sync'), 'Sync to the song', 'Sync: the pattern follows the song’s tempo. Off: one cycle lasts Free Length (at 1x).'), labelled('SPEED', dropdown(P('Speed'), 70, 'Speed: the pattern at a fraction or a multipl)PTHTML"
R"PTHTML(e of the tempo.', null, true))),
      h('div', { class: 'row', style: 'flex:1;justify-content:center' }, knob(P('Free Length'), 'Free Length', null, 'Free Length: one cycle when Sync is off.', 62, 92)),
      h('span', { class: 'hint', text: 'Step (above the pattern) sets a step’s note value: 1/8 to 1/16 plays the same steps twice as fast.' })),
    cardT('MIDI', [], 'flex:none;width:392px', h('div', { class: 'row', style: 'justify-content:space-between;align-items:flex-start' }, labelled('TAPS TO RECORD', seg(P('Tap Count'), null, null, true)), labelled('QUANTIZE', dropdown(P('Record Quantize'), 72, null, null, true)), labelled('ROOT', stepper(P('MIDI Root'), 'Root: the key that means 0 semitones (60 = C3), and the scale’s root.'))),
      h('div', { class: 'row', style: 'flex:1' }, toggle(P('MIDI Transpose'), 'Keys transpose', 'Keys transpose: the last key you play transposes every tap (from Root).'), toggle(P('MIDI Record'), 'MIDI Record', 'MIDI Record: the first note starts the clock; the next notes become taps at their times, pitches and velocities.')),
      h('span', { class: 'hint', text: 'MIDI Learn: right-click any control. Save the mappings as default from the same menu.' })),
    cardT('VELOCITY', [...diceBtns('velocity')], 'flex:1',
      h('div', { class: 'row', style: 'gap:6px;flex-wrap:wrap' }, h('span', { class: 'lbl', text: 'ADDING TAPS' }), h('span', { class: 'hint', text: 'Click' }), seg(P('Click Velocity'), ['Height', 'Fixed'], 'Click: in the Level lane, the height of the click sets the new tap’s velocity (its Level).', true),
        h('span', { class: 'hint', text: 'TAP' }), seg(P('TAP Velocity'), ['Hold length', 'Fixed'], 'TAP: hold the pad longer for a harder hit.', true), h('span', { class: 'hint', text: 'MIDI Rec keeps each note’s velocity' })),
      h('div', { class: 'row', style: 'justify-content:space-between;flex:1' }, h('span', { class: 'lbl', style: 'width:62px', text: 'NOTES PLAYED IN' }),
        knob(P('Velocity to Level'), 'to Level', 'var(--tap)', 'Soft notes, quieter echoes.', 46, 64), knob(P('Velocity to Cutoff'), 'to Cutoff', 'var(--tap)', 'Soft notes, darker echoes (the filter).', 46, 64), knob(P('Velocity to Drive'), 'to Drive', 'var(--tap)', 'Hard notes, more drive.', 46, 64),
        knob(P('Velocity to Distance'), 'to Distance', 'var(--tap)', 'Soft notes sound further away (Space).', 46, 70), knob(P('Velocity to Feedback'), 'to Feedback', 'var(--tap)', 'Soft notes, fewer repeats.', 46, 72), labelled('CURVE', seg(P('Velocity Curve'), null, null, true))),
      h('span', { class: 'hint', text: 'With Keys transpose on, the note that sets the pitch also sets how hard the echoes hit. Velocity is a mod source too.' })));
}

// ----- the header
function presetItems() {
  const items = [{ label: 'Init (the starting sound)', fn: () => post('preset init') }, { label: 'Save as…', fn: savePreset }, '-'];
  let g = null;
  const PAT_GROUPS = ['Rain patterns', 'Tapographic', 'Juba'];
  S.fpresets.forEach((f, i) => { if (PAT_GROUPS.includes(f.group)) return; if (f.group !== g) { items.push({ head: f.group.toUpperCase() }); g = f.group; } items.push({ label: f.name, small: f.about, fn: () => post('preset factory ' + i) }); });
  // v0.4.3: the factory patterns are presets too (Init's sound, the pattern as Today, its own forecast), a list each
  items.push({ head: 'PATTERNS' });
  PAT_GROUPS.forEach((grp) => { const list = S.fpresets.map((f, i) => [f, i]).filter(([f]) => f.group === grp); if (!list.length) return;
    items.push({ label: grp + '  ›', small: list.length + ' presets', keep: true, fn: () => { const r = $('presetBtn').getBoundingClientRect(); setTimeout(() => openMenu(r.left, r.bottom + 2, [{ label: '‹ All presets', fn: () => setTimeout(() => menuFor($('presetBtn'), presetItems()), 0) }, { head: grp.toUpperCase() },
      ...list.map(([f, i]) => ({ label: f.name, fn: () => post('preset factory ' + i) }))]), 0); } }); });
  items.push('-', { head: 'MY PRESETS' });
  if (!S.presets.length) items.push({ label: 'None saved yet', disabled: true });
  S.presets.forEach((n) => items.push({ label: n, fn: () => post('preset load ' + n) }));
  if (S.presets.length) { items.push('-'); S.presets.forEach((n) => items.push({ label: 'Delete ' + n, fn: () => { if (confirm('Delete the preset "' + n + '"?')) post('preset delete ' + n); } })); }
  return items;
}
function buildHead() {
  const sl = $('slots'); sl.innerHTML = '';
  const pp = P('Chance Of');
  const pct = knob(P('Chance'), 'Chance', 'var(--rain)', 'Chance: how right the forecast is. Each pass of the pattern, the option plays at this chance; otherwise the preset plays as made.', 24, 40); { const kl = pct.querySelector('.kl'); if (kl) kl.style.display = 'none'; }
  sl.append(h('span', { class: 'lbl', style: 'white-space:nowrap', text: 'CHANCE OF' }), pct);
  FC_NAMES.forEach((nm, i) => { if (!i) return;
    const b = h('button', { class: 'slot', text: nm, 'data-k': i });
    b.onclick = () => { const on = Math.round(pp.v) === i; setParam(pp, on ? 0 : i); S.slotEdit = on ? 0 : i; S.sel = -1; refreshEditor(); };
    b.oncontextmenu = (e) => { e.preventDefault(); openMenu(e.clientX, e.clientY, [{ label: 'Copy ' + FC_NAMES[S.slotEdit] + ' here', fn: () => post('copy ' + S.slotEdit + ' ' + i) }, { label: 'Edit ' + nm + ' (without choosing it)', fn: () => { S.slotEdit = i; S.sel = -1; refreshEditor(); } }, { label: 'MIDI Learn Chance of', fn: () => post('learn ' + pp.id) }]); };
    b.onmouseenter = () => hint(FC_HELP[i] + ' Click to choose it (again: back to as made). The dot: it is playing this pass.'); b.onmouseleave = () => hint();
    sl.append(b);
  });
  sl.append(h('button', { class: 'ib', text: '⚄', title: 'New versions of all four, from the preset as made', onclick: () => { remember(); post('forecast new'); S.sel = -1; toast('New Sleet, Ice, Hail and Snow'); } }),
    h('button', { class: 'btn sm', id: 'fcFollowBtn', style: 'height:30px', onclick: () => menuFor($('fcFollowBtn'), [{ head: 'FOLLOW THE FORECAST' }, ...P('Follow the Forecast').labels.map((l, k) => ({ label: (Math.round(P('Follow the Forecast').v) === k ? '✓ ' : '   ') + l, small: k === 4 ? 'clear: as made, then Sleet, Ice, Hail, Snow' : k ? 'Sleet, Ice, Hail, Snow in turn' : '', fn: () => setParam(P('Follow the Forecast'), k) }))]) }));
  bind(P('Follow the Forecast'), () => { const f = Math.round(P('Follow the Forecast').v), e = $('fcFollowBtn'); if (e) { e.textContent = f ? '↻ ' + ['', '4', '8', '16', '☂'][f] : '↻'; e.classList.toggle('on', f > 0); e.title = f ? 'Following the forecast: ' + P('Follow the Forecast').labels[f] : 'Follow the forecast: move through the four on its own'; } });
  $('undoBtn').onclick = undo;
  $('followBtn').onclick = () => followPop($('followBtn'));
  const sb = $('speedBox'); sb.innerHTML = ''; sb.append(dropdown(P('Speed'), 64, 'Speed: the pattern plays at half, double… of the song’s tempo.'));
  $('resetBtn').onclick = () => menuFor($('resetBtn'), resetItems());
  const wb = $('weatherBox'); wb.innerHTML = '';
  const wm = h('button', { class: 'btn sm', text: '▾', title: 'The Weather page: what it moves, roll, drift' }); wm.onclick = () => { S.tab = 'weather'; buildTabs(); buildPage(); };
  { const wk = knob(P('Weather'), 'Weather', 'var(--rain)', 'Weather: one knob from a clear sky to a hurricane; it moves several settings at once (▾ for which, and how far).', 26, 44); const kl = wk.querySelector('.kl'); if (kl) kl.style.display = 'none';
    const pic = h('canvas', { class: 'wx', width: 120, height: 60, style: 'width:60px;height:30px;border-radius:7px;border:1px solid var(--line);cursor:pointer', title: 'The Weather page' }); pic.onclick = () => wm.onclick();
    const nm = h('span', { class: 'hint', style: 'font-size:10px;line-height:12px;width:62px;text-align:center;white-space:nowrap;overflow:hidden' }); const paintNm = () => (nm.textContent = wxStage(wxNow())); bind(P('Weather'), paintNm); S.wxHeadName = paintNm;
    wb.style.alignItems = 'center'; wb.append(h('div', { class: 'col', style: 'gap:0;align-items:center' }, pic, nm), wk); }
  const fz = P('Freeze Memory'), fb = $('freezeBtn');
  fb.onpointerdown = (e) => { if (e.button !== 0) return; if (S.frzHold) setParam(fz, 1); else setParam(fz, fz.v >= 0.5 ? 0 : 1); };
  fb.onpointerup = fb.onpointerleave = () => { if (S.frzHold && fz.v >= 0.5) setParam(fz, 0); };
  fb.oncontextmenu = (e) => { e.preventDefault(); learnMenu(fz, e.clientX, e.clientY); };
  bind(fz, () => fb.classList.toggle('on', fz.v >= 0.5));
  $('freezeMore').setAttribute('data-pop', '1'); $('freezeMore').onclick = () => freezePop($('freezeMore'));
  $('optBtn').onclick = () => { const b = $('opts'); if (b.style.display === 'flex') b.style.display = 'none'; else { buildOptions(); b.style.display = 'flex'; } };
  bind(pp, () => [...sl.querySelectorAll('.slot')].forEach((b) => b.classList.toggle('on', Math.round(pp.v) === +b.dataset.k)));
  $('zoom').querySelectorAll('button').forEach((b) => (b.onclick = () => { S.zoom = Math.max(0.5, Math.min(2, (S.zoom || 1) + (b.dataset.z === '+' ? 0.1 : -0.1))); post('zoom ' + S.zoom.toFixed(2)); }));
  $('presetBtn').onclick = () => menuFor($('presetBtn'), presetItems());
  const all = () => S.fpresets.map((f, i) => ({ name: f.name, msg: 'preset factory ' + i })).concat(S.presets.map((n) => ({ name: n, msg: 'preset load ' + n })));
  const step = (d) => { const a = all(); let i = a.findIndex((x) => x.name === S.presetName); i = (i + d + a.length) % a.length; post(a[i].msg); };
  $('prevP').onclick = () => step(-1); $('nextP').onclick = () => step(1); $('saveP').onclick = savePreset;
  $('diceP').onclick = (e) => { roll({ Rhythm: 1, Melody: 1, Levels: 1, Space: 1, Filter: 1, Locks: 0, Droplet: 1, Character: 1 }, e.shiftKey ? 0.2 : Math.max(0.5, S.wild)); rollGroup('echoes', 0.4); rollGroup('pitch', 0.3); };
}
// ----- v0.4: ⚙ Options (Switch Glide, Oversampling, note names, skin), Reset, Weather and Freeze
function rebuildAll() { for (const k in binds) delete binds[k]; KNOBS.length = 0; buildHead(); buildParts(); buildTabs(); buildPage(); tapPadInit(); refreshEditor(); keyLabelBind(); bindModRedraw(); }
function setOpts(o) { S.opts = o; post('opts ' + o.join(' ')); applySkin(); rebuildAll(); buildOptions(); }
function buildOptions() {
  const box = $('opts'); box.innerHTML = ''; const o = S.opts || [0, 0, 0];
  const segB = (labels, cur, fn) => { const sg = h('div', { class: 'seg' }); labels.forEach((l, i) => sg.append(h('button', { text: l, class: i === cur ? 'on' : '', onclick: () => fn(i) }))); return sg; };
  const sep = () => h('div', { style: 'height:1px;background:var(--line)' });
  const os = P('Oversampling');
  box.append(h('div', { class: 'row' }, h('span', { class: 'ttl', text: 'OPTIONS' }), h('div', { class: 'sp' }), h('button', { class: 'ib', text: '✕', 'aria-label': 'Close options', onclick: () => (box.style.display = 'none') })),
    h('div', { class: 'row' }, h('span', { class: 'lbl', text: 'SWITCH GLIDE' }), h('div', { class: 'sp' }), valuePill(P('Switch Glide'), 'Switch Glide: the fade between pattern slots when you switch (0 cuts at once). Drag up or down.')),
    h('span', { class: 'hint', style: 'font-size:10.5px', text: 'the fade between pattern slots when you switch' }), sep(),
    h('div', { class: 'row' }, h('span', { class: 'lbl', text: 'OVERSAMPLING' }), h('div', { class: 'sp' }), seg(os, ['Off', '2x', '4x'], 'Oversampling: Drive (on every tap) and Tape run 2x or 4x inside: less aliasing, more CPU.')),
    h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Drive and Tape run 2x or 4x inside: less aliasing, more CPU' }), sep(),
    h('div', { class: 'row' }, h('span', { class: 'lbl', text: 'NOTE NAMES' }), h('div', { class: 'sp' }), segB(['Sharps C♯', 'Flats D♭'], o[0], (i) => setOpts([i, o[1], o[2]]))),
    h('div', { class: 'row' }, h('span', { class: 'lbl', text: 'NOTES SHOW AS' }), h('div', { class: 'sp' }), segB(['Names', 'Semitones ±st'], S.names === false ? 1 : 0, (i) => { S.name)PTHTML"
R"PTHTML(s = i === 0; refreshEditor(); showTap(); buildOptions(); })), sep(),
    h('div', { class: 'row' }, h('span', { class: 'lbl', text: 'SKIN' }), h('div', { class: 'sp' }), h('span', { style: 'font-weight:700', text: SKINS[o[1]][0] })),
    h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'Mode' }), segB(['Light', 'Dark', 'Follow the system'], o[2], (i) => setOpts([o[0], o[1], i]))));
  const dark = o[2] === 1 || (o[2] === 2 && window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches);
  const sw = h('div', { class: 'row', style: 'gap:5px' });
  SKINS.forEach((k, i) => { const c = k[dark ? 2 : 1]; sw.append(h('button', { class: 'sw' + (i === o[1] ? ' on' : ''), title: k[0], 'aria-label': k[0], style: 'background:linear-gradient(135deg,' + c[0] + ' 50%,' + c[5] + ' 50%)', onclick: () => setOpts([o[0], i, o[2]]) })); });
  box.append(sw);
}
function resetItems() {
  const rs = (label, fn) => ({ label, fn: () => { remember(); fn(); toast(label + ': reset · ↶ Undo to go back'); } });
  const allKnobs = () => { for (const id in S.params) { const p = S.params[id]; if (/^(Snap |MIDI)|^Pattern$|^Clear$/.test(p.name)) continue; if (p.v !== p.def) setParam(p, p.def); } };
  const thisPat = () => { post('factory ' + Math.min(S.slotEdit, S.factory.length - 1) + ' ' + S.slotEdit); S.sel = -1; };
  const allPats = () => { for (let s = 0; s < 8; ++s) post('factory ' + Math.min(s, S.factory.length - 1) + ' ' + s); S.sel = -1; };
  const locks = () => { S.pats.forEach((p, s) => { p.taps.forEach((t) => (t[16] = {})); post(patMsg(s)); }); refreshEditor(); };
  const snaps = () => { for (let k = 1; k <= 8; ++k) post('snap clear ' + k); for (let i = 1; i <= 16; ++i) setParam(P('Snap Step ' + i), 0); setParam(P('Snap Seq On'), 0); };
  return [{ head: 'RESET' }, rs('Everything', () => post('preset init')), rs('Knobs only', allKnobs), '-', rs('New Sleet, Ice, Hail and Snow', () => post('forecast new')), rs('Tap locks', locks), '-',
    rs('Mod routes', () => resetGroup('mod')), rs('Snapshots', snaps), rs('Droplet', () => resetGroup('droplet')), rs('Space', () => resetGroup('space')), rs('Follower and Duck', () => resetGroup('follower')), rs('Weather', () => resetGroup('weather'))];
}
const WNAMES = ['Feedback', 'Droplet', 'Chance spread', 'Taps spread', 'Grit Mix', 'Room', 'Cutoff', 'Detune', 'Tape drive'];
function weatherPop(anchor) {
  const box = h('div', { class: 'col', style: 'gap:7px;width:380px' });
  const draw = () => {
    box.innerHTML = '';
    const w = S.weatherNow != null ? S.weatherNow : P('Weather').v, c = Math.round(P('Weather Curve').v), amt = c === 0 ? w * w : c === 2 ? Math.sqrt(w) : w;
    box.append(h('div', { class: 'row' }, h('span', { class: 'ttl', text: 'WEATHER' }), h('span', { class: 'hint', text: ['Clear', 'Drizzle', 'Shower', 'Storm'][w < 0.15 ? 0 : w < 0.45 ? 1 : w < 0.75 ? 2 : 3] }), h('div', { class: 'sp' }), seg(P('Weather Curve'), ['Gentle', 'Even', 'Quick'], 'Curve: how fast the weather comes in as you turn the knob.', true)),
      h('span', { class: 'hint', text: 'One knob moves these, each by its own depth, from where the sound is. Drag a bar for its depth; click a name to leave it out.' }));
    WNAMES.forEach((n, k) => {
      const dp = P('Weather Depth ' + n), on = P('Weather Moves ' + n), isOn = on.v >= 0.5;
      const bar = h('div', { class: 'wbar' }, h('i', { style: 'width:' + (isOn ? dp.v * 100 : 0) + '%' }), h('b', { style: 'width:' + (isOn ? dp.v * amt * 100 : 0) + '%' }));
      const setFrom = (e) => { const r = bar.getBoundingClientRect(); setParam(dp, Math.max(0, Math.min(1, (e.clientX - r.left) / r.width))); draw(); };
      bar.onpointerdown = (e) => { bar.setPointerCapture(e.pointerId); setFrom(e); bar.onpointermove = setFrom; bar.onpointerup = () => (bar.onpointermove = null); };
      box.append(h('div', { style: 'display:grid;grid-template-columns:110px 1fr 44px;gap:8px;align-items:center;' + (isOn ? '' : 'opacity:.5') },
        h('button', { class: 'btn sm', style: 'text-align:left;' + (isOn ? '' : 'text-decoration:line-through'), text: n, onclick: () => { setParam(on, isOn ? 0 : 1); draw(); } }), bar,
        h('span', { class: 'kv', style: 'background:var(--pill);color:var(--onpill);border-radius:5px;padding:0 5px;font-size:10.5px;font-weight:700;text-align:center', text: Math.round(dp.v * 100) + '%' })));
    });
    const wild = h('input', { type: 'range', min: 0, max: 100, value: Math.round((S.wWild != null ? S.wWild : 0.5) * 100), style: 'width:80px', 'aria-label': 'How wild' }); wild.oninput = () => (S.wWild = wild.value / 100);
    const what = h('div', { class: 'seg sm' }); ['Depths', 'Which move', 'Both'].forEach((l, i) => what.append(h('button', { text: l, class: (S.wRoll || 0) === i ? 'on' : '', onclick: () => { S.wRoll = i; draw(); } })));
    const roll = () => { remember(); const wl = S.wWild != null ? S.wWild : 0.5; WNAMES.forEach((n) => { const dp = P('Weather Depth ' + n), on = P('Weather Moves ' + n);
      if ((S.wRoll || 0) !== 1) setParam(dp, Math.max(0, Math.min(1, dp.v + (rnd() * 2 - 1) * wl))); if ((S.wRoll || 0) !== 0) setParam(on, rnd() < 0.25 * wl ? 0 : 1); }); draw(); };
    box.append(h('div', { style: 'height:1px;background:var(--line)' }), h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', style: 'white-space:nowrap', text: '⚄ ROLL' }), what, h('span', { class: 'hint', text: 'wild' }), wild, h('div', { class: 'sp' }), h('button', { class: 'btn sm on', text: '⚄ Roll', onclick: roll })),
      h('div', { class: 'row', style: 'gap:5px' }, toggle(P('Weather Drift'), 'Drift', 'Drift: the sky changes by itself, a slow random walk around the knob.', true), knob(P('Weather Drift Range'), 'Range', null, 'How far it drifts from the knob.', 28, 50),
        h('span', { class: 'hint', text: 'every' }), seg(P('Weather Drift Every'), ['1 bar', '4', '8', '16'], 'How often the drift picks a new place (it glides there).', true)));
  };
  draw(); S.popWeather = draw; openPop(anchor, box);
}
function freezePop(anchor) {
  const box = h('div', { class: 'col', style: 'gap:7px;width:360px' });
  const lens = ['The cycle', '1 bar', '1 beat', '1/8'], mask = P('Random Freeze Lengths');
  const lensRow = h('div', { class: 'row', style: 'gap:3px' });
  const paintLens = () => { lensRow.innerHTML = ''; lens.forEach((l, i) => { const on = (Math.round(mask.v) >> i) & 1; lensRow.append(h('button', { class: 'btn sm' + (on ? ' on' : ''), text: l, onclick: () => { let m = Math.round(mask.v) ^ (1 << i); if (!m) m = 1 << i; setParam(mask, m); paintLens(); } })); }); };
  paintLens();
  const modeSeg = h('div', { class: 'seg sm' }); ['Hold', 'Latch'].forEach((l, i) => modeSeg.append(h('button', { text: l, class: (S.frzHold ? 0 : 1) === i ? 'on' : '', onclick: () => { S.frzHold = i === 0; freezePop(anchor); } })));
  box.append(h('div', { class: 'row' }, h('span', { class: 'ttl', text: 'FREEZE' }), h('div', { class: 'sp' }), h('span', { class: 'hint', text: 'button' }), modeSeg),
    h('span', { class: 'hint', text: 'Stops writing to the memory: the last stretch loops, and every tap keeps playing it with its own pitch, filter and place.' }),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: 'LENGTH' }), seg(P('Freeze Length'), lens, 'How much loops: the pattern’s cycle, a bar, a beat or an eighth.', true)),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: 'WHILE FROZEN' }), seg(P('Freeze Dry'), ['Dry passes', 'Dry muted'], 'The dry sound while frozen.', true)),
    h('div', { style: 'height:1px;background:var(--line)' }),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: '⚄ RANDOM FREEZE' }), h('div', { class: 'sp' }), toggle(P('Random Freeze'), 'On', 'Random freeze: it freezes by itself now and then.', true)),
    h('div', { class: 'row', style: 'gap:6px' }, knob(P('Random Freeze Chance'), 'Chance', null, 'Chance per bar.', 28, 50), h('div', { class: 'col', style: 'gap:4px' }, h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'holds' }), seg(P('Random Freeze Holds'), ['1 bar', '1-2', '1-4'], 'How long each random freeze lasts.', true)),
      h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'lengths' }), lensRow))));
  openPop(anchor, box);
}
function bindModRedraw() { let q = 0; const f = () => { if (q) return; q = requestAnimationFrame(() => { q = 0; KNOBS.forEach((k) => k()); if (S.dial) showDial(); }); };
  for (let k = 1; k <= 16; ++k) ['Source', 'Target', 'Amount'].forEach((n) => bind(P('Mod ' + k + ' ' + n), f)); for (let i = 1; i <= 3; ++i) ['Target', 'Amount'].forEach((n) => bind(P('LFO ' + i + ' ' + n), f)); }
function keyLabelBind() { bind(P('Scale'), () => { keyLabel(); drawEditor(); showTap(); }); bind(P('MIDI Root'), () => { keyLabel(); drawEditor(); showTap(); }); }
function savePreset() { const n = prompt('Save this sound as a preset:', S.presetName || 'My rain'); if (n) { post('preset save ' + n); toast('Saved "' + n + '"'); } }

// ----- the pattern editor: level above (the sound's waveform behind it), pitch below (the scale's rows shaded)
const ED = { W: 2500, H: 356, L: 96, R: 24, lvlTop: 26, lvlH: 120, pTop: 172, pH: 160 };
function edSize() {
  const cv = $('ed'), w = Math.max(200, cv.clientWidth) * 2, hh = Math.max(200, cv.clientHeight) * 2;
  if (cv.width !== w || cv.height !== hh) cv.width = w, cv.height = hh;
  ED.W = w, ED.H = hh; const avail = hh - 26 - 26 - 18;
  ED.lvlTop = 26, ED.lvlH = Math.round(avail * 0.36), ED.pTop = ED.lvlTop + ED.lvlH + 26, ED.pH = avail - ED.lvlH;
}
const lens = [[1, '¼ bar'], [2, '½ bar'], [4, '1 bar'], [8, '2 bars'], [12, '3 bars'], [16, '4 bars'], [32, '8 bars'], [5, '5/4'], [3.5, '7/8']], grids = [[1, '1/4'], [2, '1/8'], [4 / 3, '1/8D'], [3, '1/8T'], [4, '1/16'], [8 / 3, '1/16D'], [6, '1/16T'], [8, '1/32'], [16, '1/64']];
const xOf = (beats, p) => ED.L + (beats / p.len) * (ED.W - ED.L - ED.R);
const beatsOfX = (x, p) => ((x - ED.L) / (ED.W - ED.L - ED.R)) * p.len;
const yLvl = (lv) => ED.lvlTop + ED.lvlH * (1 - lv);
const PR = 30; // the pitch lane shows -30 .. +30 semitones
const yPitch = (st) => ED.pTop + ED.pH * (0.5 - st / (2 * PR));
const pitchOfY = (y) => (0.5 - (y - ED.pTop) / ED.pH) * 2 * PR;
function drawEditor() {
  edSize(); const cv = $('ed'), g = cv.getContext('2d'), p = curPat(), W = ED.W, iw = W - ED.L - ED.R;
  g.clearRect(0, 0, W, ED.H);
  const steps = Math.round(p.len * p.grid);
  g.fillStyle = CV.lane; g.fillRect(ED.L, ED.lvlTop, iw, ED.lvlH); g.fillRect(ED.L, ED.pTop, iw, ED.pH);
  // the waveform of the last cycle, behind the level lane
  if (S.wave.length && S.playing === S.slotEdit) {
    const n = S.wave.length, mid = ED.lvlTop + ED.lvlH / 2; g.beginPath();
    for (let i = 0; i < n; ++i) { const x = ED.L + (i + 0.5) / n * iw, a = Math.sqrt(Math.min(1, S.wave[i])) * ED.lvlH * 0.47; i ? g.lineTo(x, mid - a) : g.moveTo(x, mid - a); }
    for (let i = n - 1; i >= 0; --i) { const x = ED.L + (i + 0.5) / n * iw, a = Math.sqrt(Math.min(1, S.wave[i])) * ED.lvlH * 0.47; g.lineTo(x, mid + a); }
    g.closePath(); g.fillStyle = 'rgba(120,170,205,.32)'; g.fill();
  }
  // the scale's rows
  const sc = SCALES[scaleNow()], root = rootNow(), semiH = ED.pH / (2 * PR);
  for (let st = -PR; st <= PR; ++st) { if (sc.length && !inScale(st)) continue; const y = yPitch(st); g.fillStyle = sc.length ? (((st % 12) + 12) % 12 === 0 ? 'rgba(63,154,151,.26)' : 'rgba(63,154,151,.08)') : (((st % 12) + 12) % 12 === 0 ? 'rgba(63,154,151,.16)' : 'rgba(0,0,0,0)'); g.fillRect(ED.L, y - semiH / 2, iw, semiH); }
  for (let s = 0; s <= steps; ++s) {
    const x = xOf(s / p.grid, p), beat = onBeat(s / p.grid), bar = onBeat(s / p.grid / 4);
    g.strokeStyle = bar ? CV.faint : beat ? CV.line : CV.line; g.lineWidth = bar ? 2 : 1.4;
    g.beginPath(); g.moveTo(x, ED.lvlTop); g.lineTo(x, ED.lvlTop + ED.lvlH); g.moveTo(x, ED.pTop); g.lineTo(x, ED.pTop + ED.pH); g.stroke();
  }
  )PTHTML"
R"PTHTML(g.font = 'italic 600 19px -apple-system,Segoe UI,sans-serif'; g.fillStyle = CV.dim; g.textAlign = 'right';
  g.fillText('Level', ED.L - 12, ED.lvlTop + 20); g.fillText('Pitch', ED.L - 12, ED.pTop - 6);
  g.font = '600 16px -apple-system,Segoe UI,sans-serif';
  for (const st of [24, 12, 0, -12, -24]) { const y = yPitch(st); g.strokeStyle = st === 0 ? CV.faint : CV.line; g.lineWidth = st === 0 ? 2 : 1.2; g.beginPath(); g.moveTo(ED.L, y); g.lineTo(W - ED.R, y); g.stroke(); g.fillStyle = CV.dim; g.fillText(S.names ? noteName(root + st) : (st > 0 ? '+' : '') + st, ED.L - 12, y + 6); }
  if (S.playing === S.slotEdit) { const x = ED.L + S.pos * iw; g.strokeStyle = 'rgba(47,158,143,0.6)'; g.lineWidth = 2.5; g.beginPath(); g.moveTo(x, ED.lvlTop); g.lineTo(x, ED.pTop + ED.pH); g.stroke(); }
  g.textAlign = 'center'; g.fillStyle = CV.faint;
  for (let b = 0; b <= p.len; b += 4) g.fillText(b === 0 ? 'sound' : 'bar ' + (b / 4 + 1), b === 0 ? ED.L + 26 : xOf(b, p), 18);
  if (S.snapPat >= 0) { g.fillStyle = CV.smooth; g.font = '700 17px -apple-system,sans-serif'; g.fillText('playing Snapshot ' + (S.snapPat + 1) + '’s own pattern', (ED.L + W) / 2, 18); }
  // a line being drawn
  if (S.lineDraw) { g.strokeStyle = CV.lock; g.lineWidth = 4; g.setLineDash([12, 9]); g.beginPath(); g.moveTo(S.lineDraw[0], S.lineDraw[1]); g.lineTo(S.lineDraw[2], S.lineDraw[3]); g.stroke(); g.setLineDash([]); }
  p.taps.forEach((t, i) => {
    const x = xOf(t[1] + t[2] * 0.25, p), on = t[0] > 0, col = !on ? '#b7c7d1' : tapCol(t);
    const sel = i === S.sel, a = S.act[i] || 0, nl = Object.keys(t[16] || {}).length;
    if (t[11] < 0.999) { g.fillStyle = 'rgba(63,134,194,0.12)'; g.fillRect(x, ED.lvlTop + ED.lvlH - 8, t[11] * iw, 8); }
    const y = yLvl(t[6]);
    g.strokeStyle = col; g.globalAlpha = on ? 0.6 : 0.4; g.lineWidth = 3; g.beginPath(); g.moveTo(x, ED.lvlTop + ED.lvlH); g.lineTo(x, y); g.stroke(); g.globalAlpha = 1;
    drawDropShape(g, x, y, sel ? 12 : 10, col, sel);
    if (nl) { g.fillStyle = CV.lock; g.fillRect(x + 9, y - 24, 10, 10); }
    if (a > 0.01 && on) { g.strokeStyle = col; g.globalAlpha = Math.min(0.8, a * 2); g.lineWidth = 2; const rr = 12 + 24 * Math.min(1, a * 3); g.beginPath(); g.ellipse(x, ED.lvlTop + ED.lvlH - 5, rr, rr * 0.28, 0, 0, Math.PI * 2); g.stroke(); g.globalAlpha = 1; }
    const st = t[3] + t[4] / 100, py = yPitch(st);
    g.strokeStyle = col; g.globalAlpha = 0.35; g.lineWidth = 2; g.beginPath(); g.moveTo(x, yPitch(0)); g.lineTo(x, py); g.stroke(); g.globalAlpha = 1;
    g.fillStyle = sel ? CV.ink : col; g.beginPath(); g.arc(x, py, sel ? 9 : 7.5, 0, Math.PI * 2); g.fill();
    if (sc.length && !inScale(t[3])) { g.strokeStyle = CV.warn; g.lineWidth = 2.5; g.beginPath(); g.arc(x, py, 12, 0, Math.PI * 2); g.stroke(); }
    g.fillStyle = CV.ink; g.font = '700 16px -apple-system,Segoe UI,sans-serif';
    if (Math.abs(st) > 0.005 || sel || S.names) g.fillText(S.names ? pcName(root + t[3]) + (Math.abs(t[4]) > 0.5 ? (t[4] > 0 ? '+' : '') + Math.round(t[4]) : '') : (st > 0 ? '+' : '') + (Math.abs(t[4]) > 0.5 ? st.toFixed(2) : Math.round(t[3])), x, py - 13);
    if (t[13] > 0 || t[12] < 1) { g.fillStyle = CV.warn; g.font = '700 14px -apple-system,Segoe UI,sans-serif'; g.fillText(t[13] > 0 ? S.conds[t[13]] : Math.round(t[12] * 100) + '%', x, ED.lvlTop + ED.lvlH + 18); }
    if (S.short.has(i)) { g.fillStyle = CV.warn; g.fillText('late', x, ED.pTop + ED.pH + 16); }
  });
  if (!p.taps.length) { g.fillStyle = CV.faint; g.font = '600 21px -apple-system,Segoe UI,sans-serif'; g.fillText('No taps: click a step to add a drop, tap the pad, or record from MIDI.', (ED.L + W) / 2, ED.lvlTop + ED.lvlH / 2); }
  MODESEGS.forEach((f) => f());
}
function edPoint(e) { const cv = $('ed'), r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * (ED.W / r.width), (e.clientY - r.top) * (ED.H / r.height)]; }
function hitTap(x, y) {
  const p = curPat(); let best = -1, bd = 1e9;
  p.taps.forEach((t, i) => { const tx = xOf(t[1] + t[2] * 0.25, p), inLvl = y < ED.pTop - 8, ty = inLvl ? yLvl(t[6]) : yPitch(t[3] + t[4] / 100); const d = Math.hypot(tx - x, (ty - y) * 0.6); if (d < bd) bd = d, best = i; });
  return bd < 24 ? best : -1;
}
function columnTap(x) { // the tap in the column under x (within half a step)
  const p = curPat(), half = 0.5 * (ED.W - ED.L - ED.R) / Math.max(1, p.len * p.grid); let best = -1, bd = 1e9;
  p.taps.forEach((t, i) => { const d = Math.abs(xOf(t[1] + t[2] * 0.25, p) - x); if (d < bd) bd = d, best = i; });
  return bd <= Math.max(half, 14) ? best : -1;
}
const onBeat = (b) => Math.abs(b - Math.round(b)) < 1e-4;
function snapBeats(b, p) { const s = Math.max(1, Math.min(Math.round(p.len * p.grid), Math.round(b * p.grid))); return s / p.grid; }
function selectTap(i) { S.sel = i; showTap(); KNOBS.forEach((f) => f()); drawEditor(); paintSpace(); }
const stOfY = (y) => snapSt(Math.max(-24, Math.min(24, pitchOfY(y))));
function notePalette(i, ev) {
  const t = curPat().taps[i]; if (!t) return;
  const root = rootNow(), sc = SCALES[scaleNow()], oct = Math.floor((root + t[3]) / 12) * 12;
  const pcs = sc.length ? sc.map((d) => ((root % 12) + d) % 12) : [...Array(12).keys()];
  const set = (st) => { t[3] = Math.max(-24, Math.min(24, st)); afterTap(); notePalette(i, ev); };
  const row1 = h('div', { class: 'notes' }), row2 = h('div', { class: 'notes' });
  pcs.forEach((pc) => { let n = oct + pc; if (n - root > t[3] + 6) n -= 12; if (n - root < t[3] - 6) n += 12; row1.append(h('button', { text: NN[pc], class: Math.round(t[3]) === n - root ? 'on' : '', onclick: () => set(n - root) })); });
  row2.append(h('button', { text: '−8va', onclick: () => set(t[3] - 12) }), h('button', { text: '+8va', onclick: () => set(t[3] + 12) }), h('button', { text: '0', onclick: () => set(0) }),
    h('button', { text: '−5 ct', onclick: () => { t[4] = Math.max(-50, t[4] - 5); afterTap(); } }), h('button', { text: '+5 ct', onclick: () => { t[4] = Math.min(50, t[4] + 5); afterTap(); } }));
  const box = h('div', { class: 'col', style: 'gap:5px;background:var(--pill);margin:-8px;padding:8px;border-radius:10px' }, h('span', { class: 'lbl', style: 'color:#fff;opacity:.85', text: 'TAP ' + (i + 1) + (sc.length ? ' · IN ' + pcName(root) + ' ' + P('Scale').labels[scaleNow()].toUpperCase() : '') }), row1, row2);
  const p = $('pop'); p.innerHTML = ''; p.append(box); placeAt(p, ev.clientX + 10, ev.clientY + 10);
}
function edInit() {
  const cv = $('ed');
  cv.onpointerdown = (e) => {
    if (e.button !== 0) return; e.preventDefault(); cv.setPointerCapture(e.pointerId); closePop();
    const p = curPat(), [x, y] = edPoint(e);
    if (x < ED.L - 6) return;
    const lane = y < ED.pTop - 8 ? 'lvl' : 'pitch';
    // drawing a melody: every tap the pencil crosses takes the note under it; a line sets a straight run
    if (lane === 'pitch' && S.draw === 'pencil') {
      const paint = (ev) => { const [mx, my] = edPoint(ev); const i = columnTap(mx); if (i >= 0) { p.taps[i][3] = stOfY(my); p.taps[i][4] = 0; S.sel = i; } showTap(); drawEditor(); sendPat(); };
      paint(e); cv.onpointermove = paint; cv.onpointerup = () => { cv.onpointermove = null; cv.onpointerup = null; }; return;
    }
    if (lane === 'pitch' && S.draw === 'line') {
      S.lineDraw = [x, y, x, y];
      cv.onpointermove = (ev) => { const [mx, my] = edPoint(ev); S.lineDraw[2] = mx; S.lineDraw[3] = my; drawEditor(); };
      cv.onpointerup = () => { const [x0, y0, x1, y1] = S.lineDraw; S.lineDraw = null; const a = Math.min(x0, x1), b = Math.max(x0, x1);
        p.taps.forEach((t) => { const tx = xOf(t[1], p); if (tx >= a - 8 && tx <= b + 8) { const u = b > a ? (tx - x0) / (x1 - x0) : 0; t[3] = stOfY(y0 + (y1 - y0) * Math.max(0, Math.min(1, u))); t[4] = 0; } });
        cv.onpointermove = null; cv.onpointerup = null; showTap(); drawEditor(); sendPat(); }; return;
    }
    let i = hitTap(x, y);
    if (i < 0 && lane === 'pitch') { const c = columnTap(x); if (c >= 0) { i = c; p.taps[i][3] = stOfY(y); p.taps[i][4] = 0; sendPat(); } } // a click in a tap's column: its dot jumps there
    if (i < 0) {
      if (p.taps.length >= 32) { toast('A pattern holds 32 taps'); return; }
      const b = snapBeats(beatsOfX(x, p), p);
      i = p.taps.findIndex((t) => Math.abs(t[1] - b) < 1e-4);
      if (i < 0) { const t = newTap(b); const fixed = P('Click Velocity') && Math.round(P('Click Velocity').v) === 1;
        if (lane === 'lvl') t[6] = fixed ? 0.8 : Math.max(0.05, Math.min(1, 1 - (y - ED.lvlTop) / ED.lvlH)); else t[3] = stOfY(y);
        p.taps.push(t); sortTaps(p); i = p.taps.indexOf(t); sendPat(); }
    }
    selectTap(i);
    const t = p.taps[i]; let y0 = y, st0 = t[3] + t[4] / 100;
    const moveTime = e.altKey;
    cv.onpointermove = (ev) => {
      const [mx, my] = edPoint(ev);
      if (moveTime) { t[1] = ev.shiftKey ? Math.max(0.02, Math.min(p.len, beatsOfX(mx, p))) : snapBeats(beatsOfX(mx, p), p); sortTaps(p); }
      else if (lane === 'lvl') t[6] = Math.max(0.02, Math.min(1, 1 - (my - ED.lvlTop) / ED.lvlH));
      else if (ev.shiftKey) { const st = st0 + (y0 - my) / ED.pH * 2 * PR * 0.08; t[3] = Math.round(st); t[4] = Math.max(-50, Math.min(50, Math.round((st - t[3]) * 100))); }
      else { t[3] = stOfY(my); t[4] = 0; st0 = t[3]; y0 = my; }
      showTap(); drawEditor(); sendPat(); paintSpace();
    };
    cv.onpointerup = () => { cv.onpointermove = null; cv.onpointerup = null; };
  };
  cv.ondblclick = (e) => { const [x, y] = edPoint(e), i = hitTap(x, y), p = curPat(); if (i < 0) return;
    if (y >= ED.pTop - 8) { notePalette(i, e); return; }
    p.taps.splice(i, 1); S.sel = -1; showTap(); drawEditor(); sendPat(); };
  cv.onwheel = (e) => { const [x, y] = edPoint(e); if (y < ED.pTop - 8) return; const i = hitTap(x, y) >= 0 ? hitTap(x, y) : columnTap(x); if (i < 0) return; e.preventDefault();
    const t = curPat().taps[i], d = e.deltaY < 0 ? 1 : -1; t[3] = Math.max(-24, Math.min(24, e.shiftKey ? t[3] + 12 * d : stepSt(t[3], d))); S.sel = i; afterTap(); };
  cv.oncontextmenu = (e) => {
    e.preventDefault(); const [x, y] = edPoint(e), i = hitTap(x, y), p = curPat(); if (i < 0) return; const t = p.taps[i]; selectTap(i);
    const upd = () => { afterTap(); };
    openMenu(e.clientX, e.clientY, [{ head: 'TAP ' + (i + 1) }, { label: t[0] ? 'Mute' : 'Unmute', fn: () => { t[0] = t[0] ? 0 : 1; upd(); } },
      { label: 'Pitch: Crisp', fn: () => { t[5] = 0; upd(); } }, { label: 'Pitch: Smooth', fn: () => { t[5] = 1; upd(); } }, { label: 'Pitch: Spectral', fn: () => { t[5] = 2; upd(); } }, '-',
      { label: 'Pitch to 0', fn: () => { t[3] = 0; t[4] = 0; upd(); } }, { label: 'Octave up', fn: () => { t[3] = Math.min(24, t[3] + 12); upd(); } }, { label: 'Octave down', fn: () => { t[3] = Math.max(-24, t[3] - 12); upd(); } },
      { label: 'Snap every tap to the scale', disabled: !SCALES[scaleNow()].length, fn: () => { p.taps.forEach((tt) => (tt[3] = snapSt(tt[3]))); upd(); } }, '-',
      { label: 'Clear its locks' + (Object.keys(t[16] || {}).length ? ' (' + Object.keys(t[16]).length + ')' : ''), disabled: !Object.keys(t[16] || {}).length, fn: () => { t[16] = {}; upd(); } },
      { label: 'Duplicate (one step later)', fn: () => { if (p.taps.length < 32) { const c = JSON.parse(JSON.stringify(t)); c[1] = Math.min(p.len, t[1] + 1 / p.grid); p.taps.push(c); sortTaps(p); upd(); } } },
      { label: 'Delete', fn: () => { p.taps.splice(i, 1); S.sel = -1; upd(); } }]);
  };
  cv.onmousemove = (e) => { const [x, y] = edPoint(e); const pitch = y >= ED.pTop - 8;
    hint(pitch ? (S.draw === 'pencil' ? 'Draw: drag across the lane; every tap you cross takes the note under the pencil (on the scale).' : S.draw === 'line' ? 'Line: drag a straight run; the taps under it take its notes.' : 'Click in a tap’s column: its dot jumps there. Drag: up or down the scale. Scroll on a dot: one scale step (shift: an octave). Double-click: the note palette.')
      : (hitTap(x, y) >= 0 ? 'Drag a drop up or down for its level; alt-drag to move it in time (shift: off the grid). Double-c)PTHTML"
R"PTHTML(lick deletes it. Right-click for more.' : 'Click a step to add a tap there; how high you click is its velocity. The pale shape behind is the sound of the last cycle.')); };
  cv.onmouseleave = () => hint();
  const setLen = (v) => { const p = curPat(); p.len = v; p.taps = p.taps.filter((t) => t[1] <= v + 1e-6); S.sel = -1; refreshEditor(); sendPat(); };
  const setGrid = (v, l) => { const p = curPat(), k = p.grid / v; if (Math.abs(k - 1) < 1e-6) return;
    const len = Math.max(0.25, Math.min(64, p.len * k));
    p.taps.forEach((t) => (t[1] = t[1] * k)); p.taps = p.taps.filter((t) => t[1] <= len + 1e-6); p.len = len; p.grid = v; S.sel = -1;
    refreshEditor(); sendPat(); toast('Step ' + l + ': the same steps, ' + (k < 1 ? 'faster' : 'slower')); };
  $('lenBtn').onclick = () => menuFor($('lenBtn'), lens.map(([v, l]) => ({ label: (Math.abs(curPat().len - v) < 1e-4 ? '✓ ' : '   ') + l, fn: () => setLen(v) })));
  $('gridBtn').onclick = () => menuFor($('gridBtn'), grids.map(([v, l]) => ({ label: (Math.abs(curPat().grid - v) < 1e-3 ? '✓ ' : '   ') + l, fn: () => setGrid(v, l) })));
  $('lenBtn').onmouseenter = () => hint('Length: how long one cycle of the pattern is (and how often Repeat feedback comes round).'); $('lenBtn').onmouseleave = () => hint();
  $('gridBtn').onmouseenter = () => hint('Step: the note value of one step. The taps keep their steps, so 1/8 to 1/16 plays the pattern twice as fast.'); $('gridBtn').onmouseleave = () => hint();
  $('patMore').onclick = () => menuFor($('patMore'), [{ head: 'ROLL ' + FC_NAMES[S.slotEdit].toUpperCase() + ' (HOW WILD: ' + Math.round(S.wild * 100) + ' %)' },
    { label: 'Rhythm', small: 'new steps, same notes', fn: () => { remember(); rollPattern({ Rhythm: 1 }, S.wild); } }, { label: 'Melody', small: 'new notes, in the scale', fn: () => { remember(); rollPattern({ Melody: 1 }, S.wild); } },
    { label: 'Levels', fn: () => { remember(); rollPattern({ Levels: 1 }, S.wild); } }, { label: 'Places (Space)', fn: () => { remember(); rollPattern({ Space: 1 }, S.wild); } }, { label: 'A few locks', fn: () => { remember(); rollPattern({ Locks: 1 }, S.wild); } },
    { label: 'Everything in the pattern', fn: () => { remember(); rollPattern({ Rhythm: 1, Melody: 1, Levels: 1, Space: 1 }, S.wild); } },
    '-', { head: 'COPY ' + FC_NAMES[S.slotEdit].toUpperCase() + ' TO' }, ...[0, 1, 2, 3, 4].filter((k) => k !== S.slotEdit).map((k) => ({ label: FC_NAMES[k], fn: () => { post('copy ' + S.slotEdit + ' ' + k); toast('Copied to ' + FC_NAMES[k]); } })),
    '-', { label: 'Clear this pattern', fn: () => { remember(); curPat().taps = []; S.sel = -1; refreshEditor(); sendPat(); } }, { label: 'Undo   ⌘Z', fn: undo }, { label: 'Redo   ⇧⌘Z', fn: redo }]);
  $('keyBtn').onclick = () => { const items = [{ head: 'SCALE' }]; P('Scale').labels.forEach((l, i) => items.push({ label: (scaleNow() === i ? '✓ ' : '   ') + l, fn: () => setParam(P('Scale'), i) }));
    items.push('-', { head: 'ROOT (0 SEMITONES)' }); [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11].forEach((pc) => { const n = 60 + ((pc - 0 + 12) % 12); items.push({ label: (rootNow() % 12 === pc ? '✓ ' : '   ') + NN[pc], fn: () => setParam(P('MIDI Root'), n) }); });
    menuFor($('keyBtn'), items); };
  [...$('drawSeg').children].forEach((b) => (b.onclick = () => { S.draw = b.dataset.m; [...$('drawSeg').children].forEach((x) => x.classList.toggle('on', x === b)); }));
  $('drawSeg').children[0].classList.add('on');
}
function refreshEditor() {
  if (S.tapFiltPaint) S.tapFiltPaint();
  const p = curPat();
  { const L = lens.find(([v]) => Math.abs(v - p.len) < 1e-4), G = grids.find(([v]) => v === p.grid);
    $('lenBtn').textContent = (L ? L[1] : (p.len / 4) + ' bars') + ' ▾'; $('gridBtn').textContent = (G ? G[1] : '1/' + (p.grid * 4)) + ' ▾';
    $('stepCount').textContent = Math.round(p.len * p.grid) + ' steps'; }
  showTap(); drawEditor(); KNOBS.forEach((f) => f()); paintSpace();
}
// keys: the selected tap up or down the scale (shift: an octave), the next or previous tap; L: LOCK
// gestures arm the undo picture; Cmd/Ctrl+Z undoes, Cmd/Ctrl+Shift+Z or Ctrl+Y redoes
document.addEventListener('pointerdown', () => armUndo(), true);
document.addEventListener('wheel', () => { const n = performance.now(); if (!(n - (S.lastWheel || 0) < 600)) armUndo(); S.lastWheel = n; }, { capture: true, passive: true });
document.addEventListener('keydown', (e) => {
  if (e.target && /INPUT|TEXTAREA|SELECT/.test(e.target.tagName)) return;
  const mod = e.metaKey || e.ctrlKey, k = (e.key || '').toLowerCase();
  if (mod && k === 'z') { e.preventDefault(); e.stopPropagation(); if (e.shiftKey) redo(); else undo(); return; }
  if (mod && k === 'y') { e.preventDefault(); e.stopPropagation(); redo(); return; }
  if (!mod && !e.repeat) armUndo();
}, true);
document.addEventListener('keydown', (e) => {
  if (e.target && /INPUT|TEXTAREA/.test(e.target.tagName)) return;
  if ((e.key === 'l' || e.key === 'L') && !e.metaKey && !e.ctrlKey) { S.lockMode = !S.lockMode; showTap(); KNOBS.forEach((f) => f()); toast(S.lockMode ? 'LOCK on: knobs with 🔒 set the selected tap' : 'LOCK off'); return; }
  const p = curPat(); if (!p.taps.length) return;
  if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') { e.preventDefault(); S.sel = S.sel < 0 ? 0 : (S.sel + (e.key === 'ArrowRight' ? 1 : -1) + p.taps.length) % p.taps.length; selectTap(S.sel); }
  if ((e.key === 'ArrowUp' || e.key === 'ArrowDown') && S.sel >= 0) { e.preventDefault(); const t = p.taps[S.sel], d = e.key === 'ArrowUp' ? 1 : -1; t[3] = Math.max(-24, Math.min(24, e.shiftKey ? t[3] + 12 * d : stepSt(t[3], d))); afterTap(); }
});
// ----- TAP (hold longer: harder) and MIDI Record
const songRunning = () => S.beatsMovedAt != null && performance.now() - S.beatsMovedAt < 400; // the host's song position is moving
const beatsNow = () => (S.beats != null ? S.beats + (songRunning() ? ((performance.now() - (S.beatsT || 0)) / 1000) * ((S.bpm || 120) / 60) : 0) : 0);
// v0.4.3: how many taps TAP and MIDI Record take: 4, 8, 16, 32, or as many as the pattern you are on has (the default)
const tapNeed = () => { const i = Math.round(P('Tap Count').v); return i >= 4 ? Math.max(1, curPat().taps.length || 8) : [4, 8, 16, 32][i] || 8; };
function countInPop(anchor) {
  const box = h('div', { class: 'col', style: 'gap:7px;width:340px' });
  box.append(h('div', { class: 'row' }, h('span', { class: 'ttl', text: 'TAP: COUNT-IN' })),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', style: 'width:92px', text: 'COUNT IN' }), seg(P('Count In'), ['Off', '1 bar', '2 bars'], 'Off: the first tap starts the clock (as before). 1 or 2 bars: TAP arms, counts in with the song, then records.', true)),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', style: 'width:92px', text: 'RECORD FOR' }), seg(P('TAP Records'), ['The pattern', 'Until the tap count'], 'How long it records: the pattern’s length, or until you have tapped the Tap Count.', true)),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', style: 'width:92px', text: 'SNAP' }), seg(P('TAP Snap'), ['Off', 'To the step'], 'Snap each tap to the pattern’s step.', true)),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', style: 'width:92px', text: 'CLICK' }), seg(P('Count Click'), ['Off', 'On'], 'A click on every beat while it counts in and records (the bar is higher).', true)),
    h('span', { class: 'hint', style: 'font-size:10.5px', text: 'With a count-in, press TAP: it arms, counts in with the song, then every tap lands where you played it. Press again while counting to cancel.' }));
  openPop(anchor, box);
}
function tapPadInit() {
  const pad = $('tapPad'), st = $('tapStatus'); let times = [], vels = [], timer = null, down = 0;
  if (!$('tapMore')) { const m = h('button', { class: 'btn', id: 'tapMore', style: 'padding:0 6px', text: '▾', 'data-pop': '1', title: 'TAP: count-in, record for, snap, click' }); m.onclick = () => countInPop(m); pad.after(m); }
  const ciBars = () => Math.round(P('Count In').v);
  const ciStop = (msg) => { S.ci = null; post('metro 0'); pad.classList.remove('on'); pad.textContent = 'TAP'; if (msg) toast(msg); };
  const ciFinish = () => { const c = S.ci, p = curPat(); if (!c) return; if (!c.taps.length) return ciStop('No taps: nothing changed.');
    remember(); const snap = Math.round(P('TAP Snap').v) === 1, untilCount = Math.round(P('TAP Records').v) === 1;
    if (untilCount) { const last = Math.max(...c.taps.map((x) => x[0])); p.len = Math.max(p.len, Math.min(64, Math.ceil((last + 1e-3) / 4) * 4)); }
    const seen = new Set();
    p.taps = c.taps.map(([b, v]) => { let d = snap ? Math.round(b * p.grid) / p.grid : Math.round(b * 1000) / 1000; if (d <= 1e-4) d = p.len; d = Math.min(p.len, d); const t = newTap(d); t[6] = v; return t; })
      .filter((t) => { const k = Math.round(t[1] * 1000); if (seen.has(k)) return false; seen.add(k); return true; }).slice(0, 32);
    sortTaps(p); S.sel = -1; sendPat(); refreshEditor(); ciStop('Tapped ' + p.taps.length + ' taps into pattern ' + (S.slotEdit + 1) + '.'); };
  const ciNow = () => { const c = S.ci; return c && c.free ? c.b0 + ((performance.now() - c.t0) / 1000) * ((S.bpm || 120) / 60) : beatsNow(); };
  const ciLoop = () => { const c = S.ci; if (!c) return; const now = ciNow();
    if (c.phase !== 'rec' && now >= c.start) c.phase = 'rec';
    if (c.phase !== 'rec') { c.phase = now < c.start - ciBars() * 4 ? 'arm' : 'count'; pad.textContent = c.phase === 'arm' ? 'armed…' : 'in ' + Math.max(1, Math.ceil(c.start - now)); }
    else { const p = curPat(), need = c.need, untilCount = Math.round(P('TAP Records').v) === 1;
      pad.textContent = '● ' + c.taps.length + (untilCount ? ' / ' + need : ' · ' + Math.max(0, Math.ceil(c.start + p.len - now)));
      if ((!untilCount && now >= c.start + p.len) || (untilCount && c.taps.length >= need) || now > c.start + 64) return ciFinish(); }
    setTimeout(ciLoop, 20); }; // a timer, not animation frames: it keeps counting even when the window is covered
  const ciStart = () => { const free = !songRunning(), now = beatsNow(), bars = ciBars(); S.ci = { phase: 'arm', start: free ? now + bars * 4 : (Math.floor(now / 4) + 1 + bars) * 4, taps: [], need: tapNeed(), free, b0: now, t0: performance.now() };
    if (free) toast('The song is stopped: counting in on Patter’s own clock (' + Math.round(S.bpm || 120) + ' bpm)'); if (Math.round(P('Count Click').v) === 1) post('metro 1'); pad.classList.add('on'); ciLoop(); };

  const need = tapNeed;
  const reset = (m) => { times = []; vels = []; pad.classList.remove('on'); pad.textContent = 'TAP'; if (m) toast(m); };
  pad.onpointerdown = (e) => { e.preventDefault();
    if (ciBars() > 0) { if (!S.ci) return ciStart(); if (S.ci.phase !== 'rec') return ciStop('Count-in cancelled'); down = performance.now(); S.ci.tapAt = ciNow() - S.ci.start; return; }
    down = performance.now(); times.push(down); pad.classList.add('on'); clearTimeout(timer); timer = setTimeout(() => reset('Too long: again.'), 4000);
    const n = times.length - 1; pad.textContent = n === 0 ? 'go: ' + need() : n + ' / ' + need(); void st; };
  pad.onpointerup = () => { if (S.ci && S.ci.phase === 'rec' && S.ci.tapAt != null) { const held = performance.now() - down, fixed = P('TAP Velocity') && Math.round(P('TAP Velocity').v) === 1; S.ci.taps.push([S.ci.tapAt, fixed ? 0.85 : Math.max(0.25, Math.min(1, 0.25 + held / 280))]); S.ci.tapAt = null; return; }
    if (!times.length) return; const held = performance.now() - down, fixed = P('TAP Velocity') && Math.round(P('TAP Velocity').v) === 1;
    vels.push(fixed ? 0.85 : Math.max(0.25, Math.min(1, 0.25 + held / 280))); const n = times.length - 1;
    if (n >= need()) { clearTimeout(timer); post('taps ' + times.slice(1).map((x, i) => Math.round(x - times[0]) + ':' + vels[i + 1].toFixed(2)).join(' ')); reset('Tapped into ' + FC_NAMES[S.slotEdit] + '.'); } };
  pad.onmouseenter = () => hint('TAP: the first tap starts the c)PTHTML"
R"PTHTML(lock, the next ones become taps. Hold a tap longer for a harder hit (its velocity).'); pad.onmouseleave = () => hint();
  bind(P('Tap Count'), () => reset());
  const rb = $('recBtn'), rp = P('MIDI Record');
  rb.onclick = () => setParam(rp, rp.v >= 0.5 ? 0 : 1);
  rb.oncontextmenu = (e) => { e.preventDefault(); learnMenu(rp, e.clientX, e.clientY); };
  rb.onmouseenter = () => hint('MIDI Record: the first note starts the clock; the next notes become taps at their times, pitches and velocities.'); rb.onmouseleave = () => hint();
  bind(rp, () => rb.classList.toggle('on', rp.v >= 0.5));
}
function showRec(r) {
  const n = tapNeed();
  $('recBtn').textContent = r.state === 1 ? '● play…' : r.state === 2 ? '● ' + r.n + ' / ' + n : '● Rec';
}
// ----- Follow (v0.4.2): listen for the key and tempo of what comes in; a related key at a roll of the dice
const KEYN = (k, minor) => NN[k] + (minor ? ' minor' : ' major');
function scaleIdx(name) { return P('Scale').labels.indexOf(name); }
function applyKey(root, scaleName) { const rp = P('MIDI Root'), sp = P('Scale'); const base = Math.round(rp.v) - (((Math.round(rp.v) % 12) + 12) % 12); setParam(rp, base + root); const si = scaleIdx(scaleName); if (si >= 0) setParam(sp, si); keyLabel(); }
function relatedKeys() { // from the key now: [root pc, scale name, how]
  const r = ((rootNow() % 12) + 12) % 12, sc = P('Scale').labels[scaleNow()] || 'Major', minorish = /Minor|Dorian|Phrygian/.test(sc), out = [], from = S.relFrom || { 0: 1, 1: 1, 2: 1, 3: 1, 4: 1 };
  const base = sc === 'Off' ? 'Major' : sc;
  if (from[0]) out.push(minorish ? [(r + 3) % 12, 'Major', 'Relative'] : [(r + 9) % 12, 'Minor', 'Relative']);
  if (from[1]) out.push([(r + 7) % 12, base, 'Fifth up']);
  if (from[2]) out.push([(r + 5) % 12, base, 'Fourth up']);
  if (from[3]) out.push([r, minorish ? 'Major' : 'Minor', 'Parallel']);
  if (from[4]) ['Dorian', 'Mixolydian', 'Lydian', 'Phrygian'].filter((m) => m !== sc && scaleIdx(m) >= 0).forEach((m) => out.push([r, m, 'Neighbour mode']));
  return out;
}
function rollRelated() {
  const c = relatedKeys(); if (!c.length) return toast('Pick at least one kind of related key');
  if (!S.homeKey) S.homeKey = [((rootNow() % 12) + 12) % 12, P('Scale').labels[scaleNow()]];
  const [r, sc, how] = c[Math.floor(rnd() * c.length)]; remember(); applyKey(r, sc); toast(how + ': ' + NN[r] + ' ' + sc);
}
function followPop(anchor) {
  const box = h('div', { class: 'col', style: 'gap:7px;width:390px' }), f = S.follow || {};
  const flen = S.fLen != null ? S.fLen : 4;
  const lenSeg = h('div', { class: 'seg sm' }); [[4, '4 bars'], [8, '8 bars'], [0, 'Until stopped']].forEach(([v, l]) => lenSeg.append(h('button', { text: l, class: flen === v ? 'on' : '', onclick: () => { S.fLen = v; followPop(anchor); } })));
  const listening = !!f.on;
  const listenB = h('button', { class: 'btn sm' + (listening ? ' on' : ''), text: listening ? '■ Listening…' : '● Listen', onclick: () => {
    if (listening) { post('follow 0'); S.fUntil = null; } else { post('follow 1'); S.fUntil = flen ? beatsNow() + 4 * flen : null; S.follow = { on: 1 }; }
    setTimeout(() => followPop(anchor), 120); } });
  const inKey = f.key != null ? (f.minor ? [0, 2, 3, 5, 7, 8, 10] : [0, 2, 4, 5, 7, 9, 11]).map((d) => (d + f.key) % 12) : [];
  const chroma = h('div', { style: 'display:flex;gap:2px;align-items:flex-end;height:34px' });
  (f.chroma || new Array(12).fill(0.05)).forEach((v, i) => chroma.append(h('div', { title: NN[i], style: 'flex:1;border-radius:2px 2px 0 0;height:' + Math.max(2, v * 34) + 'px;background:' + (inKey.includes(i) ? 'var(--rain)' : 'var(--line)') })));
  const names = h('div', { style: 'display:flex;gap:2px;font-size:9px;color:var(--dim)' }, ...NN.map((n) => h('span', { style: 'flex:1;text-align:center', text: n })));
  const keyText = f.key != null ? KEYN(f.key, f.minor) : '–';
  const sure = f.sure != null ? Math.round(f.sure * 100) + ' % sure · next: ' + KEYN(f.key2, f.minor2) + ' (' + Math.round(f.sure2 * 100) + ' %)' : listening ? 'listening… play a few bars' : 'press Listen and play a few bars';
  const from = S.relFrom || (S.relFrom = { 0: 1, 1: 1, 2: 1, 3: 1, 4: 1 });
  const fromRow = h('div', { class: 'row', style: 'gap:3px;flex-wrap:wrap' });
  ['Relative', 'Fifth up', 'Fourth up', 'Parallel', 'Neighbour modes'].forEach((l, i) => fromRow.append(h('button', { class: 'btn sm' + (from[i] ? ' on' : ''), text: l, onclick: () => { from[i] = from[i] ? 0 : 1; followPop(anchor); } })));
  const autoSeg = h('div', { class: 'seg sm' }); [[0, 'Off'], [4, 'Every 4 bars'], [8, '8'], [16, '16']].forEach(([v, l]) => autoSeg.append(h('button', { text: l, class: (S.relAuto || 0) === v ? 'on' : '', onclick: () => {
    S.relAuto = v; S.relNext = null; S.relAway = false; if (v) S.homeKey = [((rootNow() % 12) + 12) % 12, P('Scale').labels[scaleNow()]]; followPop(anchor); } })));
  box.append(h('div', { class: 'row' }, h('span', { class: 'ttl', text: 'FOLLOW THE INPUT' }), h('div', { class: 'sp' }), listenB),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'hint', text: 'listen for' }), lenSeg),
    h('div', { style: 'display:grid;grid-template-columns:1.4fr 1fr;gap:8px' },
      h('div', { class: 'col', style: 'gap:2px' }, h('span', { class: 'lbl', text: 'KEY' }), h('span', { style: 'font-size:19px;font-weight:800', text: keyText }), h('span', { class: 'hint', style: 'font-size:10.5px', text: sure }), chroma, names),
      h('div', { class: 'col', style: 'gap:2px' }, h('span', { class: 'lbl', text: 'TEMPO' }), h('span', { style: 'font-size:19px;font-weight:800', text: f.bpm ? f.bpm + ' bpm' : '–' }), h('span', { class: 'hint', style: 'font-size:10.5px', text: 'from the attacks; for Sync off' }))),
    h('div', { class: 'row', style: 'gap:4px;flex-wrap:wrap' },
      h('button', { class: 'btn sm', text: 'Set Root & Scale', onclick: () => { if (f.key == null) return toast('Nothing heard yet'); remember(); applyKey(f.key, f.minor ? 'Minor' : 'Major'); S.homeKey = null; toast('Key: ' + KEYN(f.key, f.minor)); } }),
      h('button', { class: 'btn sm', text: 'Set Free tempo', onclick: () => { if (!f.bpm) return toast('No tempo heard yet'); remember(); setParam(P('Free Length'), curPat().len * 60000 / f.bpm); toast('Free Length: one cycle at ' + f.bpm + ' bpm'); } }),
      h('button', { class: 'btn sm' + (S.fKeep ? ' on' : ''), text: 'Keep following: ' + (S.fKeep ? 'On' : 'Off'), onclick: () => { S.fKeep = !S.fKeep; if (S.fKeep && !f.on) post('follow 1'); followPop(anchor); } })),
    h('div', { style: 'height:1px;background:var(--line)' }),
    h('div', { class: 'row', style: 'gap:5px' }, h('span', { class: 'lbl', text: '⚄ A RELATED KEY' }), h('div', { class: 'sp' }), h('button', { class: 'btn sm on', text: '⚄ Roll', onclick: () => { rollRelated(); followPop(anchor); } }),
      h('button', { class: 'btn sm', text: 'Home', title: 'Back to the key before the rolls', onclick: () => { if (S.homeKey) { applyKey(S.homeKey[0], S.homeKey[1]); toast('Home: ' + NN[S.homeKey[0]] + ' ' + S.homeKey[1]); } } })),
    h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'from' }), fromRow),
    h('div', { class: 'row', style: 'gap:4px' }, h('span', { class: 'hint', text: 'on its own' }), autoSeg, h('span', { class: 'hint', style: 'font-size:10.5px', text: 'a related key, then home' })),
    h('span', { class: 'hint', style: 'font-size:10.5px', text: 'Listens to what comes in (not the echoes). Keep following changes key at the next bar, when it is sure. Related keys on their own run while the window is open.' }));
  S.followPopOpen = () => followPop(anchor);
  openPop(anchor, box);
}
function followTick() { // each update: stop listening after its bars; keep following; related keys on their own
  const f = S.follow || {}, now = beatsNow(), bar = Math.floor(now / 4);
  if (f.on && S.fUntil != null && now >= S.fUntil && !S.fKeep) { post('follow 0'); S.fUntil = null; }
  if (bar === S.fBar) return; S.fBar = bar;
  if (S.fKeep && f.key != null && f.sure > 0.6) { const sc = f.minor ? 'Minor' : 'Major'; if (((rootNow() % 12) + 12) % 12 !== f.key || P('Scale').labels[scaleNow()] !== sc) applyKey(f.key, sc); }
  if (S.relAuto) {
    if (S.relNext == null) S.relNext = bar + S.relAuto;
    else if (bar >= S.relNext) { S.relNext = bar + S.relAuto;
      if (S.relAway) { if (S.homeKey) applyKey(S.homeKey[0], S.homeKey[1]); S.relAway = false; }
      else { const c = relatedKeys(); if (c.length) { const [r, sc] = c[Math.floor(rnd() * c.length)]; applyKey(r, sc); S.relAway = true; } } }
  }
}
function keyLabel() { const b = $('keyBtn'); if (b) b.textContent = pcName(rootNow()) + ' · ' + (P('Scale').labels[scaleNow()] || 'Off') + ' ▾'; }

// ----- the plugin talks
const zoomFit = () => { const s = Math.min(window.innerWidth / 1280, window.innerHeight / 940); S.zoom = s; $('app').style.transform = 'translate(' + Math.max(0, (window.innerWidth - 1280 * s) / 2) + 'px,' + Math.max(0, (window.innerHeight - 940 * s) / 2) + 'px) scale(' + s + ')'; };
window.addEventListener('resize', zoomFit);
function takePats(raw) { // the plugin's taps: locks arrive as [[index, value], ...]; kept here as {index: value}; then Behind
  S.pats = raw.map((p) => ({ len: p.len, grid: p.grid, taps: p.taps.map((t) => { const o = t.slice(0, 16); while (o.length < 16) o.push(0); const l = {}; (t[16] || []).forEach(([k, v]) => (l[k] = v)); o.push(l); o.push(t[17] ? 1 : 0); o.push(t[18] || 1, t[19] || 0, t[20] != null ? t[20] : 0.3, t[21] ? 1 : 0, t[22] || 0, t[23] || 0, t[24] || 0, t[25] != null ? t[25] : 0.3, t[26] != null ? t[26] : 0.5); return o; }) }));
}
window.tc = {
  init(d) {
    S.params = {}; S.byName = {};
    d.params.forEach((p) => { S.params[p.id] = p; S.byName[p.name] = p; p.v = p.def; p.t = ''; });
    S.factory = d.factory; S.conds = d.conds; S.presets = d.presets || []; S.presetName = d.presetName || ''; S.smoothMs = d.smoothLatencyMs; S.specMs = d.specLatencyMs; S.shapes = d.filterShapes || [];
    S.models = (P('Filter') && P('Filter').labels) || []; S.fpresets = d.factoryPresets || [];
    S.locks = d.locks || []; S.lockOf = {}; S.locks.forEach((id, k) => (S.lockOf[id] = k));
    S.opts = d.opts || [0, 0, 0]; applySkin();
    S.curves = (d.curves || [[], [], []]).map((c) => (c.length >= 2 ? c : [[0, 0, 1], [1, 0, 1]]).map(([x, y, t]) => ({ x, y, t })));
    $('ver').textContent = 'Patter v' + d.version; $('presetBtn').textContent = (S.presetName || 'Init') + ' ▾';
    for (const k in binds) delete binds[k];
    KNOBS.length = 0;
    buildHead(); buildParts(); buildTabs(); buildPage(); tapPadInit(); hint();
    keyLabelBind(); bind(P('Transpose'), () => showTap()); bindModRedraw();
    zoomFit();
  },
  upd(u) {
    for (const id in u.v) { const p = S.params[id]; if (!p) continue; p.v = u.v[id]; if (u.t && u.t[id] != null) p.t = u.t[id]; }
    for (const id in u.v) fire(id);
    if (u.pats) { takePats(u.pats); if (S.sel >= curPat().taps.length) S.sel = -1; refreshEditor(); }
    if (u.snapPats) { S.snapPats = u.snapPats; SNAPPAINT.forEach((f) => f()); }
    S.act = u.act || []; S.short = new Set(u.short || []); S.pos = u.pos || 0; S.mod = u.mod || []; S.drops = u.drops || [];
    if (u.wave) S.wave = u.wave; if (u.spec) S.spec = u.spec;
    S.snapPat = u.snapPat != null ? u.snapPat : -1;
    for (let i = 0; i < 32; ++i) { const hst = S.dropHist[i] || (S.dropHist[i] = []); if (S.drops[i * 3] != null) { hst.push([S.drops[i * 3], S.drops[i * 3 + 1], S.drops[i * 3 + 2]]); if (hst.length > 45) hst.shift(); } }
    if (u.slot != null && u.slot !== S.chosen) { S.chosen = u.slot; S.slotEdit = u.slot; S.sel = -1; refreshEditor(); } // what is chosen: you edit it
    if (u.play != null) S.playing = u.play; // what plays this pass (the roll)
    [...document.querySelectorAll('#slots .slot')].forEach((b) => b.classList.toggle('playing', +b.dataset.k === S.playing));
    if (u.rec) showRec(u.rec);
    if (u.snap) { const o = S.snap, n = u.snap; if (o.pos !== n.pos || o.cur !== n.)PTHTML"
R"PTHTML(cur || o.loaded !== n.loaded || o.valid.join() !== n.valid.join()) { S.snap = n; SNAPPAINT.forEach((f) => f()); } }
    if (u.learned) { S.learned = u.learned; S.armed = u.learnArmed; KNOBS.forEach((f) => f()); if (S.armed >= 0) toast('MIDI Learn: move a control on your controller'); }
    if (u.bpm) $('bpmShow').textContent = Math.round(u.bpm * 10) / 10 + ' bpm';
    if (u.fol != null) { const lv = S.act.reduce((a, b) => Math.max(a, b), 0); FOL.fH.push(u.fol); FOL.inH.push(u.folIn != null ? u.folIn : lv); void lv; if (FOL.fH.length > 180) FOL.fH.shift(), FOL.inH.shift(); }
    if (u.sc != null) S.sc = u.sc;
    if (u.beats != null) { if (u.beats !== S.beats) S.beatsMovedAt = performance.now(); S.beats = u.beats; S.beatsT = performance.now(); } if (u.bpm) S.bpm = u.bpm;
    if (u.follow) { const was = JSON.stringify(S.follow || {}); S.follow = u.follow; $('followBtn').classList.toggle('on', !!u.follow.on || !!S.fKeep || !!S.relAuto);
      if (S.followPopOpen && $('pop').style.display !== 'none' && $('pop').textContent.indexOf('FOLLOW THE INPUT') >= 0 && was !== JSON.stringify(u.follow)) S.followPopOpen(); }
    followTick();
    if (u.lfo) S.lfoV = u.lfo; if (u.lfoPh) S.lfoPh = u.lfoPh; if (u.mo) S.mo = u.mo; if (u.dv) S.dv = u.dv;
    if (S.tab === 'lfos') drawLfo(); if (S.tab === 'roll') drawRoll();
    if (S.tab === 'weather' && u.weather != null && u.weather !== S.weatherShownLast) { S.weatherShownLast = u.weather; if (S.weatherBars) S.weatherBars(); if (S.weatherName) S.weatherName(); } if (S.wxHeadName && u.weather != null) S.wxHeadName();
    if (u.weather != null && u.weather !== S.weatherNow) { S.weatherNow = u.weather; if (S.popWeather && $('pop').style.display !== 'none') S.popWeather(); }
    if (u.frozen != null) $('freezeBtn').classList.toggle('on', !!u.frozen || P('Freeze Memory').v >= 0.5);
    if (S.tab === 'follower' && S.folPaint) S.folPaint();
    if (u.pats && anySpectral() !== S.tabSpec) buildTabs();
    MODBARS.forEach((f) => f());
    if (S.popFilter && u.v && (u.v[P('Filter Cutoff').id] != null || u.v[P('Filter Reso').id] != null)) S.popFilter();
    drawEditor(); drawWindow(); drawSpec();
  },
};
$('clearBtn').onclick = () => { post('clear'); toast('Echoes cleared'); };
$('ver').onclick = () => ($('about').style.display = 'flex');
edInit();
post('ready');
requestAnimationFrame(wxLoop);
</script>
</body>
</html>
)PTHTML";
