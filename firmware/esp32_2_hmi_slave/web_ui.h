#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"AEROLAB_HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>AEROLAB // Environmental Monitor</title>
<style>
  :root {
    --bg: #0b1117;
    --panel: #111922;
    --panel-alt: #0d141c;
    --border: #22303c;
    --border-hi: #324659;
    --text: #e6edf3;
    --muted: #8b9bb0;
    --dim: #506175;
    --cyan: #38bdf8;
    --cyan-bg: rgba(56, 189, 248, 0.12);
    --green: #10b981;
    --green-bg: rgba(16, 185, 129, 0.13);
    --amber: #f59e0b;
    --amber-bg: rgba(245, 158, 11, 0.14);
    --red: #ef4444;
    --red-bg: rgba(239, 68, 68, 0.15);
    --mono: "JetBrains Mono", "SFMono-Regular", Consolas, "Liberation Mono", Menlo, monospace;
    --sans: "Inter", -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body {
    background: var(--bg);
    color: var(--text);
    font-family: var(--sans);
    font-size: 13px;
    line-height: 1.45;
    min-height: 100vh;
    -webkit-font-smoothing: antialiased;
  }
  body {
    background-image:
      linear-gradient(rgba(34, 48, 60, 0.16) 1px, transparent 1px),
      linear-gradient(90deg, rgba(34, 48, 60, 0.16) 1px, transparent 1px);
    background-size: 28px 28px;
    display: flex;
    flex-direction: column;
  }
  .mono { font-family: var(--mono); font-variant-numeric: tabular-nums; }

  /* ==================== INSTANT HOVER INFO TOOLTIP ==================== */
  [data-tip] { cursor: help; transition: color 0.15s; }
  [data-tip]:hover { color: var(--cyan); }
  .tip-label { display: inline-flex; align-items: center; gap: 6px; }
  .tip-q {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    font-family: var(--mono);
    font-size: 9.5px;
    font-weight: 700;
    color: var(--cyan);
    border: 1px solid rgba(56, 189, 248, 0.48);
    background: rgba(56, 189, 248, 0.09);
    border-radius: 3px;
    width: 15px;
    height: 15px;
    line-height: 1;
    flex-shrink: 0;
  }
  .ui-tooltip {
    position: fixed;
    z-index: 9999;
    max-width: 320px;
    background: #070c12;
    border: 1.5px solid var(--cyan);
    border-radius: 6px;
    padding: 10px 12px;
    box-shadow: 0 12px 28px rgba(0, 0, 0, 0.78);
    pointer-events: none;
    opacity: 0;
    transform: translateY(4px);
    transition: opacity 0.12s ease, transform 0.12s ease;
  }
  .ui-tooltip.visible { opacity: 1; transform: translateY(0); }
  .ui-tooltip-title {
    font-family: var(--mono);
    font-size: 11px;
    font-weight: 700;
    color: var(--cyan);
    letter-spacing: 0.04em;
    margin-bottom: 4px;
    text-transform: uppercase;
  }
  .ui-tooltip-body {
    font-family: var(--sans);
    font-size: 12px;
    line-height: 1.45;
    color: var(--text);
  }

  /* ==================== TOP BAR & NAV ==================== */
  .topbar {
    background: #0d131b;
    border-bottom: 1px solid var(--border);
    padding: 0 18px;
    min-height: 54px;
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: space-between;
    gap: 10px;
  }
  .brand {
    display: flex;
    align-items: center;
    gap: 10px;
    font-family: var(--mono);
    font-weight: 700;
    font-size: 13px;
    letter-spacing: 0.05em;
    color: var(--text);
    padding: 10px 0;
  }
  .brand-grid {
    width: 14px;
    height: 14px;
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 2px;
  }
  .brand-grid span { background: var(--cyan); display: block; }
  .tabs { display: flex; gap: 4px; overflow-x: auto; white-space: nowrap; }
  .tab-btn {
    background: transparent;
    color: var(--muted);
    border: none;
    border-bottom: 2.5px solid transparent;
    padding: 16px 13px 14px;
    font-family: var(--mono);
    font-size: 12px;
    font-weight: 600;
    letter-spacing: 0.04em;
    cursor: pointer;
    transition: color 0.15s, border-color 0.15s, background 0.15s;
  }
  .tab-btn:hover { color: var(--text); background: rgba(255,255,255,0.02); }
  .tab-btn.active {
    color: var(--cyan);
    border-bottom-color: var(--cyan);
    background: rgba(56, 189, 248, 0.06);
  }
  .top-pill {
    display: inline-flex;
    align-items: center;
    gap: 8px;
    padding: 5px 12px;
    border: 1px solid var(--border-hi);
    background: var(--panel);
    border-radius: 5px;
    font-family: var(--mono);
    font-size: 11.5px;
    color: var(--text);
    margin: 6px 0;
  }
  .led-dot {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    display: inline-block;
    background: var(--dim);
    flex-shrink: 0;
  }
  .led-green { background: var(--green); box-shadow: 0 0 6px rgba(16,185,129,0.65); }
  .led-amber { background: var(--amber); box-shadow: 0 0 6px rgba(245,158,11,0.65); }
  .led-red   { background: var(--red);   box-shadow: 0 0 8px rgba(239,68,68,0.75); }
  .led-cyan  { background: var(--cyan);  box-shadow: 0 0 6px rgba(56,189,248,0.65); }

  /* ==================== ALARM BANNER ==================== */
  .alarm-banner {
    display: none;
    background: rgba(127, 29, 29, 0.46);
    border-bottom: 1px solid var(--red);
    padding: 9px 18px;
    align-items: center;
    justify-content: space-between;
    flex-wrap: wrap;
    gap: 10px;
  }
  .alarm-banner.active { display: flex; }
  .alarm-title {
    display: flex;
    align-items: center;
    gap: 10px;
    font-family: var(--mono);
    font-size: 12px;
    font-weight: 700;
    color: #fecaca;
    letter-spacing: 0.03em;
  }

  /* ==================== MAIN CONTAINERS ==================== */
  .container {
    flex: 1;
    padding: 18px;
    max-width: 1440px;
    width: 100%;
    margin: 0 auto;
  }
  .view-pane { display: none; }
  .view-pane.active { display: block; }

  .panel {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 16px 18px;
    display: flex;
    flex-direction: column;
    gap: 12px;
  }
  .panel-hdr {
    display: flex;
    align-items: center;
    justify-content: space-between;
    flex-wrap: wrap;
    gap: 8px;
    padding-bottom: 10px;
    border-bottom: 1px solid var(--border);
    font-family: var(--mono);
    font-size: 11.5px;
    font-weight: 700;
    letter-spacing: 0.05em;
    color: var(--muted);
    text-transform: uppercase;
  }
  .panel-hdr-center { justify-content: center; color: var(--text); font-size: 12px; }

  .grid-2 { display: grid; grid-template-columns: 1fr 1fr; gap: 16px; }
  .grid-3-top { display: grid; grid-template-columns: repeat(3, 1fr); gap: 16px; }
  .alarms-grid { display: grid; grid-template-columns: 0.92fr 1.08fr; gap: 16px; }

  /* ==================== PAGE 1: CIRCULAR GAUGES ==================== */
  .hero-grid {
    display: grid;
    grid-template-columns: 1fr 220px 1fr;
    gap: 16px;
    align-items: stretch;
  }
  .gauge-card { align-items: center; justify-content: space-between; padding: 14px 18px 20px; }
  .gauge-card .panel-hdr { width: 100%; }
  .dial-wrap {
    width: 100%;
    max-width: 315px;
    aspect-ratio: 1 / 1;
    display: flex;
    align-items: center;
    justify-content: center;
    margin: 4px auto;
  }
  .dial-svg { width: 100%; height: 100%; overflow: visible; }
  .dial-track { fill: none; stroke: #1b2633; stroke-width: 13; stroke-linecap: butt; }
  .dial-arc {
    fill: none;
    stroke-width: 13;
    stroke-linecap: butt;
    transition: stroke-dashoffset 0.35s ease, stroke 0.25s ease;
  }
  .dial-outer-ring { fill: none; stroke: #263544; stroke-width: 1.5; }
  .dial-inner-ring { fill: none; stroke: #1c2836; stroke-width: 1; }

  .center-col { display: flex; flex-direction: column; gap: 16px; }
  .state-stack { display: flex; flex-direction: column; gap: 9px; }
  .state-pill {
    text-align: center;
    padding: 11px 8px;
    border-radius: 5px;
    border: 1px solid #1e2c3a;
    background: #0d141c;
    font-family: var(--mono);
    font-size: 11.5px;
    font-weight: 700;
    letter-spacing: 0.06em;
    color: var(--dim);
    transition: all 0.2s;
  }
  .state-pill.active-good { color: var(--green); border-color: var(--green); background: var(--green-bg); }
  .state-pill.active-elev { color: var(--amber); border-color: var(--amber); background: var(--amber-bg); }
  .state-pill.active-poor { color: #f97316; border-color: #f97316; background: rgba(249, 115, 22, 0.14); }
  .state-pill.active-crit { color: var(--red); border-color: var(--red); background: var(--red-bg); }

  .hw-pill-stack { display: flex; flex-direction: column; gap: 9px; }
  .hw-pill {
    display: flex;
    align-items: center;
    gap: 9px;
    padding: 10px 12px;
    border-radius: 5px;
    border: 1px solid #1e2c3a;
    background: #0d141c;
    font-family: var(--mono);
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 0.04em;
  }
  .hw-pill.ok   { border-color: rgba(16, 185, 129, 0.45); background: rgba(16, 185, 129, 0.08); color: var(--green); }
  .hw-pill.warn { border-color: rgba(245, 158, 11, 0.55); background: rgba(245, 158, 11, 0.10); color: var(--amber); }
  .hw-pill.err  { border-color: rgba(239, 68, 68, 0.60); background: rgba(239, 68, 68, 0.12); color: #fca5a5; }

  .sensor-strip {
    margin-top: 16px;
    display: grid;
    grid-template-columns: 1.25fr 1fr;
    gap: 16px;
  }
  .detail-strip-card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 16px 20px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    flex-wrap: wrap;
    gap: 12px;
    font-family: var(--mono);
    font-size: 12px;
  }
  .detail-item { display: flex; align-items: center; gap: 6px; color: var(--muted); }
  .detail-item strong { color: var(--text); font-weight: 700; }
  .detail-sep { width: 1px; height: 18px; background: var(--border); }

  .rh-card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 14px 20px;
    display: flex;
    flex-direction: column;
    gap: 10px;
    font-family: var(--mono);
    font-size: 12px;
  }
  .rh-bar-track { width: 100%; height: 11px; background: #192430; border-radius: 5px; overflow: hidden; }
  .rh-bar-fill {
    height: 100%;
    width: 58.2%;
    background: linear-gradient(90deg, #2563eb, #3b82f6);
    border-radius: 5px;
    transition: width 0.35s ease;
  }

  .mobile-quick-pad {
    display: none;
    margin-top: 14px;
    grid-template-columns: 1fr 1fr;
    gap: 10px;
  }

  /* ==================== PAGE 2: CLEAN LARGE GRAPHS ==================== */
  canvas.scope {
    width: 100%;
    height: 360px;
    display: block;
    background: #080c11;
    border: 1px solid var(--border);
    border-radius: 5px;
  }
  .summary-strip {
    margin-top: 16px;
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 15px 20px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    flex-wrap: wrap;
    gap: 12px;
    font-family: var(--mono);
    font-size: 12px;
  }

  /* ==================== PAGE 3: ALARMS & INDICATORS ==================== */
  .act-grid { display: grid; grid-template-columns: repeat(5, 1fr); gap: 10px; }
  .act-tile {
    background: var(--panel-alt);
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 16px 8px;
    text-align: center;
    font-family: var(--mono);
    font-size: 11.5px;
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 10px;
  }
  .act-tile .big-led { width: 18px; height: 18px; border-radius: 3px; background: #1e293b; border: 1px solid #334155; }
  .act-tile.active-green { border-color: var(--green); background: var(--green-bg); }
  .act-tile.active-green .big-led { background: var(--green); box-shadow: 0 0 10px var(--green); }
  .act-tile.active-amber { border-color: var(--amber); background: var(--amber-bg); }
  .act-tile.active-amber .big-led { background: var(--amber); box-shadow: 0 0 10px var(--amber); }
  .act-tile.active-red   { border-color: var(--red);   background: var(--red-bg); }
  .act-tile.active-red .big-led   { background: var(--red);   box-shadow: 0 0 10px var(--red); }

  /* ==================== PAGE 4: LOGS & EXPORT BAR ==================== */
  .export-bar {
    background: var(--panel-alt);
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 12px 15px;
    display: flex;
    flex-wrap: wrap;
    align-items: flex-end;
    justify-content: space-between;
    gap: 12px;
  }
  .export-controls { display: flex; flex-wrap: wrap; align-items: flex-end; gap: 12px; }
  .ctrl-select-group { display: flex; flex-direction: column; gap: 5px; }
  .ctrl-select-group label {
    font-family: var(--mono);
    font-size: 10.5px;
    font-weight: 700;
    color: var(--muted);
    letter-spacing: 0.04em;
  }
  .ctrl-select, .ctrl-input {
    background: #090e14;
    color: var(--text);
    border: 1px solid var(--border-hi);
    border-radius: 5px;
    font-family: var(--mono);
    font-size: 12px;
    padding: 8px 11px;
  }
  .ctrl-select { min-width: 192px; }
  .ctrl-select:focus, .ctrl-input:focus { outline: none; border-color: var(--cyan); }

  /* ==================== PAGE 5: SIMPLIFIED CONTROLS & CUSTOM INTERVAL ==================== */
  .ctrl-card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 20px 22px;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    gap: 16px;
    min-height: 225px;
  }
  .ctrl-title {
    font-family: var(--mono);
    font-size: 14px;
    font-weight: 700;
    letter-spacing: 0.04em;
    color: var(--text);
    display: flex;
    align-items: center;
    gap: 7px;
  }
  .ctrl-sub { font-size: 12.5px; color: var(--muted); margin-top: 4px; }
  .ctrl-foot {
    display: flex;
    align-items: center;
    justify-content: space-between;
    flex-wrap: wrap;
    gap: 8px;
    font-family: var(--mono);
    font-size: 11.5px;
    color: var(--muted);
    padding-top: 6px;
    border-top: 1px solid rgba(34, 48, 60, 0.55);
  }
  .ctrl-foot strong { color: var(--text); }
  .interval-row {
    display: grid;
    grid-template-columns: 120px 1fr auto;
    gap: 10px;
    align-items: end;
  }
  .preset-links {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    gap: 8px;
    font-family: var(--mono);
    font-size: 11px;
    color: var(--muted);
  }
  .preset-chip {
    background: transparent;
    border: 1px solid var(--border-hi);
    color: var(--cyan);
    border-radius: 4px;
    padding: 2px 8px;
    font-family: var(--mono);
    font-size: 10.5px;
    cursor: pointer;
  }
  .preset-chip:hover { background: var(--cyan-bg); border-color: var(--cyan); }
  .toggle-pair { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .readiness-strip {
    margin-top: 16px;
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 13px 20px;
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    gap: 12px;
    font-family: var(--mono);
    font-size: 11.5px;
  }
  .ready-badge {
    padding: 4px 11px;
    border-radius: 4px;
    border: 1px solid rgba(16, 185, 129, 0.5);
    background: rgba(16, 185, 129, 0.10);
    color: var(--green);
    font-weight: 700;
    font-size: 11px;
    letter-spacing: 0.04em;
  }
  .ready-badge.warn { border-color: rgba(245,158,11,0.55); background: rgba(245,158,11,0.12); color: var(--amber); }
  .ready-badge.err  { border-color: rgba(239,68,68,0.60); background: rgba(239,68,68,0.14); color: #fca5a5; }

  /* ==================== SHARED BUTTONS, BADGES & TABLES ==================== */
  .badge {
    font-family: var(--mono);
    font-size: 11px;
    font-weight: 700;
    padding: 3px 9px;
    border-radius: 4px;
    border: 1px solid var(--border-hi);
    letter-spacing: 0.04em;
    display: inline-block;
  }
  .badge-good { color: var(--green); border-color: var(--green); background: var(--green-bg); }
  .badge-elev { color: var(--amber); border-color: var(--amber); background: var(--amber-bg); }
  .badge-poor { color: var(--red);   border-color: var(--red);   background: var(--red-bg); }
  .badge-info { color: var(--cyan);  border-color: var(--cyan);  background: var(--cyan-bg); }

  .btn {
    background: #16202c;
    color: var(--text);
    border: 1px solid var(--border-hi);
    border-radius: 5px;
    padding: 11px 15px;
    font-family: var(--mono);
    font-size: 12px;
    font-weight: 700;
    letter-spacing: 0.04em;
    text-transform: uppercase;
    cursor: pointer;
    transition: background 0.15s, border-color 0.15s, color 0.15s;
    text-align: center;
  }
  .btn:hover { background: #1e2c3c; border-color: var(--cyan); color: var(--cyan); }
  .btn:active { transform: translateY(1px); }
  .btn-primary { border-color: var(--cyan); color: var(--cyan); background: rgba(56, 189, 248, 0.12); }
  .btn-danger  { border-color: var(--red);  color: #fca5a5;   background: rgba(239, 68, 68, 0.12); }
  .btn-warn    { border-color: var(--amber); color: var(--amber); background: rgba(245, 158, 11, 0.11); }
  .btn-bar {
    margin-top: 6px;
    display: flex;
    flex-wrap: wrap;
    gap: 10px;
    justify-content: space-between;
    align-items: center;
  }

  .data-wrap { overflow-x: auto; border: 1px solid var(--border); border-radius: 5px; background: var(--panel-alt); }
  .data-table {
    width: 100%;
    border-collapse: collapse;
    font-family: var(--mono);
    font-size: 12px;
    white-space: nowrap;
  }
  .data-table th {
    background: #141e29;
    color: var(--muted);
    text-align: left;
    padding: 10px 14px;
    border-bottom: 1px solid var(--border);
    font-weight: 700;
    font-size: 11px;
    letter-spacing: 0.04em;
  }
  .data-table td {
    padding: 10px 14px;
    border-bottom: 1px solid rgba(34, 48, 60, 0.55);
  }
  .data-table tr:last-child td { border-bottom: none; }
  .data-table tr:hover td { background: rgba(56, 189, 248, 0.04); }

  .sim-bar {
    background: #0d131b;
    border-top: 1px solid var(--border);
    padding: 8px 18px;
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
    font-family: var(--mono);
    font-size: 11px;
    color: var(--muted);
  }

  @media (max-width: 1080px) {
    .hero-grid { grid-template-columns: 1fr; }
    .center-col { flex-direction: row; }
    .center-col > .panel { flex: 1; }
    .sensor-strip, .grid-2, .alarms-grid, .grid-3-top { grid-template-columns: 1fr; }
  }
  @media (max-width: 680px) {
    .container { padding: 12px; }
    .topbar { padding: 6px 12px; }
    .tab-btn { padding: 10px 8px; font-size: 11px; }
    .center-col { flex-direction: column; }
    .dial-wrap { max-width: 245px; }
    .detail-sep { display: none; }
    .act-grid { grid-template-columns: repeat(2, 1fr); }
    .mobile-quick-pad { display: grid; }
    .interval-row { grid-template-columns: 1fr; }
    .ctrl-select { min-width: 100%; }
    .export-controls { width: 100%; }
    .ctrl-select-group { flex: 1; min-width: 140px; }
  }
</style>
</head>
<body>

<!-- Instant Floating Hover Info Card -->
<div id="uiTooltip" class="ui-tooltip" role="tooltip">
  <div id="uiTooltipTitle" class="ui-tooltip-title"></div>
  <div id="uiTooltipBody" class="ui-tooltip-body"></div>
</div>

<!-- ==================== TOP HEADER BAR ==================== -->
<header class="topbar">
  <div class="brand">
    <div class="brand-grid"><span></span><span></span><span></span><span></span></div>
    <span>AEROLAB // ENVIRONMENTAL MONITOR</span>
  </div>

  <nav class="tabs" role="tablist">
    <button class="tab-btn active" data-tab="pane-telemetry">[01 LIVE READINGS]</button>
    <button class="tab-btn" data-tab="pane-waveforms">[02 GRAPHS]</button>
    <button class="tab-btn" data-tab="pane-alarms">[03 ALARMS]</button>
    <button class="tab-btn" data-tab="pane-logger">[04 LOGS]</button>
    <button class="tab-btn" data-tab="pane-controls">[05 CONTROLS]</button>
  </nav>

  <div class="top-pill" data-tip-title="Connection & System Clock" data-tip="Shows whether you are connected live to the wireless monitor (192.168.4.1) along with the current hardware clock time.">
    <span id="hdrModeLed" class="led-dot led-cyan"></span>
    <span id="hdrApText">CONNECTED</span>
    <span style="color:var(--border-hi)">|</span>
    <strong id="hdrRtc" style="color:var(--text)">16:45:08</strong>
  </div>
</header>

<!-- ==================== DROP-DOWN EMERGENCY ALARM BANNER ==================== -->
<div id="alarmBanner" class="alarm-banner">
  <div class="alarm-title">
    <span class="led-dot led-red"></span>
    <span id="alarmBannerText">EMERGENCY ALARM ACTIVE — AIR QUALITY THRESHOLD EXCEEDED</span>
  </div>
  <div style="display:flex;gap:8px;">
    <button class="btn btn-warn" style="padding:6px 12px;font-size:11px;" onclick="sendCmd('MUTE')">[ MUTE BUZZER (60s) ]</button>
    <button class="btn" style="padding:6px 12px;font-size:11px;" onclick="resetAlarmLatch()">[ RESET ALARM ]</button>
  </div>
</div>

<!-- ==================== MAIN WORKSPACE ==================== -->
<main class="container">

  <!-- ================================================================== -->
  <!-- PAGE 01: LIVE READINGS (MQ-135 & DHT22 CIRCULAR GAUGES)            -->
  <!-- ================================================================== -->
  <section id="pane-telemetry" class="view-pane active">
    <div class="hero-grid">

      <!-- LEFT GAUGE: AIR QUALITY (MQ-135) -->
      <div class="panel gauge-card">
        <div class="panel-hdr panel-hdr-center">
          <span class="tip-label" data-tip-title="Air Quality Sensor (MQ-135)" data-tip="Measures indoor air cleanliness, smoke, alcohol vapor, and gases. Lower AQI (0-50, GOOD) means clean air; higher AQI (100+) means polluted air or detected fumes.">AIR QUALITY (MQ-135) <span class="tip-q">?</span></span>
        </div>
        <div class="dial-wrap">
          <svg class="dial-svg" viewBox="0 0 260 260" aria-label="Air Quality Gauge">
            <circle class="dial-outer-ring" cx="130" cy="130" r="118"/>
            <circle class="dial-inner-ring" cx="130" cy="130" r="95"/>
            <g id="ticksMq"></g>
            <circle class="dial-track" cx="130" cy="130" r="106"
                    stroke-dasharray="499.51 666.02"
                    transform="rotate(135 130 130)"/>
            <circle id="arcMq" class="dial-arc" cx="130" cy="130" r="106"
                    stroke="#10b981"
                    stroke-dasharray="499.51 666.02"
                    stroke-dashoffset="420"
                    transform="rotate(135 130 130)"/>

            <text id="valAqi" x="130" y="120" text-anchor="middle" fill="#e6edf3"
                  font-family="monospace" font-size="34" font-weight="800"
                  data-tip-title="Air Quality Index (AQI)" data-tip="0-50 = GOOD (Clean Air), 51-100 = ELEVATED (Yellow Light), 101-150 = POOR (Red Light + Slow Beep), 151+ = CRITICAL (Continuous Alarm).">AQI 032</text>

            <rect id="dialBadgeBox" x="92" y="132" width="76" height="25" rx="4"
                  fill="rgba(16,185,129,0.14)" stroke="#10b981" stroke-width="1.2"/>
            <text id="valLevelBadge" x="130" y="149" text-anchor="middle" fill="#10b981"
                  font-family="monospace" font-size="11.5" font-weight="700">GOOD</text>

            <text id="valDialMqSub" x="130" y="177" text-anchor="middle" fill="#8b9bb0"
                  font-family="monospace" font-size="10.5"
                  data-tip-title="Live Sensor vs Saved Baseline" data-tip="Compares the live voltage from the gas sensor against your saved clean-air baseline voltage. When gas or smoke enters, Sensor voltage rises above Baseline.">Sensor: 0.75 V | Baseline: 0.74 V</text>
          </svg>
        </div>
      </div>

      <!-- CENTER COLUMN: AIR STATUS & CONNECTION HEALTH -->
      <div class="center-col">
        <div class="panel" style="flex:1;justify-content:center;">
          <div class="panel-hdr panel-hdr-center">
            <span class="tip-label" data-tip-title="Room Air Safety Level" data-tip="Traffic-light summary of room air quality: GOOD (safe), ELEVATED (mild fumes), POOR (strong fumes - warning beep), CRITICAL (heavy gas/smoke - continuous alarm).">AIR STATUS <span class="tip-q">?</span></span>
          </div>
          <div class="state-stack">
            <div id="stGood" class="state-pill active-good">GOOD</div>
            <div id="stElev" class="state-pill">ELEVATED</div>
            <div id="stPoor" class="state-pill">POOR</div>
            <div id="stCrit" class="state-pill">CRITICAL</div>
          </div>
        </div>

        <div class="panel" style="justify-content:center;">
          <div class="hw-pill-stack">
            <div id="pillUart" class="hw-pill ok" data-tip-title="Serial Connection" data-tip="Live 1-second data connection between Microcontroller #1 (Sensors) and Microcontroller #2 (Display & Wi-Fi).">
              <span id="dotUart" class="led-dot led-green"></span>
              <span id="txtUartPill">SERIAL LINK: OK</span>
            </div>
            <div id="pillSpi" class="hw-pill ok" data-tip-title="Summary Data Sync" data-tip="High-speed connection that transfers saved summary readings for logging and Excel export.">
              <span id="dotSpi" class="led-dot led-green"></span>
              <span id="txtSpiPill">DATA SYNC: OK</span>
            </div>
            <div id="pillSd" class="hw-pill ok" data-tip-title="SD Memory Card" data-tip="Shows READY when the removable memory card is inserted and saving logs, or NO CARD (yellow) if the card slot is empty.">
              <span id="dotSd" class="led-dot led-green"></span>
              <span id="txtSdPill">SD CARD: READY</span>
            </div>
          </div>
        </div>
      </div>

      <!-- RIGHT GAUGE: TEMPERATURE (DHT22) -->
      <div class="panel gauge-card">
        <div class="panel-hdr panel-hdr-center">
          <span class="tip-label" data-tip-title="Temperature Sensor (DHT22)" data-tip="Measures room or enclosure air temperature in degrees Celsius.">TEMPERATURE (DHT22) <span class="tip-q">?</span></span>
        </div>
        <div class="dial-wrap">
          <svg class="dial-svg" viewBox="0 0 260 260" aria-label="Temperature Gauge">
            <circle class="dial-outer-ring" cx="130" cy="130" r="118"/>
            <circle class="dial-inner-ring" cx="130" cy="130" r="95"/>
            <g id="ticksTemp"></g>
            <circle class="dial-track" cx="130" cy="130" r="106"
                    stroke-dasharray="499.51 666.02"
                    transform="rotate(135 130 130)"/>
            <circle id="arcTemp" class="dial-arc" cx="130" cy="130" r="106"
                    stroke="#f59e0b"
                    stroke-dasharray="499.51 666.02"
                    stroke-dashoffset="235"
                    transform="rotate(135 130 130)"/>

            <g id="tempLimitMarker" transform="rotate(307.8 130 130)">
              <line x1="226" y1="130" x2="250" y2="130" stroke="#cbd5e1" stroke-width="2.2"/>
            </g>
            <text x="216" y="42" text-anchor="middle" fill="#cbd5e1"
                  font-family="monospace" font-size="11" font-weight="600"
                  data-tip-title="32.0 C High-Temperature Limit" data-tip="Whenever temperature goes above 32.0 C, the High-Temperature indicator light turns ON automatically.">32.0&deg;C</text>

            <text id="valTemp" x="130" y="132" text-anchor="middle" fill="#e6edf3"
                  font-family="monospace" font-size="36" font-weight="800">26.5 &deg;C</text>
            <text id="valTempLimTxt" x="130" y="158" text-anchor="middle" fill="#8b9bb0"
                  font-family="monospace" font-size="11">Alert Limit: 32.0 &deg;C</text>
          </svg>
        </div>
      </div>
    </div>

    <!-- BOTTOM SENSOR DETAIL ROW -->
    <div class="sensor-strip">
      <div class="detail-strip-card">
        <div class="detail-item" data-tip-title="Gas Sensor Live Voltage" data-tip="Current electrical signal from the MQ-135 gas sensor (0.00 V to 5.00 V). Rises when smoke, alcohol, or gases are present.">
          GAS SENSOR VOLTAGE: <strong id="valMqVolts">0.75 V</strong> <span class="tip-q">?</span>
        </div>
        <span class="detail-sep"></span>
        <div class="detail-item" data-tip-title="Clean-Air Baseline Voltage" data-tip="Normal clean-air reference voltage saved during calibration. Used to tell clean air apart from gas spikes.">
          CLEAN-AIR BASELINE: <strong id="valR0Volts">0.74 V</strong> <span class="tip-q">?</span>
        </div>
        <span class="detail-sep"></span>
        <div class="detail-item" data-tip-title="Sensor Internal Heater" data-tip="Shows WARMING UP for the first 30 seconds after power-on (pausing alarms while the sensor stabilizes), then turns green READY.">
          SENSOR HEATER: <strong id="valHeaterTxt" style="color:var(--green)">READY</strong>
        </div>
      </div>

      <div class="rh-card">
        <div style="display:flex;justify-content:space-between;align-items:center;">
          <span class="tip-label" style="color:var(--muted);" data-tip-title="Relative Humidity (%)" data-tip="Percentage of water moisture in the air measured by the DHT22 sensor (0% = dry, 100% = full moisture). Typical indoor comfort is 45% to 75%.">
            HUMIDITY (DHT22): <strong id="valRh" style="color:var(--text);">58.2 %</strong> <span class="tip-q">?</span>
          </span>
          <span id="valTempLedTag" style="font-size:11px;color:var(--muted);" data-tip-title="High-Temperature Indicator Light" data-tip="Turns ON automatically whenever temperature rises above 32.0 C.">HIGH-TEMP LED: OFF</span>
        </div>
        <div class="rh-bar-track">
          <div id="rhBarFill" class="rh-bar-fill"></div>
        </div>
      </div>
    </div>

    <!-- MOBILE QUICK BUTTONS (SHOWN ON PHONES <= 680px) -->
    <div class="mobile-quick-pad">
      <button class="btn btn-primary" onclick="sendCmd('CAL')">[ CALIBRATE ]</button>
      <button class="btn" id="mobSpiBtn" onclick="quickIntervalPreset(5, 'sec')">[ 5s FAST DEMO ]</button>
      <button class="btn btn-warn" onclick="sendCmd('MUTE')">[ MUTE BUZZER ]</button>
      <button class="btn btn-primary" onclick="exportLogsXlsx()">[ EXPORT EXCEL ]</button>
    </div>
  </section>

  <!-- ================================================================== -->
  <!-- PAGE 02: CLEAN LIVE GRAPHS (NO RAW HEX OR CODE TABLES)             -->
  <!-- ================================================================== -->
  <section id="pane-waveforms" class="view-pane">
    <div class="grid-2">
      <div class="panel">
        <div class="panel-hdr">
          <span class="tip-label" data-tip-title="Gas Sensor 60-Second Graph" data-tip="Live moving graph of the MQ-135 gas sensor voltage over the past 60 seconds compared against your Clean-Air Baseline and warning lines.">GAS SENSOR VOLTAGE TREND (LAST 60 SECONDS) <span class="tip-q">?</span></span>
          <span id="ch1Readout" style="color:var(--cyan)">Current: 0.75 V | Baseline: 0.74 V</span>
        </div>
        <canvas id="canvasMq" class="scope" width="680" height="360"></canvas>
      </div>

      <div class="panel">
        <div class="panel-hdr">
          <span class="tip-label" data-tip-title="Temperature & Humidity 60-Second Graph" data-tip="Live moving graph of Temperature (amber line) and Humidity (blue line) over the past 60 seconds, with the red dashed 32.0 C limit line.">TEMPERATURE &amp; HUMIDITY TREND (LAST 60 SECONDS) <span class="tip-q">?</span></span>
          <span id="ch2Readout" style="color:var(--green)">26.5 &deg;C | 58.2 %</span>
        </div>
        <canvas id="canvasEnv" class="scope" width="680" height="360"></canvas>
      </div>
    </div>

    <div class="summary-strip">
      <div class="tip-label" style="color:var(--cyan);font-weight:700;" data-tip-title="Latest Saved Summary Reading" data-tip="Shows the most recent summary reading transferred and saved into your log history according to your chosen logging interval.">
        <span id="latestSumTitle">LATEST SAVED SUMMARY (#12)</span> <span class="tip-q">?</span>
      </div>
      <div id="latestSumBody" style="color:var(--text);font-weight:600;">
        Air Quality: 32 (GOOD) &nbsp;|&nbsp; Gas Sensor: 0.75 V &nbsp;|&nbsp; Temperature: 26.5 &deg;C &nbsp;|&nbsp; Humidity: 58.2 %
      </div>
      <span id="latestSumBadge" class="badge badge-good">DATA TRANSFER: OK</span>
    </div>
  </section>

  <!-- ================================================================== -->
  <!-- PAGE 03: ALARMS, PLAIN-ENGLISH HEALTH CHECKLIST & BUZZER           -->
  <!-- ================================================================== -->
  <section id="pane-alarms" class="view-pane">
    <div class="alarms-grid">
      <div class="panel">
        <div class="panel-hdr">
          <span class="tip-label" data-tip-title="Automatic Hardware Self-Check" data-tip="Continuously checks every sensor, clock, memory card, and connection wire so you can spot any loose wire or missing SD card immediately.">SYSTEM HEALTH CHECKLIST <span class="tip-q">?</span></span>
          <span id="healthSummaryTag" style="color:var(--green)">ALL CHECKS PASSED</span>
        </div>
        <div class="data-wrap">
          <table class="data-table">
            <thead>
              <tr>
                <th>COMPONENT / SELF-CHECK</th>
                <th>CURRENT STATUS</th>
              </tr>
            </thead>
            <tbody id="bitmaskBody"></tbody>
          </table>
        </div>
      </div>

      <div style="display:flex;flex-direction:column;gap:16px;">
        <div class="panel">
          <div class="panel-hdr">
            <span class="tip-label" data-tip-title="Physical Lights & Buzzer" data-tip="Mirrors the exact live state of the 4 indicator lights and the buzzer on your enclosure.">INDICATOR LIGHTS &amp; BUZZER <span class="tip-q">?</span></span>
            <span id="muteStateTag" style="color:var(--muted)">BUZZER READY</span>
          </div>
          <div class="act-grid">
            <div id="tileGreen" class="act-tile active-green" data-tip-title="Green Indicator Light" data-tip="ON when air quality is GOOD and the SD memory card is ready.">
              <span class="big-led"></span><strong>GREEN LED</strong><span style="color:var(--green)">ON</span>
            </div>
            <div id="tileYellow" class="act-tile" data-tip-title="Yellow Indicator Light" data-tip="ON when air quality is ELEVATED, or blinks/lights up if the SD memory card is removed.">
              <span class="big-led"></span><strong>YELLOW LED</strong><span style="color:var(--muted)">OFF</span>
            </div>
            <div id="tileRed" class="act-tile" data-tip-title="Red Indicator Light" data-tip="ON during POOR or CRITICAL air quality, or when the physical manual emergency button is pressed.">
              <span class="big-led"></span><strong>RED LED</strong><span style="color:var(--muted)">OFF</span>
            </div>
            <div id="tileTemp" class="act-tile" data-tip-title="High-Temperature Light" data-tip="Turns ON automatically whenever temperature rises above 32.0 C.">
              <span class="big-led"></span><strong>HIGH-TEMP LED</strong><span style="color:var(--muted)">OFF</span>
            </div>
            <div id="tileBuzzer" class="act-tile" data-tip-title="Alarm Buzzer" data-tip="Beeps slowly during POOR air, beeps rapidly during CRITICAL air or Manual Emergency Alert, and stays silent when Muted.">
              <span class="big-led"></span><strong>BUZZER</strong><span style="color:var(--muted)">OFF</span>
            </div>
          </div>
        </div>

        <div class="panel" style="flex:1;">
          <div class="panel-hdr">
            <span class="tip-label" data-tip-title="Recent System Activity" data-tip="Plain-English timeline recording every alarm, button press, calibration, SD card check, and Excel export.">RECENT ALARM &amp; SYSTEM EVENTS <span class="tip-q">?</span></span>
            <button class="btn" style="padding:4px 10px;font-size:10.5px;" onclick="clearEvents()">[CLEAR]</button>
          </div>
          <div class="data-wrap" style="max-height:310px;overflow-y:auto;">
            <table class="data-table">
              <thead><tr><th>TIME</th><th>LEVEL</th><th>WHAT HAPPENED</th></tr></thead>
              <tbody id="eventLogBody"></tbody>
            </table>
          </div>
        </div>
      </div>
    </div>
  </section>

  <!-- ================================================================== -->
  <!-- PAGE 04: CLEAN LOGS + TIME COMPACTING + COLORFUL EXCEL EXPORT      -->
  <!-- ================================================================== -->
  <section id="pane-logger" class="view-pane">
    <div class="grid-3-top" style="margin-bottom:16px;">
      <div class="panel" style="padding:14px 18px;gap:6px;">
        <div class="mono" style="font-size:11px;color:var(--muted);">
          <span class="tip-label" data-tip-title="SD Memory Card Status" data-tip="Shows whether your removable SD card is inserted and how many summary readings are currently recorded in the session.">SD MEMORY CARD <span class="tip-q">?</span></span>
        </div>
        <div id="kpiSd" class="mono" style="font-size:15px;font-weight:700;color:var(--green);">READY (0 READINGS SAVED)</div>
      </div>

      <div class="panel" style="padding:14px 18px;gap:6px;">
        <div class="mono" style="font-size:11px;color:var(--muted);">
          <span class="tip-label" data-tip-title="Air Quality Summary" data-tip="AVERAGE is the mean Air Quality score across the selected rows below; HIGHEST is the worst gas spike recorded.">AIR QUALITY SUMMARY <span class="tip-q">?</span></span>
        </div>
        <div id="kpiAqiStats" class="mono" style="font-size:15px;font-weight:700;">AVERAGE: 032 &nbsp;|&nbsp; HIGHEST: 032</div>
      </div>

      <div class="panel" style="padding:14px 18px;gap:6px;">
        <div class="mono" style="font-size:11px;color:var(--muted);">
          <span class="tip-label" data-tip-title="Temperature & Humidity Average" data-tip="Average room temperature and average relative humidity across the readings currently shown in the table below.">TEMP &amp; HUMIDITY AVERAGE <span class="tip-q">?</span></span>
        </div>
        <div id="kpiEnvStats" class="mono" style="font-size:15px;font-weight:700;">26.5 &deg;C &nbsp;|&nbsp; 58.2 % HUMIDITY</div>
      </div>
    </div>

    <div class="panel">
      <div class="panel-hdr">
        <span class="tip-label" data-tip-title="Recorded Sensor Readings" data-tip="Easy-to-read history of your logged readings. Move your cursor over any column title [?] below to see a plain-English explanation.">RECORDED SENSOR READINGS (HOVER CURSOR OVER ANY COLUMN NAME FOR INFO) <span class="tip-q">?</span></span>
        <span id="logCountBadge" class="mono" style="color:var(--cyan);font-size:11px;">SHOWING 0 READINGS</span>
      </div>

      <div class="export-bar">
        <div class="export-controls">
          <div class="ctrl-select-group">
            <label data-tip-title="Time Range to Include" data-tip="Filter which time window of readings to view and include inside your exported Excel report.">1. TIME RANGE <span class="tip-q">?</span></label>
            <select id="logTimeRange" class="ctrl-select" onchange="renderLogTable()">
              <option value="0">All Recorded Readings</option>
              <option value="300">Last 5 Minutes</option>
              <option value="900">Last 15 Minutes</option>
              <option value="1800">Last 30 Minutes</option>
              <option value="3600">Last 1 Hour</option>
              <option value="10800">Last 3 Hours</option>
              <option value="86400">Last 24 Hours</option>
            </select>
          </div>

          <div class="ctrl-select-group">
            <label data-tip-title="Compact Readings Together by Time" data-tip="Combines multiple readings from the same time block into one clean averaged row inside a single Excel file (works seamlessly even if you changed logging speeds or clicked Record Reading Now).">2. COMPACT READINGS BY <span class="tip-q">?</span></label>
            <select id="logCompactSec" class="ctrl-select" onchange="renderLogTable()">
              <option value="0">Every Reading (No Compact)</option>
              <option value="60">1 Minute per Row</option>
              <option value="300">5 Minutes per Row</option>
              <option value="900">15 Minutes per Row</option>
              <option value="1800">30 Minutes per Row</option>
              <option value="3600">1 Hour per Row</option>
            </select>
          </div>

          <div class="ctrl-select-group">
            <label data-tip-title="Filter by Air Status" data-tip="View all readings, only clean GOOD readings, or only warning/alarm readings.">3. AIR STATUS FILTER <span class="tip-q">?</span></label>
            <select id="logFilterSel" class="ctrl-select" style="min-width:168px;" onchange="renderLogTable()">
              <option value="ALL">All Statuses</option>
              <option value="GOOD">GOOD Only</option>
              <option value="WARN">Warnings &amp; Alarms</option>
            </select>
          </div>
        </div>

        <button id="btnExportXlsx" class="btn btn-primary" style="padding:12px 20px;" onclick="exportLogsXlsx()"
                data-tip-title="Download Colorful Excel Report with Graphs" data-tip="Downloads ONE formatted Microsoft Excel (.xlsx) file containing color-coded summary cards, your readings table, formula averages, and 3 built-in Excel graphs.">
          [ EXPORT LOGS &amp; GRAPHS (.XLSX) ]
        </button>
      </div>

      <div class="data-wrap" style="max-height:365px;overflow-y:auto;">
        <table class="data-table">
          <thead>
            <tr>
              <th data-tip-title="Reading Number (#)" data-tip="Order of the recorded reading (from oldest #001 to newest). When compacting by time, shows how many readings were averaged together (for example, '5 avg')."># <span class="tip-q">?</span></th>
              <th data-tip-title="Date & Time" data-tip="Exact calendar date and clock time when this reading (or compacted time window) was recorded.">DATE &amp; TIME <span class="tip-q">?</span></th>
              <th data-tip-title="Air Quality (AQI)" data-tip="Easy 0-500 cleanliness score from the MQ-135 gas sensor. 0-50 = Clean (GOOD), 51-100 = Elevated, 101+ = Poor/Polluted air.">AIR QUALITY (AQI) <span class="tip-q">?</span></th>
              <th data-tip-title="Gas Sensor Voltage (V)" data-tip="Voltage signal from the MQ-135 gas sensor in Volts (0.00 V to 5.00 V). Rises when alcohol vapor, smoke, or fumes are detected.">GAS SENSOR (V) <span class="tip-q">?</span></th>
              <th data-tip-title="Temperature (Celsius)" data-tip="Air temperature measured by the DHT22 sensor. Readings above 32.0 C turn on the High-Temp LED.">TEMPERATURE (&deg;C) <span class="tip-q">?</span></th>
              <th data-tip-title="Relative Humidity (%)" data-tip="Percentage of moisture in the air from 0% to 100% measured by the DHT22 sensor.">HUMIDITY (%) <span class="tip-q">?</span></th>
              <th data-tip-title="Air Safety Status" data-tip="Safety rating for that reading: GOOD (green), ELEVATED (yellow warning), POOR (red + slow beep), or CRITICAL (continuous alarm).">AIR STATUS <span class="tip-q">?</span></th>
            </tr>
          </thead>
          <tbody id="logTableBody"></tbody>
        </table>
      </div>

      <div class="btn-bar">
        <div style="display:flex;flex-wrap:wrap;gap:10px;">
          <button class="btn" onclick="sendCmd('SYNC')" data-tip-title="Save a New Reading Right Now" data-tip="Immediately saves the current sensor readings as a new log row without waiting for the scheduled timer.">[ RECORD READING NOW ]</button>
          <button class="btn" onclick="sendCmd('SDCHK')" data-tip-title="Check SD Memory Card" data-tip="Checks and mounts the SD memory card after you insert or re-seat it.">[ CHECK SD CARD ]</button>
        </div>
        <button class="btn btn-danger" onclick="clearMirrorLogs()" data-tip-title="Clear Log Table" data-tip="Clears previous test rows from the wireless log list so you can start a fresh test session.">[ CLEAR LOG HISTORY ]</button>
      </div>
    </div>
  </section>

  <!-- ================================================================== -->
  <!-- PAGE 05: CONTROLS (WITH CUSTOM SECONDS / MINUTES / HOURS INPUT)    -->
  <!-- ================================================================== -->
  <section id="pane-controls" class="view-pane">
    <div class="grid-2">

      <!-- CARD 1: CALIBRATE CLEAN AIR -->
      <div class="ctrl-card">
        <div>
          <div class="ctrl-title" data-tip-title="Calibrate Clean-Air Baseline" data-tip="Saves the current room air reading as normal clean air so room temperature or humidity differences never cause false alarms.">
            CALIBRATE CLEAN AIR <span class="tip-q">?</span>
          </div>
          <div class="ctrl-sub">Save current clean room air as the normal reference level</div>
        </div>
        <button class="btn btn-primary" onclick="sendCmd('CAL')">[ CALIBRATE CLEAN AIR NOW ]</button>
        <div class="ctrl-foot">
          <span>Saved baseline: <strong id="ctrlR0Val">0.74 V</strong></span>
          <span id="ctrlR0Status" class="badge badge-good">STATUS: CALIBRATED</span>
        </div>
      </div>

      <!-- CARD 2: SYNC SYSTEM CLOCK -->
      <div class="ctrl-card">
        <div>
          <div class="ctrl-title" data-tip-title="Sync Hardware Clock" data-tip="Copies the exact date and time from your phone or laptop into the monitor's clock module so every logged row and Excel graph has accurate timestamps.">
            SYNC SYSTEM CLOCK <span class="tip-q">?</span>
          </div>
          <div class="ctrl-sub">Match hardware clock to this phone or laptop's date and time</div>
        </div>
        <button class="btn" onclick="syncBrowserTime()">[ SYNC DATE &amp; TIME NOW ]</button>
        <div class="ctrl-foot">
          <span>System Clock: <strong id="ctrlRtcTime">16:45:08</strong></span>
          <span>Date: <strong id="ctrlRtcDate">2026-12-14</strong></span>
        </div>
      </div>

      <!-- CARD 3: CUSTOM LOGGING & UPDATE INTERVAL (SECONDS / MINUTES / HOURS) -->
      <div class="ctrl-card">
        <div>
          <div class="ctrl-title" data-tip-title="Custom Logging & Update Interval" data-tip="Enter any number and choose Seconds, Minutes, or Hours to control how often summary readings are saved to the log table and SD card. (Minimum 2 Seconds.)">
            LOGGING &amp; UPDATE INTERVAL <span class="tip-q">?</span>
          </div>
          <div class="ctrl-sub">Enter a custom time for how often summary readings are saved</div>
        </div>

        <div class="interval-row">
          <div class="ctrl-select-group">
            <label>TIME VALUE</label>
            <input id="inpIntervalVal" type="number" class="ctrl-input" min="1" max="999" value="1">
          </div>
          <div class="ctrl-select-group">
            <label>TIME UNIT (SEC / MIN / HR)</label>
            <select id="selIntervalUnit" class="ctrl-select" style="min-width:130px;">
              <option value="sec">Seconds</option>
              <option value="min" selected>Minutes</option>
              <option value="hr">Hours</option>
            </select>
          </div>
          <button class="btn btn-primary" style="height:37px;padding:0 16px;" onclick="applyCustomInterval()">[ APPLY INTERVAL ]</button>
        </div>

        <div class="preset-links">
          <span>Quick presets:</span>
          <button type="button" class="preset-chip" onclick="quickIntervalPreset(5,'sec')">5 Seconds (Demo)</button>
          <button type="button" class="preset-chip" onclick="quickIntervalPreset(1,'min')">1 Minute</button>
          <button type="button" class="preset-chip" onclick="quickIntervalPreset(5,'min')">5 Minutes</button>
          <button type="button" class="preset-chip" onclick="quickIntervalPreset(1,'hr')">1 Hour</button>
        </div>

        <div class="ctrl-foot">
          <span>Current active interval: <strong id="ctrlSpiRateTxt" style="color:var(--cyan)">Every 1 Minute</strong></span>
        </div>
      </div>

      <!-- CARD 4: BUZZER & ALARM CONTROL -->
      <div class="ctrl-card">
        <div>
          <div class="ctrl-title" data-tip-title="Buzzer & Alarm Control" data-tip="MUTE BUZZER silences the audible alarm for 60 seconds while you talk. RESET ALARM clears the red emergency banner after testing the manual alert button.">
            BUZZER &amp; ALARM CONTROL <span class="tip-q">?</span>
          </div>
          <div class="ctrl-sub">Silence the buzzer during testing or clear an active alert</div>
        </div>
        <div class="toggle-pair">
          <button class="btn btn-warn" onclick="sendCmd('MUTE')">[ MUTE BUZZER (60s) ]</button>
          <button class="btn" onclick="resetAlarmLatch()">[ RESET ALARM ]</button>
        </div>
        <div class="ctrl-foot">
          <span>Buzzer: <strong id="ctrlBuzStat" style="color:var(--green)">Ready</strong></span>
          <span>Alarm Status: <strong id="ctrlLatchStat" style="color:var(--green)">Clear</strong></span>
        </div>
      </div>

    </div>

    <div class="readiness-strip">
      <span style="color:var(--muted);font-weight:700;margin-right:4px;">SYSTEM READINESS CHECK:</span>
      <span id="rdyUart" class="ready-badge">SERIAL CONNECTION: OK</span>
      <span id="rdySpi"  class="ready-badge">DATA TRANSFER: OK</span>
      <span id="rdySd"   class="ready-badge">SD MEMORY CARD: READY</span>
      <span id="rdyMq"   class="ready-badge">SENSOR HEATER: READY</span>
    </div>
  </section>

</main>

<!-- ==================== FOOTER BAR ==================== -->
<footer class="sim-bar">
  <div>
    CONNECTION: <strong id="ftrSource" style="color:var(--cyan)">CONNECTING TO 192.168.4.1...</strong>
    &nbsp;|&nbsp; HOVER CURSOR OVER ANY <span class="tip-q">?</span> LABEL FOR PLAIN-ENGLISH HELP
  </div>
  <div id="simControls" style="display:flex;flex-wrap:wrap;align-items:center;gap:6px;">
    <span>OFFLINE DEMO TOOLS:</span>
    <button class="btn" style="padding:3px 8px;font-size:10px;" onclick="simInjectGas()">[TEST GAS SPIKE]</button>
    <button class="btn btn-danger" style="padding:3px 8px;font-size:10px;" onclick="simInjectManualAlert()">[TEST EMERGENCY BUTTON]</button>
    <button class="btn btn-warn" style="padding:3px 8px;font-size:10px;" onclick="simToggleSdCard()">[TOGGLE SD CARD]</button>
  </div>
</footer>

<script>
// ============================================================================
//  AEROLAB PLAIN-ENGLISH WEB DASHBOARD & COLORFUL EXCEL (.XLSX) ENGINE
//  Zero external dependencies — runs 100% offline over ESP32 SoftAP Wi-Fi.
// ============================================================================

const ARC_LEN = 499.51;

const HEALTH_CHECKS = [
  { bit: 0, mask: 0x01, name: "Sensor Heater Warm-Up",             tip: "Pauses gas alarms for the first 30 seconds after power-on while the MQ-135 internal heater stabilizes.", okTxt: "READY",     hiTxt: "WARMING UP",    hiClass: "badge-info" },
  { bit: 1, mask: 0x02, name: "MQ-135 Gas Sensor",                 tip: "Checks that the MQ-135 analog signal is in a healthy operating voltage range (not unplugged or shorted).", okTxt: "OK",        hiTxt: "SENSOR FAULT",  hiClass: "badge-poor" },
  { bit: 2, mask: 0x04, name: "SD Memory Card",                    tip: "Checks if the removable SD memory card is inserted and ready to record logs.",                             okTxt: "READY",     hiTxt: "NO CARD",       hiClass: "badge-elev" },
  { bit: 3, mask: 0x08, name: "Real-Time Clock",                   tip: "Checks communication with the battery-backed clock module that timestamps your readings.",                 okTxt: "OK",        hiTxt: "CLOCK FAULT",   hiClass: "badge-poor" },
  { bit: 4, mask: 0x10, name: "DHT22 Temp & Humidity Sensor",      tip: "Checks that live temperature and humidity readings are arriving smoothly.",                                okTxt: "OK",        hiTxt: "SENSOR FAULT",  hiClass: "badge-poor" },
  { bit: 5, mask: 0x20, name: "Clean-Air Baseline",                tip: "Confirms a clean-air reference voltage has been calibrated and saved in permanent memory.",                okTxt: "DEFAULT",   hiTxt: "SAVED",         hiClass: "badge-good" },
  { bit: 6, mask: 0x40, name: "High Temperature Check (> 32.0 C)", tip: "Monitors for temperatures above 32.0 C and automatically turns on the High-Temp LED if exceeded.",         okTxt: "NORMAL",    hiTxt: "HIGH TEMP",     hiClass: "badge-poor" },
  { bit: 7, mask: 0x80, name: "ESP32 Serial Connection",           tip: "Monitors the live serial connection wire between Microcontroller #1 and Microcontroller #2.",             okTxt: "CONNECTED", hiTxt: "DISCONNECTED",  hiClass: "badge-poor" }
];

const state = {
  liveHw: false,
  unixTs: Math.floor(Date.now() / 1000),
  aqi: 32,
  mqMv: 752,
  r0Mv: 740,
  tempC: 26.5,
  rhPct: 58.2,
  level: 0,
  sdState: 2,
  flags: 0x20,
  intervalSec: 60,
  muted: false,
  manualAlertActive: false,
  spiSeq: 12,
  spiCrcErrors: 0,
  extTrips: 0,
  tempLimit: 32.0,
  elevRatio: 1.20,
  poorRatio: 1.50,
  critRatio: 2.00,
  historyMq: [],
  historyTemp: [],
  historyRh: [],
  logs: [],
  events: []
};

function safeNum(v, fallback = 0) {
  const n = Number(v);
  return Number.isFinite(n) ? n : fallback;
}

function formatIntervalText(sec) {
  const s = Math.max(2, Math.round(safeNum(sec, 60)));
  if (s % 3600 === 0) {
    const h = s / 3600;
    return h === 1 ? "Every 1 Hour" : `Every ${h} Hours`;
  }
  if (s % 60 === 0) {
    const m = s / 60;
    return m === 1 ? "Every 1 Minute" : `Every ${m} Minutes`;
  }
  return `Every ${s} Seconds`;
}

// ==================== INSTANT FLOATING HOVER TOOLTIP ====================
(function initTooltips() {
  const tipEl   = document.getElementById("uiTooltip");
  const titleEl = document.getElementById("uiTooltipTitle");
  const bodyEl  = document.getElementById("uiTooltipBody");

  function positionTip(cx, cy) {
    const pad = 14;
    const rect = tipEl.getBoundingClientRect();
    let x = cx + pad;
    let y = cy + pad;
    if (x + rect.width > window.innerWidth - 10) x = Math.max(10, cx - rect.width - pad);
    if (y + rect.height > window.innerHeight - 10) y = Math.max(10, cy - rect.height - pad);
    tipEl.style.left = x + "px";
    tipEl.style.top  = y + "px";
  }

  document.addEventListener("mouseover", e => {
    const target = e.target.closest("[data-tip]");
    if (!target) return;
    titleEl.textContent = target.getAttribute("data-tip-title") || "INFO";
    bodyEl.textContent  = target.getAttribute("data-tip") || "";
    tipEl.classList.add("visible");
    positionTip(e.clientX, e.clientY);
  });

  document.addEventListener("mousemove", e => {
    if (tipEl.classList.contains("visible")) positionTip(e.clientX, e.clientY);
  });

  document.addEventListener("mouseout", e => {
    const target = e.target.closest("[data-tip]");
    if (!target) return;
    if (!e.relatedTarget || !target.contains(e.relatedTarget)) {
      tipEl.classList.remove("visible");
    }
  });
})();

function buildDialTicks(groupId) {
  const g = document.getElementById(groupId);
  if (!g) return;
  let out = "";
  const total = 48;
  for (let i = 0; i <= total; i++) {
    const deg = 135 + (270 * i) / total;
    const isMaj = (i % 6 === 0);
    const r1 = isMaj ? 84 : 88;
    const r2 = 95;
    const col = isMaj ? "#51657a" : "#2b3b4c";
    const sw = isMaj ? 1.6 : 1;
    out += `<line x1="${130 + r1}" y1="130" x2="${130 + r2}" y2="130" stroke="${col}" stroke-width="${sw}" transform="rotate(${deg} 130 130)"/>`;
  }
  g.innerHTML = out;
}
buildDialTicks("ticksMq");
buildDialTicks("ticksTemp");

function setDialArc(id, fraction, strokeColor) {
  const el = document.getElementById(id);
  if (!el) return;
  const f = Math.max(0.02, Math.min(1, safeNum(fraction, 0.02)));
  el.setAttribute("stroke-dashoffset", (ARC_LEN * (1 - f)).toFixed(2));
  if (strokeColor) el.setAttribute("stroke", strokeColor);
}

document.querySelectorAll(".tab-btn").forEach(btn => {
  btn.addEventListener("click", () => {
    document.querySelectorAll(".tab-btn").forEach(b => b.classList.remove("active"));
    document.querySelectorAll(".view-pane").forEach(p => p.classList.remove("active"));
    btn.classList.add("active");
    document.getElementById(btn.dataset.tab).classList.add("active");
    drawWaveforms();
  });
});

function fmtIso(ts) {
  const d = new Date(safeNum(ts, Math.floor(Date.now()/1000)) * 1000);
  const pad = n => String(n).padStart(2, "0");
  return `${d.getUTCFullYear()}-${pad(d.getUTCMonth()+1)}-${pad(d.getUTCDate())} ${pad(d.getUTCHours())}:${pad(d.getUTCMinutes())}:${pad(d.getUTCSeconds())}`;
}
function fmtTimeOnly(ts) {
  const d = new Date(safeNum(ts, Math.floor(Date.now()/1000)) * 1000);
  const pad = n => String(n).padStart(2, "0");
  return `${pad(d.getUTCHours())}:${pad(d.getUTCMinutes())}:${pad(d.getUTCSeconds())}`;
}
function fmtDateOnly(ts) {
  const d = new Date(safeNum(ts, Math.floor(Date.now()/1000)) * 1000);
  const pad = n => String(n).padStart(2, "0");
  return `${d.getUTCFullYear()}-${pad(d.getUTCMonth()+1)}-${pad(d.getUTCDate())}`;
}

function levelName(lvl) { return ["GOOD", "ELEVATED", "POOR", "CRITICAL"][lvl] || "GOOD"; }
function stateRank(s) {
  if (s === "CRITICAL") return 3;
  if (s === "POOR") return 2;
  if (s === "ELEVATED") return 1;
  return 0;
}

function pushEvent(levelLabel, msg) {
  const now = new Date();
  const pad = n => String(n).padStart(2, "0");
  const ts = `${pad(now.getHours())}:${pad(now.getMinutes())}:${pad(now.getSeconds())}`;
  state.events.unshift({ ts, levelLabel, msg });
  if (state.events.length > 60) state.events.pop();
  renderEvents();
}

function clearEvents() { state.events = []; renderEvents(); }

function renderEvents() {
  const tb = document.getElementById("eventLogBody");
  tb.innerHTML = state.events.map(e => {
    const cls = e.levelLabel === "ALARM" ? "badge-poor" : (e.levelLabel === "NOTICE" ? "badge-elev" : "badge-info");
    return `<tr><td style="color:var(--muted)">${e.ts}</td><td><span class="badge ${cls}">${e.levelLabel}</span></td><td>${e.msg}</td></tr>`;
  }).join("");
}

// ==================== TIME-RANGE & TIME-COMPACTING LOG PROCESSOR ====================
// Safe across mixed custom intervals (seconds/minutes/hours) and instant "Record Reading Now" clicks.
function getProcessedLogs() {
  if (!state.logs.length) return { rows: [], rawInRange: 0 };

  const rangeSec   = parseInt(document.getElementById("logTimeRange").value, 10) || 0;
  const compactSec = parseInt(document.getElementById("logCompactSec").value, 10) || 0;
  const statusFlt  = document.getElementById("logFilterSel").value;

  // Keep original sequence order tie-breaker when multiple "Record Reading Now" rows share the same second
  const sorted = state.logs.map((r, idx) => ({ ...r, _idx: idx }))
    .sort((a, b) => (a.unixTs - b.unixTs) || (a._idx - b._idx));
  const maxTs = sorted[sorted.length - 1].unixTs;

  const inRange = rangeSec > 0
    ? sorted.filter(r => r.unixTs >= (maxTs - rangeSec))
    : sorted;

  let result = [];
  if (compactSec <= 0) {
    result = inRange.map((r, i) => ({
      num: i + 1,
      unixTs: safeNum(r.unixTs, state.unixTs),
      datetime: r.datetime || fmtIso(r.unixTs),
      aqi: Math.max(0, Math.round(safeNum(r.avgAqi, 0))),
      peakAqi: Math.max(0, Math.round(safeNum(r.peakAqi, r.avgAqi))),
      mqVolts: +Math.max(0, safeNum(r.mqMv, 0) / 1000).toFixed(2),
      tempC: +safeNum(r.tempC, 25.0).toFixed(1),
      rhPct: +Math.max(0, Math.min(100, safeNum(r.rhPct, 50.0))).toFixed(1),
      state: ["GOOD","ELEVATED","POOR","CRITICAL"].includes(r.state) ? r.state : "GOOD",
      merged: 1
    }));
  } else {
    const buckets = new Map();
    inRange.forEach(r => {
      const ts = safeNum(r.unixTs, state.unixTs);
      const bKey = Math.floor(ts / compactSec) * compactSec;
      if (!buckets.has(bKey)) buckets.set(bKey, []);
      buckets.get(bKey).push(r);
    });
    let idx = 0;
    buckets.forEach((items, bKey) => {
      idx++;
      const n = Math.max(1, items.length);
      const sumAqi = items.reduce((s, x) => s + safeNum(x.avgAqi, 0), 0);
      const maxPk  = Math.max(...items.map(x => safeNum(x.peakAqi, x.avgAqi)));
      const sumMq  = items.reduce((s, x) => s + safeNum(x.mqMv, 0), 0);
      const sumT   = items.reduce((s, x) => s + safeNum(x.tempC, 25.0), 0);
      const sumH   = items.reduce((s, x) => s + safeNum(x.rhPct, 50.0), 0);
      let worst = "GOOD";
      items.forEach(x => { if (stateRank(x.state) > stateRank(worst)) worst = x.state; });

      const firstDt = items[0].datetime || fmtIso(bKey);
      const lastDt  = items[items.length - 1].datetime || fmtIso(items[items.length - 1].unixTs);
      let labelDt = firstDt;
      if (items.length > 1 && firstDt.length >= 16 && lastDt.length >= 16 && firstDt.slice(0, 16) !== lastDt.slice(0, 16)) {
        labelDt = `${firstDt.slice(0, 16)} - ${lastDt.slice(11, 16)}`;
      }

      result.push({
        num: idx,
        unixTs: bKey,
        datetime: labelDt,
        aqi: Math.max(0, Math.round(sumAqi / n)),
        peakAqi: Math.max(0, Math.round(maxPk)),
        mqVolts: +Math.max(0, (sumMq / n) / 1000).toFixed(2),
        tempC: +(sumT / n).toFixed(1),
        rhPct: +Math.max(0, Math.min(100, sumH / n)).toFixed(1),
        state: worst,
        merged: items.length
      });
    });
  }

  if (statusFlt === "GOOD") result = result.filter(r => r.state === "GOOD");
  else if (statusFlt === "WARN") result = result.filter(r => r.state !== "GOOD");

  // Re-number sequentially 1..N after status filtering so table & Excel stay clean
  result.forEach((r, i) => { r.num = i + 1; });

  return { rows: result, rawInRange: inRange.length };
}

function renderLogTable() {
  const { rows, rawInRange } = getProcessedLogs();
  const compactSec = parseInt(document.getElementById("logCompactSec").value, 10) || 0;

  document.getElementById("logCountBadge").textContent = compactSec > 0
    ? `COMPACTED: ${rows.length} ROWS (FROM ${rawInRange} READINGS)`
    : `SHOWING ${rows.length} OF ${state.logs.length} READINGS`;

  const btnExp = document.getElementById("btnExportXlsx");
  if (btnExp) {
    btnExp.textContent = `[ EXPORT LOGS & GRAPHS (.XLSX) - ${rows.length} ROWS ]`;
  }

  if (rows.length > 0) {
    const meanAqi = Math.round(rows.reduce((s, r) => s + r.aqi, 0) / rows.length);
    const peakAqi = Math.max(...rows.map(r => Math.max(r.aqi, r.peakAqi)));
    const meanT   = (rows.reduce((s, r) => s + r.tempC, 0) / rows.length).toFixed(1);
    const meanH   = (rows.reduce((s, r) => s + r.rhPct, 0) / rows.length).toFixed(1);
    document.getElementById("kpiAqiStats").innerHTML = `AVERAGE: ${String(meanAqi).padStart(3,"0")} &nbsp;|&nbsp; HIGHEST: ${String(peakAqi).padStart(3,"0")}`;
    document.getElementById("kpiEnvStats").innerHTML = `${meanT} &deg;C &nbsp;|&nbsp; ${meanH} % HUMIDITY`;
  }

  document.getElementById("logTableBody").innerHTML = rows.slice().reverse().map(r => {
    const cls = r.state === "GOOD" ? "badge-good" : (r.state === "ELEVATED" ? "badge-elev" : "badge-poor");
    const mergedTag = r.merged > 1 ? ` <span style="color:var(--cyan);font-size:11px;">(${r.merged} avg)</span>` : "";
    return `<tr>
      <td><span style="color:var(--cyan)">#${String(r.num).padStart(3,"0")}</span>${mergedTag}</td>
      <td>${r.datetime}</td>
      <td><strong>${String(r.aqi).padStart(3,"0")}</strong></td>
      <td>${r.mqVolts.toFixed(2)} V</td>
      <td>${r.tempC.toFixed(1)} &deg;C</td>
      <td>${r.rhPct.toFixed(1)} %</td>
      <td><span class="badge ${cls}">${r.state}</span></td>
    </tr>`;
  }).join("");
}

function renderDashboard() {
  const timeStr = fmtTimeOnly(state.unixTs);
  const dateStr = fmtDateOnly(state.unixTs);
  document.getElementById("hdrRtc").textContent = timeStr;

  const modeLed = document.getElementById("hdrModeLed");
  const linkLost = (state.flags & 0x80) && state.liveHw;
  if (state.manualAlertActive || state.level >= 2) modeLed.className = "led-dot led-red";
  else if (linkLost) modeLed.className = "led-dot led-amber";
  else if (state.liveHw) modeLed.className = "led-dot led-green";
  else modeLed.className = "led-dot led-cyan";
  document.getElementById("hdrApText").textContent = state.liveHw ? (linkLost ? "LINK CHECK" : "CONNECTED") : "DEMO MODE";

  // Drop-down Emergency Banner (Plain English, zero GPIO/2N2222 jargon)
  const banner = document.getElementById("alarmBanner");
  const bannerTxt = document.getElementById("alarmBannerText");
  if (state.manualAlertActive || state.level >= 2) {
    banner.classList.add("active");
    bannerTxt.textContent = state.manualAlertActive
      ? "EMERGENCY ALARM ACTIVE — MANUAL EMERGENCY BUTTON PRESSED"
      : `AIR QUALITY ALARM — ${levelName(state.level)} AIR DETECTED (${(state.mqMv/1000).toFixed(2)} V)`;
  } else {
    banner.classList.remove("active");
  }

  // Page 1: Circular Gauges
  const mqColor = state.level === 0 ? "#10b981" : (state.level === 1 ? "#f59e0b" : "#ef4444");
  const mqBg    = state.level === 0 ? "rgba(16,185,129,0.14)" : (state.level === 1 ? "rgba(245,158,11,0.15)" : "rgba(239,68,68,0.16)");
  setDialArc("arcMq", state.aqi / 300.0, mqColor);
  document.getElementById("valAqi").textContent = "AQI " + String(state.aqi).padStart(3, "0");

  const dialBadge = document.getElementById("valLevelBadge");
  const dialBox   = document.getElementById("dialBadgeBox");
  dialBadge.textContent = levelName(state.level);
  dialBadge.setAttribute("fill", mqColor);
  dialBox.setAttribute("stroke", mqColor);
  dialBox.setAttribute("fill", mqBg);

  document.getElementById("valDialMqSub").textContent =
    `Sensor: ${(state.mqMv / 1000).toFixed(2)} V | Baseline: ${(state.r0Mv / 1000).toFixed(2)} V`;

  document.getElementById("stGood").className = "state-pill" + (state.level === 0 ? " active-good" : "");
  document.getElementById("stElev").className = "state-pill" + (state.level === 1 ? " active-elev" : "");
  document.getElementById("stPoor").className = "state-pill" + (state.level === 2 ? " active-poor" : "");
  document.getElementById("stCrit").className = "state-pill" + (state.level === 3 ? " active-crit" : "");

  const setPill = (pillId, dotId, txtId, status, text) => {
    document.getElementById(pillId).className = "hw-pill " + status;
    document.getElementById(dotId).className = "led-dot " + (status === "ok" ? "led-green" : (status === "warn" ? "led-amber" : "led-red"));
    document.getElementById(txtId).textContent = text;
  };
  setPill("pillUart", "dotUart", "txtUartPill", linkLost ? "err" : "ok", linkLost ? "SERIAL LINK: LOST" : "SERIAL LINK: OK");
  setPill("pillSpi",  "dotSpi",  "txtSpiPill",  state.spiCrcErrors > 0 ? "warn" : "ok", "DATA SYNC: OK");
  if (state.sdState === 2) setPill("pillSd", "dotSd", "txtSdPill", "ok", "SD CARD: READY");
  else if (state.sdState === 1) setPill("pillSd", "dotSd", "txtSdPill", "warn", "SD CARD: NO CARD");
  else setPill("pillSd", "dotSd", "txtSdPill", "err", "SD CARD: CHECK");

  const tHigh = state.tempC > state.tempLimit;
  setDialArc("arcTemp", state.tempC / 50.0, tHigh ? "#ef4444" : "#f59e0b");
  document.getElementById("valTemp").innerHTML = state.tempC.toFixed(1) + " &deg;C";
  document.getElementById("valTempLimTxt").innerHTML = `Alert Limit: ${state.tempLimit.toFixed(1)} &deg;C`;

  document.getElementById("valMqVolts").textContent = (state.mqMv / 1000).toFixed(2) + " V";
  document.getElementById("valR0Volts").textContent = (state.r0Mv / 1000).toFixed(2) + " V";
  const inWarm = (state.flags & 0x01) !== 0;
  const htrEl = document.getElementById("valHeaterTxt");
  htrEl.textContent = inWarm ? "WARMING UP" : "READY";
  htrEl.style.color = inWarm ? "var(--cyan)" : "var(--green)";

  document.getElementById("valRh").textContent = state.rhPct.toFixed(1) + " %";
  document.getElementById("rhBarFill").style.width = Math.max(0, Math.min(100, state.rhPct)).toFixed(1) + "%";
  const ledTag = document.getElementById("valTempLedTag");
  ledTag.textContent = tHigh ? "HIGH-TEMP LED: ON" : "HIGH-TEMP LED: OFF";
  ledTag.style.color = tHigh ? "var(--red)" : "var(--muted)";

  const mobSpi = document.getElementById("mobSpiBtn");
  if (mobSpi) {
    mobSpi.textContent = state.intervalSec <= 10 ? "[ 5s DEMO: ON ]" : "[ 5s FAST DEMO ]";
    mobSpi.className = state.intervalSec <= 10 ? "btn btn-primary" : "btn";
  }

  // Page 2: Bottom Plain-English Summary Strip
  const latest = state.logs.length > 0 ? state.logs[state.logs.length - 1] : null;
  document.getElementById("latestSumTitle").textContent = `LATEST SAVED SUMMARY (#${latest ? latest.seq : state.spiSeq})`;
  document.getElementById("latestSumBody").innerHTML = latest
    ? `Air Quality: ${latest.avgAqi} (${latest.state}) &nbsp;|&nbsp; Gas Sensor: ${(latest.mqMv/1000).toFixed(2)} V &nbsp;|&nbsp; Temperature: ${latest.tempC.toFixed(1)} &deg;C &nbsp;|&nbsp; Humidity: ${latest.rhPct.toFixed(1)} %`
    : `Air Quality: ${state.aqi} (${levelName(state.level)}) &nbsp;|&nbsp; Gas Sensor: ${(state.mqMv/1000).toFixed(2)} V &nbsp;|&nbsp; Temperature: ${state.tempC.toFixed(1)} &deg;C &nbsp;|&nbsp; Humidity: ${state.rhPct.toFixed(1)} %`;

  // Page 3: Health Checklist & Indicator Tiles (Zero HEX/BIN, Zero GPIO, "BUZZER")
  renderAlarmsAndChecklist();

  // Page 4: SD Memory Card Summary Card
  const kpiSd = document.getElementById("kpiSd");
  if (state.sdState === 2) {
    kpiSd.textContent = `READY (${state.logs.length} READINGS SAVED)`;
    kpiSd.style.color = "var(--green)";
  } else if (state.sdState === 1) {
    kpiSd.textContent = `NO SD CARD (${state.logs.length} IN WIFI BACKUP)`;
    kpiSd.style.color = "var(--amber)";
  } else {
    kpiSd.textContent = `CHECK SD MODULE (${state.logs.length} IN BACKUP)`;
    kpiSd.style.color = "var(--red)";
  }

  // Page 5: Controls & Custom Interval Readout
  document.getElementById("ctrlR0Val").textContent = (state.r0Mv / 1000).toFixed(2) + " V";
  const r0St = document.getElementById("ctrlR0Status");
  r0St.textContent = (state.flags & 0x20) ? "STATUS: CALIBRATED" : "STATUS: DEFAULT";
  r0St.className   = (state.flags & 0x20) ? "badge badge-good" : "badge badge-elev";

  document.getElementById("ctrlRtcTime").textContent = timeStr;
  document.getElementById("ctrlRtcDate").textContent = dateStr;
  document.getElementById("ctrlSpiRateTxt").textContent = formatIntervalText(state.intervalSec);

  const isRed = state.manualAlertActive || state.level >= 2;
  const buzStat = document.getElementById("ctrlBuzStat");
  buzStat.textContent = state.muted ? "Muted (60s)" : (isRed ? "Active (Beeping)" : "Ready");
  buzStat.style.color = state.muted ? "var(--amber)" : (isRed ? "var(--red)" : "var(--green)");
  const latchStat = document.getElementById("ctrlLatchStat");
  latchStat.textContent = state.manualAlertActive ? "Emergency Active" : "Clear";
  latchStat.style.color = state.manualAlertActive ? "var(--red)" : "var(--green)";

  const setRdy = (id, cls, text) => {
    const el = document.getElementById(id);
    el.className = "ready-badge" + (cls ? " " + cls : "");
    el.textContent = text;
  };
  setRdy("rdyUart", linkLost ? "err" : "", linkLost ? "SERIAL CONNECTION: CHECK" : "SERIAL CONNECTION: OK");
  setRdy("rdySpi",  state.spiCrcErrors > 0 ? "warn" : "", "DATA TRANSFER: OK");
  if (state.sdState === 2) setRdy("rdySd", "", "SD MEMORY CARD: READY");
  else if (state.sdState === 1) setRdy("rdySd", "warn", "SD MEMORY CARD: NO CARD");
  else setRdy("rdySd", "err", "SD MEMORY CARD: CHECK");
  setRdy("rdyMq", inWarm ? "warn" : "", inWarm ? "SENSOR HEATER: WARMING UP" : "SENSOR HEATER: READY");

  renderLogTable();
  drawWaveforms();
}

function renderAlarmsAndChecklist() {
  const f = state.flags & 0xFF;
  let anyIssue = false;

  document.getElementById("bitmaskBody").innerHTML = HEALTH_CHECKS.map(d => {
    const set = (f & d.mask) !== 0;
    let badgeCls = "badge-good", txt = d.okTxt;
    if (d.bit === 5) {
      badgeCls = set ? "badge-good" : "badge-elev";
      txt = set ? d.hiTxt : d.okTxt;
    } else if (set) {
      badgeCls = d.hiClass;
      txt = d.hiTxt;
      if (d.bit !== 0) anyIssue = true;
    }
    return `<tr data-tip-title="${d.name}" data-tip="${d.tip}">
      <td><strong style="font-family:var(--sans);font-size:13px;">${d.name}</strong> <span class="tip-q">?</span></td>
      <td><span class="badge ${badgeCls}">${txt}</span></td>
    </tr>`;
  }).join("");

  const hdrTag = document.getElementById("healthSummaryTag");
  hdrTag.textContent = anyIssue ? "ATTENTION NEEDED" : "ALL CHECKS PASSED";
  hdrTag.style.color = anyIssue ? "var(--amber)" : "var(--green)";

  const isRed = state.manualAlertActive || state.level >= 2;
  const isYel = !isRed && (state.level === 1 || state.sdState === 1);
  const isGrn = !isRed && !isYel;
  const isTmp = state.tempC > state.tempLimit;
  const isBuz = isRed && !state.muted;

  const setTile = (id, active, cls, stTxt, txtCol) => {
    const el = document.getElementById(id);
    el.className = "act-tile" + (active ? " " + cls : "");
    el.children[2].textContent = stTxt;
    el.children[2].style.color = txtCol;
  };
  setTile("tileGreen",  isGrn, "active-green", isGrn ? "ON" : "OFF", isGrn ? "var(--green)" : "var(--muted)");
  setTile("tileYellow", isYel, "active-amber", isYel ? "ON" : "OFF", isYel ? "var(--amber)" : "var(--muted)");
  setTile("tileRed",    isRed, "active-red",   isRed ? "ON" : "OFF", isRed ? "var(--red)"   : "var(--muted)");
  setTile("tileTemp",   isTmp, "active-red",   isTmp ? "ON" : "OFF", isTmp ? "var(--red)"   : "var(--muted)");
  setTile("tileBuzzer", isBuz, "active-red",   isBuz ? "BEEPING" : (state.muted ? "MUTED" : "OFF"),
          isBuz ? "var(--red)" : (state.muted ? "var(--amber)" : "var(--muted)"));

  document.getElementById("muteStateTag").textContent = state.muted ? "BUZZER MUTED (60s)" : "BUZZER READY";
}

function drawWaveforms() {
  drawMqCanvas();
  drawEnvCanvas();
}

function drawMqCanvas() {
  const c = document.getElementById("canvasMq");
  if (!c) return;
  const ctx = c.getContext("2d");
  const W = c.width, H = c.height;
  ctx.fillStyle = "#080c11";
  ctx.fillRect(0, 0, W, H);

  const padL = 52, padR = 18, padT = 20, padB = 30;
  const pw = W - padL - padR, ph = H - padT - padB;
  const minY = 400, maxY = 2200;
  const yOf = v => padT + ph - ((Math.max(minY, Math.min(maxY, v)) - minY) / (maxY - minY)) * ph;

  ctx.strokeStyle = "#17212d";
  ctx.lineWidth = 1;
  ctx.font = "11px monospace";
  ctx.fillStyle = "#8b9bb0";
  for (let i = 0; i <= 4; i++) {
    const v = minY + ((maxY - minY) * i) / 4;
    const y = yOf(v);
    ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(W - padR, y); ctx.stroke();
    ctx.fillText((v / 1000).toFixed(1) + " V", 6, y + 4);
  }
  for (let i = 0; i <= 6; i++) {
    const x = padL + (pw * i) / 6;
    ctx.beginPath(); ctx.moveTo(x, padT); ctx.lineTo(x, padT + ph); ctx.stroke();
    ctx.fillText(i === 6 ? "Now" : `-${(6 - i) * 10}s`, x - 14, H - 9);
  }

  const drawLimit = (val, col, lbl) => {
    const y = yOf(val);
    ctx.save();
    ctx.strokeStyle = col;
    ctx.setLineDash([6, 4]);
    ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(W - padR, y); ctx.stroke();
    ctx.fillStyle = col;
    ctx.fillText(lbl, padL + 8, y - 5);
    ctx.restore();
  };
  drawLimit(state.r0Mv, "#8b9bb0", `Clean-Air Baseline (${(state.r0Mv/1000).toFixed(2)} V)`);
  drawLimit(state.r0Mv * state.elevRatio, "#f59e0b", `Elevated Warning (${((state.r0Mv * state.elevRatio)/1000).toFixed(2)} V)`);
  drawLimit(state.r0Mv * state.poorRatio, "#ef4444", `Poor Air Alarm (${((state.r0Mv * state.poorRatio)/1000).toFixed(2)} V)`);

  const arr = state.historyMq;
  if (arr.length > 1) {
    ctx.strokeStyle = "#38bdf8";
    ctx.lineWidth = 2.4;
    ctx.beginPath();
    arr.forEach((v, idx) => {
      const x = padL + (pw * idx) / (arr.length - 1);
      const y = yOf(v);
      if (idx === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    });
    ctx.stroke();
  }
  document.getElementById("ch1Readout").textContent = `Current: ${(state.mqMv/1000).toFixed(2)} V | Baseline: ${(state.r0Mv/1000).toFixed(2)} V`;
}

function drawEnvCanvas() {
  const c = document.getElementById("canvasEnv");
  if (!c) return;
  const ctx = c.getContext("2d");
  const W = c.width, H = c.height;
  ctx.fillStyle = "#080c11";
  ctx.fillRect(0, 0, W, H);

  const padL = 46, padR = 44, padT = 20, padB = 30;
  const pw = W - padL - padR, ph = H - padT - padB;
  const yTemp = t => padT + ph - ((Math.max(16, Math.min(40, t)) - 16) / 24) * ph;
  const yRh   = h => padT + ph - (Math.max(0, Math.min(100, h)) / 100) * ph;

  ctx.strokeStyle = "#17212d";
  ctx.lineWidth = 1;
  ctx.font = "11px monospace";
  for (let i = 0; i <= 4; i++) {
    const tVal = 16 + (24 * i) / 4;
    const hVal = (100 * i) / 4;
    const y = yTemp(tVal);
    ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(W - padR, y); ctx.stroke();
    ctx.fillStyle = "#f59e0b"; ctx.fillText(tVal.toFixed(0) + " C", 6, y + 4);
    ctx.fillStyle = "#38bdf8"; ctx.fillText(hVal.toFixed(0) + "%", W - 38, y + 4);
  }
  ctx.fillStyle = "#8b9bb0";
  for (let i = 0; i <= 6; i++) {
    const x = padL + (pw * i) / 6;
    ctx.beginPath(); ctx.moveTo(x, padT); ctx.lineTo(x, padT + ph); ctx.stroke();
    ctx.fillText(i === 6 ? "Now" : `-${(6 - i) * 10}s`, x - 14, H - 9);
  }

  const yLim = yTemp(state.tempLimit);
  ctx.save();
  ctx.strokeStyle = "#ef4444";
  ctx.setLineDash([6, 4]);
  ctx.beginPath(); ctx.moveTo(padL, yLim); ctx.lineTo(W - padR, yLim); ctx.stroke();
  ctx.fillStyle = "#ef4444";
  ctx.fillText(`High-Temp Alert Limit (${state.tempLimit.toFixed(1)} C)`, padL + 8, yLim - 5);
  ctx.restore();

  if (state.historyTemp.length > 1) {
    ctx.strokeStyle = "#f59e0b"; ctx.lineWidth = 2.4; ctx.beginPath();
    state.historyTemp.forEach((v, i) => {
      const x = padL + (pw * i) / (state.historyTemp.length - 1);
      if (i === 0) ctx.moveTo(x, yTemp(v)); else ctx.lineTo(x, yTemp(v));
    });
    ctx.stroke();

    ctx.strokeStyle = "#38bdf8"; ctx.lineWidth = 2.2; ctx.beginPath();
    state.historyRh.forEach((v, i) => {
      const x = padL + (pw * i) / (state.historyRh.length - 1);
      if (i === 0) ctx.moveTo(x, yRh(v)); else ctx.lineTo(x, yRh(v));
    });
    ctx.stroke();
  }
  document.getElementById("ch2Readout").innerHTML = `${state.tempC.toFixed(1)} &deg;C | ${state.rhPct.toFixed(1)} %`;
}

// ============================================================================
//  COLORFUL OPENXML (.XLSX) REPORT & 3 BUILT-IN EXCEL CHARTS EXPORTER
//  Matches approved preview ("AEROLAB: ENVIRONMENTAL SENSOR LOG REPORT")
//  and guards against mixed intervals, 1-row exports, and back-to-back syncs.
// ============================================================================
const CRC32_TABLE = (() => {
  const t = new Uint32Array(256);
  for (let i = 0; i < 256; i++) {
    let c = i;
    for (let k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320 ^ (c >>> 1)) : (c >>> 1);
    t[i] = c >>> 0;
  }
  return t;
})();

function crc32Bytes(u8) {
  let c = 0xFFFFFFFF;
  for (let i = 0; i < u8.length; i++) c = CRC32_TABLE[(c ^ u8[i]) & 0xFF] ^ (c >>> 8);
  return (c ^ 0xFFFFFFFF) >>> 0;
}

async function deflateRawBytes(u8) {
  if (typeof CompressionStream !== "undefined") {
    try {
      const cs = new CompressionStream("deflate-raw");
      const writer = cs.writable.getWriter();
      writer.write(u8);
      writer.close();
      const buf = await new Response(cs.readable).arrayBuffer();
      return { method: 8, data: new Uint8Array(buf) };
    } catch (e) {}
  }
  return { method: 0, data: u8 };
}

async function buildZipBlob(files) {
  const enc = new TextEncoder();
  const localParts = [];
  const centralParts = [];
  let offset = 0;

  for (const f of files) {
    const nameBytes = enc.encode(f.name);
    const rawBytes  = enc.encode(f.content);
    const crc       = crc32Bytes(rawBytes);
    const comp      = await deflateRawBytes(rawBytes);
    const compBytes = comp.data;

    const lhdr = new Uint8Array(30 + nameBytes.length);
    const ldv  = new DataView(lhdr.buffer);
    ldv.setUint32(0, 0x04034B50, true);
    ldv.setUint16(4, 20, true);
    ldv.setUint16(6, 0, true);
    ldv.setUint16(8, comp.method, true);
    ldv.setUint16(10, 0, true);
    ldv.setUint16(12, 0x5821, true);
    ldv.setUint32(14, crc, true);
    ldv.setUint32(18, compBytes.length, true);
    ldv.setUint32(22, rawBytes.length, true);
    ldv.setUint16(26, nameBytes.length, true);
    ldv.setUint16(28, 0, true);
    lhdr.set(nameBytes, 30);

    const chdr = new Uint8Array(46 + nameBytes.length);
    const cdv  = new DataView(chdr.buffer);
    cdv.setUint32(0, 0x02014B50, true);
    cdv.setUint16(4, 20, true);
    cdv.setUint16(6, 20, true);
    cdv.setUint16(8, 0, true);
    cdv.setUint16(10, comp.method, true);
    cdv.setUint16(12, 0, true);
    cdv.setUint16(14, 0x5821, true);
    cdv.setUint32(16, crc, true);
    cdv.setUint32(20, compBytes.length, true);
    cdv.setUint32(24, rawBytes.length, true);
    cdv.setUint16(28, nameBytes.length, true);
    cdv.setUint16(30, 0, true);
    cdv.setUint16(32, 0, true);
    cdv.setUint16(34, 0, true);
    cdv.setUint16(36, 0, true);
    cdv.setUint32(38, 0, true);
    cdv.setUint32(42, offset, true);
    chdr.set(nameBytes, 46);

    localParts.push(lhdr, compBytes);
    centralParts.push(chdr);
    offset += lhdr.length + compBytes.length;
  }

  const cdSize = centralParts.reduce((s, p) => s + p.length, 0);
  const eocd = new Uint8Array(22);
  const edv  = new DataView(eocd.buffer);
  edv.setUint32(0, 0x06054B50, true);
  edv.setUint16(4, 0, true);
  edv.setUint16(6, 0, true);
  edv.setUint16(8, files.length, true);
  edv.setUint16(10, files.length, true);
  edv.setUint32(12, cdSize, true);
  edv.setUint32(16, offset, true);
  edv.setUint16(20, 0, true);

  return new Blob([...localParts, ...centralParts, eocd], {
    type: "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"
  });
}

function escXml(s) {
  return String(s == null ? "" : s)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}
function xCellStr(ref, st, val) { return `<c r="${ref}" s="${st}" t="inlineStr"><is><t>${escXml(val)}</t></is></c>`; }
function xCellNum(ref, st, val) { return `<c r="${ref}" s="${st}"><v>${safeNum(val, 0)}</v></c>`; }
function xCellFml(ref, st, fml, val) { return `<c r="${ref}" s="${st}"><f>${escXml(fml)}</f><v>${safeNum(val, 0)}</v></c>`; }

function buildLineChartXml(title, sheetName, catCol, firstR, lastR, seriesList, axBase) {
  const catRange = `'${sheetName}'!$${catCol}$${firstR}:$${catCol}$${lastR}`;
  const serXml = seriesList.map((s, idx) => {
    const valRange = `'${sheetName}'!$${s.col}$${firstR}:$${s.col}$${lastR}`;
    const catPts = s.labels.map((lbl, i) => `<c:pt idx="${i}"><c:v>${escXml(lbl)}</c:v></c:pt>`).join("");
    const valPts = s.values.map((v, i) => `<c:pt idx="${i}"><c:v>${safeNum(v, 0)}</c:v></c:pt>`).join("");
    return `<c:ser>
      <c:idx val="${idx}"/><c:order val="${idx}"/>
      <c:tx><c:v>${escXml(s.name)}</c:v></c:tx>
      <c:spPr><a:ln w="28575"><a:solidFill><a:srgbClr val="${s.color}"/></a:solidFill></a:ln></c:spPr>
      <c:marker><c:symbol val="circle"/><c:size val="6"/></c:marker>
      <c:cat><c:strRef><c:f>${catRange}</c:f><c:strCache><c:ptCount val="${s.labels.length}"/>${catPts}</c:strCache></c:strRef></c:cat>
      <c:val><c:numRef><c:f>${valRange}</c:f><c:numCache><c:formatCode>General</c:formatCode><c:ptCount val="${s.values.length}"/>${valPts}</c:numCache></c:numRef></c:val>
    </c:ser>`;
  }).join("");

  const ax1 = axBase + 1, ax2 = axBase + 2;
  return `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<c:chartSpace xmlns:c="http://schemas.openxmlformats.org/drawingml/2006/chart" xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main">
  <c:chart>
    <c:title><c:tx><c:rich><a:bodyPr/><a:lstStyle/><a:p><a:r><a:rPr lang="en-US" sz="1050" b="1"/><a:t>${escXml(title)}</a:t></a:r></a:p></c:rich></c:tx><c:overlay val="0"/></c:title>
    <c:autoTitleDeleted val="0"/>
    <c:plotArea>
      <c:layout/>
      <c:lineChart>
        <c:grouping val="standard"/><c:varyColors val="0"/>
        ${serXml}
        <c:axId val="${ax1}"/><c:axId val="${ax2}"/>
      </c:lineChart>
      <c:catAx><c:axId val="${ax1}"/><c:scaling><c:orientation val="minMax"/></c:scaling><c:delete val="0"/><c:axPos val="b"/><c:tickLblPos val="nextTo"/><c:crossAx val="${ax2}"/><c:crosses val="autoZero"/><c:auto val="1"/><c:lblAlgn val="ctr"/><c:lblOffset val="100"/></c:catAx>
      <c:valAx><c:axId val="${ax2}"/><c:scaling><c:orientation val="minMax"/></c:scaling><c:delete val="0"/><c:axPos val="l"/><c:majorGridlines/><c:tickLblPos val="nextTo"/><c:crossAx val="${ax1}"/><c:crosses val="autoZero"/><c:crossBetween val="between"/></c:valAx>
    </c:plotArea>
    <c:legend><c:legendPos val="b"/><c:overlay val="0"/></c:legend>
    <c:plotVisOnly val="1"/>
  </c:chart>
</c:chartSpace>`;
}

async function exportLogsXlsx() {
  let { rows, rawInRange } = getProcessedLogs();
  if (rows.length === 0) {
    rows = [{
      num: 1, unixTs: state.unixTs, datetime: fmtIso(state.unixTs),
      aqi: safeNum(state.aqi, 30), peakAqi: safeNum(state.aqi, 30),
      mqVolts: +Math.max(0, safeNum(state.mqMv, 740) / 1000).toFixed(2),
      tempC: +safeNum(state.tempC, 26.5).toFixed(1),
      rhPct: +safeNum(state.rhPct, 58.0).toFixed(1),
      state: levelName(state.level), merged: 1
    }];
    rawInRange = 1;
  }

  const rangeTxt   = document.getElementById("logTimeRange").selectedOptions[0].text;
  const compactTxt = document.getElementById("logCompactSec").selectedOptions[0].text;
  const sheetName  = "AeroLab Sensor Report";
  const firstR = 8;
  const lastR  = 7 + rows.length;
  const avgR   = lastR + 1;
  const noteR1 = lastR + 3;
  const noteR2 = lastR + 4;

  const avgAqi  = +(rows.reduce((s, r) => s + safeNum(r.aqi, 0), 0) / rows.length).toFixed(1);
  const avgMqV  = +(rows.reduce((s, r) => s + safeNum(r.mqVolts, 0), 0) / rows.length).toFixed(2);
  const avgT    = +(rows.reduce((s, r) => s + safeNum(r.tempC, 0), 0) / rows.length).toFixed(1);
  const avgH    = +(rows.reduce((s, r) => s + safeNum(r.rhPct, 0), 0) / rows.length).toFixed(1);
  const goodCnt = rows.filter(r => r.state === "GOOD").length;
  const warnCnt = rows.length - goodCnt;

  const cols7 = ["A","B","C","D","E","F","G"];
  const fillMergedRow = (rNum, ht, styleId, textA) => {
    let cells = xCellStr(`A${rNum}`, styleId, textA);
    for (let c = 1; c < 7; c++) cells += xCellStr(`${cols7[c]}${rNum}`, styleId, "");
    return `<row r="${rNum}" ht="${ht}" customHeight="1">${cells}</row>`;
  };

  // Style indices (0..22) defined in stylesXml below:
  // 1=Navy Title Banner, 2=Slate Subtitle,
  // 3=KPI Cyan Hdr, 4=KPI Cyan Val, 5=KPI Green Hdr, 6=KPI Green Val (0.0),
  // 7=KPI Amber Hdr, 8=KPI Amber Val (0.0), 9=KPI Blue Hdr, 10=KPI Blue Val (0.0),
  // 11=Tbl Hdr Slate, 12=Tbl Hdr Cyan, 13=Tbl Hdr Green, 14=Tbl Hdr Amber, 15=Tbl Hdr Blue,
  // 16=Data White Text/Int, 17=Data Zebra Text/Int, 18=Data 0.0, 19=Data 0.00,
  // 20=Status GOOD Green, 21=Status ELEVATED Amber, 22=Status POOR/CRIT Red,
  // 23=Footer Avg Text, 24=Footer Avg 0.0, 25=Footer Avg 0.00, 26=Note Box
  let sRows = "";
  sRows += fillMergedRow(1, 32, 1, "AEROLAB: ENVIRONMENTAL SENSOR LOG REPORT");
  sRows += fillMergedRow(2, 21, 2, `Exported: ${fmtIso(state.unixTs)}   |   Time Range: ${rangeTxt}   |   Compacting: ${compactTxt} (${rawInRange} Readings -> ${rows.length} Rows)`);

  // Row 4: 4 Colorful KPI Headers (A4:B4, C4:D4, E4, F4:G4)
  sRows += `<row r="4" ht="21" customHeight="1">` +
    xCellStr("A4", 3, "ROWS EXPORTED") + xCellStr("B4", 3, "") +
    xCellStr("C4", 5, "AVERAGE AIR QUALITY (AQI)") + xCellStr("D4", 5, "") +
    xCellStr("E4", 7, "AVG TEMPERATURE (C)") +
    xCellStr("F4", 9, "AVERAGE HUMIDITY (%)") + xCellStr("G4", 9, "") +
    `</row>`;

  // Row 5: 4 Colorful KPI Formula Values
  sRows += `<row r="5" ht="26" customHeight="1">` +
    xCellStr("A5", 4, `${rows.length} Rows (${rawInRange} Readings)`) + xCellStr("B5", 4, "") +
    xCellFml("C5", 6, `AVERAGE(C${firstR}:C${lastR})`, avgAqi) + xCellStr("D5", 6, "") +
    xCellFml("E5", 8, `AVERAGE(E${firstR}:E${lastR})`, avgT) +
    xCellFml("F5", 10, `AVERAGE(F${firstR}:F${lastR})`, avgH) + xCellStr("G5", 10, "") +
    `</row>`;

  // Row 7: Color-Coded Table Column Headers
  sRows += `<row r="7" ht="25" customHeight="1">` +
    xCellStr("A7", 11, "READING #") +
    xCellStr("B7", 11, "DATE & TIME") +
    xCellStr("C7", 12, "AIR QUALITY (AQI)") +
    xCellStr("D7", 13, "GAS SENSOR (V)") +
    xCellStr("E7", 14, "TEMPERATURE (C)") +
    xCellStr("F7", 15, "HUMIDITY (%)") +
    xCellStr("G7", 11, "AIR STATUS") +
    `</row>`;

  // Rows 8..lastR: Data Rows with Zebra Shading & Conditional Status/Spike Coloring
  rows.forEach((r, idx) => {
    const rn = firstR + idx;
    const baseTxt = (idx % 2 === 1) ? 17 : 16;
    const aqiStyle = r.aqi >= 101 ? 22 : (r.aqi >= 51 ? 21 : baseTxt);
    const tmpStyle = r.tempC > state.tempLimit ? 21 : 18;
    const stStyle  = r.state === "GOOD" ? 20 : (r.state === "ELEVATED" ? 21 : 22);
    const numLbl   = r.merged > 1 ? `#${String(r.num).padStart(3,"0")} (${r.merged} avg)` : `#${String(r.num).padStart(3,"0")}`;

    sRows += `<row r="${rn}" ht="21" customHeight="1">` +
      xCellStr(`A${rn}`, baseTxt, numLbl) +
      xCellStr(`B${rn}`, baseTxt, r.datetime) +
      xCellNum(`C${rn}`, aqiStyle, r.aqi) +
      xCellNum(`D${rn}`, 19, r.mqVolts) +
      xCellNum(`E${rn}`, tmpStyle, r.tempC) +
      xCellNum(`F${rn}`, 18, r.rhPct) +
      xCellStr(`G${rn}`, stStyle, r.state) +
      `</row>`;
  });

  // Averages Footer Row (Excel Formulas)
  sRows += `<row r="${avgR}" ht="23" customHeight="1">` +
    xCellStr(`A${avgR}`, 23, "EXPORTED AVERAGES (EXCEL FORMULAS)") + xCellStr(`B${avgR}`, 23, "") +
    xCellFml(`C${avgR}`, 24, `AVERAGE(C${firstR}:C${lastR})`, avgAqi) +
    xCellFml(`D${avgR}`, 25, `AVERAGE(D${firstR}:D${lastR})`, avgMqV) +
    xCellFml(`E${avgR}`, 24, `AVERAGE(E${firstR}:E${lastR})`, avgT) +
    xCellFml(`F${avgR}`, 24, `AVERAGE(F${firstR}:F${lastR})`, avgH) +
    xCellStr(`G${avgR}`, 23, `${goodCnt} GOOD / ${warnCnt} WARN`) +
    `</row>`;

  // Plain-English Reading Guide Box
  sRows += fillMergedRow(noteR1, 20, 26, "HOW TO READ THIS REPORT:   Air Quality (AQI) 0-50 = GOOD (Green)   |   51-100 = ELEVATED (Yellow)   |   101+ = POOR / CRITICAL (Red)");
  sRows += fillMergedRow(noteR2, 20, 26, "All 3 graphs on the right are live interactive Excel charts linked directly to your exported readings above.");

  const merges = [
    "A1:G1", "A2:G2",
    "A4:B4", "C4:D4", "F4:G4",
    "A5:B5", "C5:D5", "F5:G5",
    `A${avgR}:B${avgR}`,
    `A${noteR1}:G${noteR1}`,
    `A${noteR2}:G${noteR2}`
  ];
  const mergeXml = `<mergeCells count="${merges.length}">` + merges.map(m => `<mergeCell ref="${m}"/>`).join("") + `</mergeCells>`;

  const sheet1Xml = `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">
  <cols>
    <col min="1" max="1" width="16" customWidth="1"/>
    <col min="2" max="2" width="26" customWidth="1"/>
    <col min="3" max="3" width="19" customWidth="1"/>
    <col min="4" max="4" width="17" customWidth="1"/>
    <col min="5" max="5" width="18" customWidth="1"/>
    <col min="6" max="6" width="16" customWidth="1"/>
    <col min="7" max="7" width="16" customWidth="1"/>
    <col min="8" max="8" width="3" customWidth="1"/>
  </cols>
  <sheetData>${sRows}</sheetData>
  ${mergeXml}
  <drawing r:id="rId1"/>
</worksheet>`;

  const labels  = rows.map(r => r.datetime.length > 11 ? r.datetime.slice(11) : r.datetime);
  const valsAqi = rows.map(r => safeNum(r.aqi, 0));
  const valsMq  = rows.map(r => safeNum(r.mqVolts, 0));
  const valsT   = rows.map(r => safeNum(r.tempC, 0));
  const valsH   = rows.map(r => safeNum(r.rhPct, 0));

  const chart1Xml = buildLineChartXml(
    "1. Air Quality Index (AQI) Over Time", sheetName, "B", firstR, lastR,
    [{ name: "Air Quality (AQI)", col: "C", color: "0284C7", labels, values: valsAqi }], 100
  );
  const chart2Xml = buildLineChartXml(
    "2. Temperature (C) & Humidity (%) Over Time", sheetName, "B", firstR, lastR,
    [
      { name: "Temperature (C)", col: "E", color: "D97706", labels, values: valsT },
      { name: "Humidity (%)",    col: "F", color: "2563EB", labels, values: valsH }
    ], 200
  );
  const chart3Xml = buildLineChartXml(
    "3. MQ-135 Gas Sensor Voltage (V) Over Time", sheetName, "B", firstR, lastR,
    [{ name: "Gas Sensor Voltage (V)", col: "D", color: "059669", labels, values: valsMq }], 300
  );

  const drawing1Xml = `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<xdr:wsDr xmlns:xdr="http://schemas.openxmlformats.org/drawingml/2006/spreadsheetDrawing" xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main">
  <xdr:twoCellAnchor>
    <xdr:from><xdr:col>8</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>0</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:from>
    <xdr:to><xdr:col>17</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>14</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:to>
    <xdr:graphicFrame macro=""><xdr:nvGraphicFramePr><xdr:cNvPr id="2" name="AQI Chart"/><xdr:cNvGraphicFramePr/></xdr:nvGraphicFramePr><xdr:xfrm><a:off x="0" y="0"/><a:ext cx="0" cy="0"/></xdr:xfrm><a:graphic><a:graphicData uri="http://schemas.openxmlformats.org/drawingml/2006/chart"><c:chart xmlns:c="http://schemas.openxmlformats.org/drawingml/2006/chart" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships" r:id="rId1"/></a:graphicData></a:graphic></xdr:graphicFrame><xdr:clientData/>
  </xdr:twoCellAnchor>
  <xdr:twoCellAnchor>
    <xdr:from><xdr:col>8</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>15</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:from>
    <xdr:to><xdr:col>17</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>29</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:to>
    <xdr:graphicFrame macro=""><xdr:nvGraphicFramePr><xdr:cNvPr id="3" name="Temp Humidity Chart"/><xdr:cNvGraphicFramePr/></xdr:nvGraphicFramePr><xdr:xfrm><a:off x="0" y="0"/><a:ext cx="0" cy="0"/></xdr:xfrm><a:graphic><a:graphicData uri="http://schemas.openxmlformats.org/drawingml/2006/chart"><c:chart xmlns:c="http://schemas.openxmlformats.org/drawingml/2006/chart" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships" r:id="rId2"/></a:graphicData></a:graphic></xdr:graphicFrame><xdr:clientData/>
  </xdr:twoCellAnchor>
  <xdr:twoCellAnchor>
    <xdr:from><xdr:col>8</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>30</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:from>
    <xdr:to><xdr:col>17</xdr:col><xdr:colOff>0</xdr:colOff><xdr:row>44</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:to>
    <xdr:graphicFrame macro=""><xdr:nvGraphicFramePr><xdr:cNvPr id="4" name="Gas Voltage Chart"/><xdr:cNvGraphicFramePr/></xdr:nvGraphicFramePr><xdr:xfrm><a:off x="0" y="0"/><a:ext cx="0" cy="0"/></xdr:xfrm><a:graphic><a:graphicData uri="http://schemas.openxmlformats.org/drawingml/2006/chart"><c:chart xmlns:c="http://schemas.openxmlformats.org/drawingml/2006/chart" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships" r:id="rId3"/></a:graphicData></a:graphic></xdr:graphicFrame><xdr:clientData/>
  </xdr:twoCellAnchor>
</xdr:wsDr>`;

  const stylesXml = `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<styleSheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">
  <numFmts count="2">
    <numFmt numFmtId="164" formatCode="0.0"/>
    <numFmt numFmtId="165" formatCode="0.00"/>
  </numFmts>
  <fonts count="10">
    <font><sz val="10"/><name val="Segoe UI"/></font>
    <font><b/><sz val="13"/><color rgb="FFFFFFFF"/><name val="Segoe UI"/></font>
    <font><b/><sz val="9.5"/><color rgb="FF1E293B"/><name val="Segoe UI"/></font>
    <font><b/><sz val="9.5"/><color rgb="FFFFFFFF"/><name val="Segoe UI"/></font>
    <font><sz val="10"/><color rgb="FF0F172A"/><name val="Consolas"/></font>
    <font><b/><sz val="10.5"/><color rgb="FF0369A1"/><name val="Segoe UI"/></font>
    <font><b/><sz val="10.5"/><color rgb="FF065F46"/><name val="Consolas"/></font>
    <font><b/><sz val="10.5"/><color rgb="FF92400E"/><name val="Consolas"/></font>
    <font><b/><sz val="10.5"/><color rgb="FF991B1B"/><name val="Consolas"/></font>
    <font><b/><sz val="10.5"/><color rgb="FF1E40AF"/><name val="Consolas"/></font>
  </fonts>
  <fills count="15">
    <fill><patternFill patternType="none"/></fill>
    <fill><patternFill patternType="gray125"/></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FF0F172A"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFE2E8F0"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FF0284C7"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFE0F2FE"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FF059669"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFD1FAE5"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFD97706"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFFEF3C7"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FF2563EB"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFDBEAFE"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FF1E293B"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFF8FAFC"/></patternFill></fill>
    <fill><patternFill patternType="solid"><fgColor rgb="FFFEE2E2"/></patternFill></fill>
  </fills>
  <borders count="3">
    <border><left/><right/><top/><bottom/><diagonal/></border>
    <border><left style="thin"><color rgb="FFCBD5E1"/></left><right style="thin"><color rgb="FFCBD5E1"/></right><top style="thin"><color rgb="FFCBD5E1"/></top><bottom style="thin"><color rgb="FFCBD5E1"/></bottom><diagonal/></border>
    <border><left style="thin"><color rgb="FF0284C7"/></left><right style="thin"><color rgb="FF0284C7"/></right><top style="medium"><color rgb="FF0284C7"/></top><bottom style="medium"><color rgb="FF0284C7"/></bottom><diagonal/></border>
  </borders>
  <cellStyleXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/></cellStyleXfs>
  <cellXfs count="27">
    <xf numFmtId="0" fontId="0" fillId="0" borderId="0" xfId="0"/>
    <xf numFmtId="0" fontId="1" fillId="2" borderId="0" xfId="0" applyFont="1" applyFill="1" applyAlignment="1"><alignment vertical="center"/></xf>
    <xf numFmtId="0" fontId="2" fillId="3" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="4" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="5" fillId="5" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="6" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="164" fontId="6" fillId="7" borderId="1" xfId="0" applyNumberFormat="1" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="8" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="164" fontId="7" fillId="9" borderId="1" xfId="0" applyNumberFormat="1" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="10" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="164" fontId="9" fillId="11" borderId="1" xfId="0" applyNumberFormat="1" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="12" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="4" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="6" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="8" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="3" fillId="10" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="4" fillId="0" borderId="1" xfId="0" applyFont="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="4" fillId="13" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="164" fontId="4" fillId="0" borderId="1" xfId="0" applyNumberFormat="1" applyFont="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="165" fontId="4" fillId="0" borderId="1" xfId="0" applyNumberFormat="1" applyFont="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="6" fillId="7" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="7" fillId="9" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="8" fillId="14" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="5" fillId="5" borderId="2" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="164" fontId="5" fillId="5" borderId="2" xfId="0" applyNumberFormat="1" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="165" fontId="5" fillId="5" borderId="2" xfId="0" applyNumberFormat="1" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment horizontal="center" vertical="center"/></xf>
    <xf numFmtId="0" fontId="2" fillId="13" borderId="1" xfId="0" applyFont="1" applyFill="1" applyBorder="1" applyAlignment="1"><alignment vertical="center"/></xf>
  </cellXfs>
  <cellStyles count="1"><cellStyle name="Normal" xfId="0" builtinId="0"/></cellStyles>
</styleSheet>`;

  const files = [
    {
      name: "[Content_Types].xml",
      content: `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
  <Default Extension="xml" ContentType="application/xml"/>
  <Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>
  <Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>
  <Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/>
  <Override PartName="/xl/drawings/drawing1.xml" ContentType="application/vnd.openxmlformats-officedocument.drawing+xml"/>
  <Override PartName="/xl/charts/chart1.xml" ContentType="application/vnd.openxmlformats-officedocument.drawingml.chart+xml"/>
  <Override PartName="/xl/charts/chart2.xml" ContentType="application/vnd.openxmlformats-officedocument.drawingml.chart+xml"/>
  <Override PartName="/xl/charts/chart3.xml" ContentType="application/vnd.openxmlformats-officedocument.drawingml.chart+xml"/>
</Types>`
    },
    {
      name: "_rels/.rels",
      content: `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/>
</Relationships>`
    },
    {
      name: "xl/workbook.xml",
      content: `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">
  <sheets><sheet name="${sheetName}" sheetId="1" r:id="rId1"/></sheets>
</workbook>`
    },
    {
      name: "xl/_rels/workbook.xml.rels",
      content: `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/>
  <Relationship Id="rId2" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/>
</Relationships>`
    },
    { name: "xl/styles.xml", content: stylesXml },
    { name: "xl/worksheets/sheet1.xml", content: sheet1Xml },
    {
      name: "xl/worksheets/_rels/sheet1.xml.rels",
      content: `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/drawing" Target="../drawings/drawing1.xml"/>
</Relationships>`
    },
    { name: "xl/drawings/drawing1.xml", content: drawing1Xml },
    {
      name: "xl/drawings/_rels/drawing1.xml.rels",
      content: `<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/chart" Target="../charts/chart1.xml"/>
  <Relationship Id="rId2" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/chart" Target="../charts/chart2.xml"/>
  <Relationship Id="rId3" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/chart" Target="../charts/chart3.xml"/>
</Relationships>`
    },
    { name: "xl/charts/chart1.xml", content: chart1Xml },
    { name: "xl/charts/chart2.xml", content: chart2Xml },
    { name: "xl/charts/chart3.xml", content: chart3Xml }
  ];

  const blob = await buildZipBlob(files);
  const cSec = parseInt(document.getElementById("logCompactSec").value, 10) || 0;
  const suffix = cSec > 0 ? `${cSec}s_compacted` : "all_readings";
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = `aerolab_sensor_logs_${suffix}.xlsx`;
  a.click();
  pushEvent("INFO", `Exported Excel report (${rows.length} rows + 3 graphs)`);
}

// ==================== HARDWARE COMMANDS & CUSTOM INTERVAL ====================
async function sendCmd(cmd, arg = "") {
  if (state.liveHw) {
    try {
      await fetch(`/api/cmd?c=${encodeURIComponent(cmd)}&v=${encodeURIComponent(arg)}`, { method: "POST" });
      if (cmd === "SYNC") setTimeout(fetchHardwareLogs, 450);
    } catch (e) {}
  }

  if (cmd === "CAL") {
    if (!state.liveHw) {
      state.r0Mv = state.mqMv;
      state.flags |= 0x20;
      state.level = 0;
    }
    pushEvent("INFO", `Clean-air baseline calibrated and saved at ${(state.mqMv/1000).toFixed(2)} V`);
  } else if (cmd === "MUTE") {
    state.muted = true;
    pushEvent("NOTICE", "Buzzer muted for 60 seconds");
  } else if (cmd === "SYNC") {
    if (!state.liveHw) appendSimLogRow();
    pushEvent("INFO", "Recorded immediate sensor reading to log history");
  } else if (cmd === "SDCHK") {
    pushEvent(state.sdState === 2 ? "INFO" : "NOTICE", "Checked SD memory card status");
  }
  renderDashboard();
}

function applyCustomInterval() {
  const rawVal = parseFloat(document.getElementById("inpIntervalVal").value);
  const unit   = document.getElementById("selIntervalUnit").value;
  if (!Number.isFinite(rawVal) || rawVal <= 0) return;

  let mult = 1;
  if (unit === "min") mult = 60;
  else if (unit === "hr") mult = 3600;

  let totalSec = Math.round(rawVal * mult);
  if (totalSec < 2) {
    totalSec = 2;
    document.getElementById("inpIntervalVal").value = "2";
  }
  if (totalSec > 604800) totalSec = 604800; // Max 7 days

  state.intervalSec = totalSec;
  sendCmd("INT", String(totalSec));
  pushEvent("INFO", `Logging & update interval changed to ${formatIntervalText(totalSec)}`);
  renderDashboard();
}

function quickIntervalPreset(val, unit) {
  document.getElementById("inpIntervalVal").value = String(val);
  document.getElementById("selIntervalUnit").value = unit;
  applyCustomInterval();
}

function resetAlarmLatch() {
  state.manualAlertActive = false;
  state.muted = false;
  sendCmd("MUTE");
  pushEvent("INFO", "Cleared active alarm banner and reset buzzer state");
  renderDashboard();
}

function syncBrowserTime() {
  const now = new Date();
  const ep = Math.floor(now.getTime() / 1000) - (now.getTimezoneOffset() * 60);
  state.unixTs = ep;
  sendCmd("TIME", String(ep));
  pushEvent("INFO", `System clock synced to ${fmtIso(ep)}`);
  renderDashboard();
}

function clearMirrorLogs() {
  if (state.liveHw) sendCmd("CLRLOG");
  state.logs = [];
  renderLogTable();
  renderDashboard();
  pushEvent("NOTICE", "Cleared wireless log table history");
}

// ==================== OFFLINE SIMULATOR & LIVE HARDWARE POLLING ====================
let simGasBoost = 0;
let simTick = 0;

function simInjectGas() {
  simGasBoost = 980;
  state.muted = false;
  pushEvent("NOTICE", "Simulated gas vapor test near MQ-135 sensor");
}

function simInjectManualAlert() {
  state.extTrips++;
  state.manualAlertActive = true;
  state.muted = false;
  pushEvent("ALARM", "Manual emergency button pressed — alert triggered");
  renderDashboard();
}

function simToggleSdCard() {
  state.sdState = (state.sdState === 2) ? 1 : 2;
  if (state.sdState === 1) {
    state.flags |= 0x04;
    pushEvent("NOTICE", "SD memory card removed — switched to backup memory");
  } else {
    state.flags &= ~0x04;
    pushEvent("INFO", "SD memory card inserted and ready");
  }
  renderDashboard();
}

function appendSimLogRow() {
  state.spiSeq++;
  const peak = Math.min(500, state.aqi + Math.round(Math.random() * 6));
  state.logs.push({
    seq: state.spiSeq,
    unixTs: state.unixTs,
    datetime: fmtIso(state.unixTs),
    avgAqi: state.aqi,
    peakAqi: peak,
    mqMv: state.mqMv,
    r0Mv: state.r0Mv,
    tempC: state.tempC,
    rhPct: state.rhPct,
    state: levelName(state.level)
  });
  if (state.logs.length > 600) state.logs.shift();
  renderLogTable();
}

(function seedInitialHistory() {
  const localNow = Math.floor(Date.now() / 1000) - (new Date().getTimezoneOffset() * 60);
  const baseTs = localNow - 600;
  state.unixTs = localNow;
  for (let i = 0; i < 60; i++) {
    const spike = (i >= 24 && i <= 33) ? Math.sin(((i - 23) / 11) * Math.PI) * 860 : 0;
    state.historyMq.push(Math.round(742 + spike + (Math.random() - 0.5) * 14));
    state.historyTemp.push(26.4 + Math.sin(i / 9) * 0.25);
    state.historyRh.push(58.0 + Math.cos(i / 11) * 0.6);
  }
  for (let k = 1; k <= 12; k++) {
    const isSpike = (k === 8 || k === 9);
    const mq = isSpike ? (k === 9 ? 1380 : 960) : (742 + (k % 3) * 6);
    const aqi = isSpike ? (k === 9 ? 138 : 76) : (30 + (k % 4));
    const st  = isSpike ? (k === 9 ? "POOR" : "ELEVATED") : "GOOD";
    state.spiSeq = k;
    state.logs.push({
      seq: k,
      unixTs: baseTs + k * 50,
      datetime: fmtIso(baseTs + k * 50),
      avgAqi: aqi,
      peakAqi: aqi + (isSpike ? 14 : 4),
      mqMv: mq,
      r0Mv: 740,
      tempC: 26.4 + (k % 3) * 0.1,
      rhPct: 58.1 + (k % 2) * 0.2,
      state: st
    });
  }
  pushEvent("INFO", "System ready — hover cursor over any [?] badge for plain-English help");
  renderDashboard();
})();

async function pollHardwareOrSimulate() {
  try {
    const ctrl = new AbortController();
    const timer = setTimeout(() => ctrl.abort(), 750);
    const res = await fetch("/api/telemetry", { signal: ctrl.signal, cache: "no-store" });
    clearTimeout(timer);
    if (res.ok) {
      const d = await res.json();
      if (!state.liveHw) {
        state.liveHw = true;
        document.getElementById("ftrSource").textContent = "LIVE WI-FI MONITOR (192.168.4.1)";
        document.getElementById("simControls").style.display = "none";
        pushEvent("INFO", "Connected to live wireless monitor (192.168.4.1)");
        fetchHardwareLogs();
      }
      state.unixTs = safeNum(d.ts, state.unixTs);
      state.aqi    = safeNum(d.aqi, 0);
      state.mqMv   = safeNum(d.mq_mv, 740);
      state.r0Mv   = safeNum(d.r0_mv, 740);
      state.tempC  = safeNum(d.temp_c, 26.5);
      state.rhPct  = safeNum(d.rh_pct, 58.0);
      state.level  = safeNum(d.level, 0);
      state.sdState= safeNum(d.sd_state, 2);
      state.flags  = safeNum(d.flags, 0x20);
      if (d.interval_sec && d.interval_sec >= 2) {
        state.intervalSec = safeNum(d.interval_sec, 60);
      } else if (typeof d.demo_fast === "boolean") {
        state.intervalSec = d.demo_fast ? 5 : 60;
      }
      state.muted  = !!d.muted;
      state.manualAlertActive = !!d.manual_alert;
      if (d.spi_seq !== state.spiSeq) {
        state.spiSeq = safeNum(d.spi_seq, state.spiSeq);
        fetchHardwareLogs();
      }
      state.spiCrcErrors = safeNum(d.spi_crc_err, 0);
      state.extTrips     = safeNum(d.ext_trips, 0);

      state.historyMq.push(state.mqMv); if (state.historyMq.length > 60) state.historyMq.shift();
      state.historyTemp.push(state.tempC); if (state.historyTemp.length > 60) state.historyTemp.shift();
      state.historyRh.push(state.rhPct); if (state.historyRh.length > 60) state.historyRh.shift();
      renderDashboard();
      return;
    }
  } catch (e) {}

  state.liveHw = false;
  document.getElementById("ftrSource").textContent = "OFFLINE PREVIEW MODE (JOIN WIFI 'AeroLab-Monitor' FOR LIVE DATA)";
  simTick++;
  state.unixTs++;
  if (simGasBoost > 6) simGasBoost *= 0.84; else simGasBoost = 0;

  state.mqMv = Math.round(state.r0Mv + 10 + simGasBoost + (Math.random() - 0.5) * 14);
  state.tempC = 26.5 + Math.sin(simTick / 15) * 0.2;
  state.rhPct = 58.2 + Math.cos(simTick / 18) * 0.4;

  const vRat = state.mqMv / Math.max(120, state.r0Mv);
  const prevLvl = state.level;
  if (vRat >= state.critRatio) { state.level = 3; state.aqi = Math.min(420, Math.round(155 + (vRat - state.critRatio) * 130)); }
  else if (vRat >= state.poorRatio) { state.level = 2; state.aqi = Math.round(101 + ((vRat - state.poorRatio)/(state.critRatio - state.poorRatio)) * 49); }
  else if (vRat >= state.elevRatio) { state.level = 1; state.aqi = Math.round(51 + ((vRat - state.elevRatio)/(state.poorRatio - state.elevRatio)) * 49); }
  else { state.level = 0; state.aqi = Math.round(Math.min(50, vRat * 31)); }

  if (state.level !== prevLvl) {
    pushEvent(state.level >= 2 ? "ALARM" : (state.level === 1 ? "NOTICE" : "INFO"),
      `Air status changed from ${levelName(prevLvl)} to ${levelName(state.level)} (${(state.mqMv/1000).toFixed(2)} V)`);
  }

  state.historyMq.push(state.mqMv); if (state.historyMq.length > 60) state.historyMq.shift();
  state.historyTemp.push(state.tempC); if (state.historyTemp.length > 60) state.historyTemp.shift();
  state.historyRh.push(state.rhPct); if (state.historyRh.length > 60) state.historyRh.shift();

  const period = Math.max(2, state.intervalSec);
  if (simTick % period === 0) appendSimLogRow();

  renderDashboard();
}

async function fetchHardwareLogs() {
  if (!state.liveHw) return;
  try {
    const r = await fetch("/logs.csv", { cache: "no-store" });
    if (!r.ok) return;
    const txt = await r.text();
    const lines = txt.trim().split("\n").slice(1);
    const parsed = [];
    lines.forEach(l => {
      if (!l || l.length < 8) return;
      const p = l.split(",");
      if (p.length < 10) return;
      const ts = parseInt(p[1], 10);
      if (!Number.isFinite(ts) || ts <= 0) return;
      const rawT = parseFloat(p[7]);
      const rawH = parseFloat(p[8]);
      parsed.push({
        seq: safeNum(parseInt(p[0], 10), parsed.length + 1),
        unixTs: ts,
        datetime: (p[2] || "").trim() || fmtIso(ts),
        avgAqi: Math.max(0, safeNum(parseInt(p[3], 10), 0)),
        peakAqi: Math.max(0, safeNum(parseInt(p[4], 10), 0)),
        mqMv: Math.max(0, safeNum(parseInt(p[5], 10), 0)),
        r0Mv: Math.max(120, safeNum(parseInt(p[6], 10), 740)),
        tempC: (Number.isFinite(rawT) && rawT > -40) ? rawT : 26.5,
        rhPct: (Number.isFinite(rawH) && rawH >= 0) ? rawH : 58.0,
        state: ["GOOD","ELEVATED","POOR","CRITICAL"].includes((p[9] || "").trim()) ? p[9].trim() : "GOOD"
      });
    });
    state.logs = parsed;
    renderLogTable();
  } catch (e) {}
}

setInterval(pollHardwareOrSimulate, 1000);
</script>
</body>
</html>
)AEROLAB_HTML";
