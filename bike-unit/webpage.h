// Web page shown by the ESP32
#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Smart Helmet — Command Center</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Share+Tech+Mono&family=Orbitron:wght@400;700;900&display=swap');
  :root {
    --bg:      #080a0d;
    --surf:    #0c0f14;
    --card:    #111620;
    --border:  #1a2030;
    --border2: #222840;
    --green:   #10d98a;
    --green-d: #052e1e;
    --red:     #ef4444;
    --red-d:   #2d0a0a;
    --amber:   #f59e0b;
    --amber-d: #2d1a00;
    --blue:    #38bdf8;
    --blue-d:  #071a2e;
    --purple:  #7c3aed;
    --text:    #c8d4e8;
    --muted:   #3a4560;
    --muted2:  #5a6880;
    --mono:    'Share Tech Mono', monospace;
    --orb:     'Orbitron', monospace;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body { font-family: var(--mono); background: var(--bg); color: var(--text); min-height: 100vh; overflow-x: hidden; }
  body::after {
    content: ''; position: fixed; inset: 0;
    background: repeating-linear-gradient(0deg, transparent, transparent 3px, rgba(0,0,0,0.05) 3px, rgba(0,0,0,0.05) 4px);
    pointer-events: none; z-index: 9999;
  }

  /* HEADER */
  header {
    display: flex; align-items: center; justify-content: space-between;
    padding: 14px 28px; background: var(--surf);
    border-bottom: 1px solid var(--border); position: relative;
  }
  header::after {
    content: ''; position: absolute; bottom: 0; left: 0; right: 0; height: 1px;
    background: linear-gradient(90deg, transparent, rgba(245,158,11,0.4), transparent);
  }
  .logo { display: flex; align-items: center; gap: 14px; }
  .logo-icon {
    width: 42px; height: 42px;
    background: linear-gradient(135deg, #b45309, #f59e0b);
    border-radius: 8px; display: flex; align-items: center; justify-content: center;
    font-size: 20px; box-shadow: 0 0 16px rgba(245,158,11,0.3);
  }
  .logo-text { font-family: var(--orb); font-size: 0.95rem; font-weight: 700; letter-spacing: 3px; color: #fff; }
  .logo-sub  { font-size: 0.62rem; color: var(--amber); letter-spacing: 2px; margin-top: 2px; }
  .header-right { display: flex; align-items: center; gap: 16px; }
  .uptime { font-size: 0.7rem; color: var(--muted2); letter-spacing: 1px; }
  .ws-pill {
    display: flex; align-items: center; gap: 7px;
    padding: 5px 14px; border-radius: 20px; border: 1px solid;
    font-size: 0.68rem; letter-spacing: 1px; transition: all 0.3s;
  }
  .ws-pill.conn { border-color: var(--green); background: rgba(16,217,138,0.07); color: var(--green); }
  .ws-pill.disc { border-color: var(--red);   background: rgba(239,68,68,0.07);  color: var(--red); }
  .ws-dot { width: 7px; height: 7px; border-radius: 50%; background: currentColor; animation: blink 1.2s ease infinite; }
  .ws-pill.disc .ws-dot { animation: none; }
  @keyframes blink { 0%,100%{opacity:1} 50%{opacity:0.2} }

  /* ALERT BANNERS */
  .alert-strip {
    display: none; padding: 11px 28px;
    border-bottom: 1px solid;
    animation: alertFlash 0.8s ease infinite alternate;
  }
  .alert-strip.show { display: flex; align-items: center; gap: 14px; }
  .alert-strip.theft  { background: rgba(124,58,237,0.15); border-color: var(--purple); }
  .alert-strip.danger { background: rgba(239,68,68,0.15);  border-color: var(--red); }
  .alert-strip.warn   { background: rgba(245,158,11,0.12); border-color: var(--amber); }
  @keyframes alertFlash { from{opacity:0.85} to{opacity:1} }
  .alert-ico { font-size: 1.1rem; animation: wiggle 0.4s ease infinite alternate; }
  @keyframes wiggle { from{transform:rotate(-10deg)} to{transform:rotate(10deg)} }
  .alert-badge {
    font-family: var(--orb); font-size: 0.62rem; letter-spacing: 2px;
    padding: 2px 10px; border-radius: 3px; flex-shrink: 0;
  }
  .badge-theft  { background: rgba(124,58,237,0.25); color: #c4b5fd; border: 1px solid var(--purple); }
  .badge-danger { background: rgba(239,68,68,0.2);   color: #fca5a5; border: 1px solid var(--red); }
  .badge-warn   { background: rgba(245,158,11,0.2);  color: #fde68a; border: 1px solid var(--amber); }
  .alert-msg-text { font-size: 0.75rem; letter-spacing: 1px; flex: 1; }
  .theft  .alert-msg-text { color: #c4b5fd; }
  .danger .alert-msg-text { color: #fca5a5; }
  .warn   .alert-msg-text { color: #fde68a; }
  .alert-close {
    background: transparent; border: 1px solid rgba(255,255,255,0.15);
    color: var(--muted2); padding: 3px 10px; border-radius: 4px;
    font-family: var(--mono); font-size: 0.6rem; cursor: pointer; letter-spacing: 1px;
  }
  .alert-close:hover { background: rgba(255,255,255,0.06); }

  /* MAIN */
  main { padding: 20px 28px; display: flex; flex-direction: column; gap: 16px; max-width: 1400px; margin: 0 auto; }

  /* BUZZER BANNER */
  #buzzerBanner {
    display: none;
    background: var(--card);
    border: 1px solid var(--red);
    border-radius: 8px;
    padding: 14px 20px;
    align-items: center;
    gap: 16px;
    animation: buzzerPulse 0.5s ease infinite alternate;
  }
  #buzzerBanner.show { display: flex; }
  @keyframes buzzerPulse {
    from { border-color: rgba(239,68,68,0.5); box-shadow: 0 0 8px rgba(239,68,68,0.1); }
    to   { border-color: var(--red);           box-shadow: 0 0 20px rgba(239,68,68,0.35); }
  }
  .buzzer-icon { font-size: 1.4rem; animation: shake 0.3s ease infinite alternate; }
  @keyframes shake { from{transform:translateX(-3px)} to{transform:translateX(3px)} }
  .buzzer-waves {
    display: flex; align-items: center; gap: 3px;
  }
  .wave-bar {
    width: 4px; border-radius: 2px; background: var(--red);
    animation: waveAnim 0.4s ease infinite alternate;
  }
  .wave-bar:nth-child(1){ height:8px;  animation-delay:0s; }
  .wave-bar:nth-child(2){ height:14px; animation-delay:0.08s; }
  .wave-bar:nth-child(3){ height:20px; animation-delay:0.16s; }
  .wave-bar:nth-child(4){ height:14px; animation-delay:0.24s; }
  .wave-bar:nth-child(5){ height:8px;  animation-delay:0.32s; }
  @keyframes waveAnim { from{opacity:0.3;transform:scaleY(0.6)} to{opacity:1;transform:scaleY(1)} }
  .buzzer-info { flex: 1; }
  .buzzer-title {
    font-family: var(--orb); font-size: 0.78rem; font-weight: 700;
    color: var(--red); letter-spacing: 2px; margin-bottom: 3px;
  }
  .buzzer-reason { font-size: 0.65rem; color: var(--muted2); letter-spacing: 1px; }
  .stop-btn {
    display: flex; align-items: center; gap: 8px;
    padding: 10px 22px; border-radius: 6px;
    background: rgba(239,68,68,0.12);
    border: 1px solid var(--red);
    color: var(--red);
    font-family: var(--orb); font-size: 0.72rem; font-weight: 700;
    letter-spacing: 2px; cursor: pointer;
    transition: all 0.2s;
    animation: btnPulse 0.8s ease infinite alternate;
  }
  .stop-btn:hover { background: rgba(239,68,68,0.25); box-shadow: 0 0 14px rgba(239,68,68,0.4); }
  @keyframes btnPulse {
    from { box-shadow: 0 0 4px rgba(239,68,68,0.2); }
    to   { box-shadow: 0 0 16px rgba(239,68,68,0.5); }
  }
  .stop-btn-icon { font-size: 1rem; }

  /* WEAR COUNTDOWN */
  #wearCountBar {
    display: none;
    background: var(--card); border: 1px solid rgba(245,158,11,0.4);
    border-radius: 8px; padding: 14px 20px;
  }
  #wearCountBar.show { display: block; }
  .wcb-top { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
  .wcb-label { font-size: 0.65rem; color: var(--amber); letter-spacing: 2px; text-transform: uppercase; }
  .wcb-timer { font-family: var(--orb); font-size: 1rem; color: var(--amber); font-weight: 700; }
  .wcb-track { height: 8px; background: var(--border); border-radius: 4px; overflow: hidden; }
  .wcb-fill  { height: 100%; border-radius: 4px; transition: width 0.25s linear, background 0.3s; background: var(--amber); }

  /* STATUS CARDS */
  .cards-row { display: grid; grid-template-columns: repeat(5, 1fr); gap: 12px; }
  .stat-card {
    background: var(--card); border: 1px solid var(--border);
    border-radius: 8px; padding: 16px 18px 14px;
    position: relative; overflow: hidden; transition: border-color 0.3s;
  }
  .stat-card::before {
    content: ''; position: absolute; top: 0; left: 0; right: 0; height: 2px;
    background: var(--accent, var(--border)); transition: background 0.3s;
  }
  .stat-card.c-red    { border-color: rgba(239,68,68,0.35);  --accent: var(--red);    }
  .stat-card.c-green  { border-color: rgba(16,217,138,0.35); --accent: var(--green);  }
  .stat-card.c-amber  { border-color: rgba(245,158,11,0.35); --accent: var(--amber);  }
  .stat-card.c-purple { border-color: rgba(124,58,237,0.4);  --accent: var(--purple); }
  .stat-card.c-muted  { border-color: var(--border); --accent: var(--muted); }
  .stat-label { font-size: 0.55rem; letter-spacing: 3px; color: var(--muted2); text-transform: uppercase; margin-bottom: 12px; }
  .stat-label::before { content: '// '; color: var(--muted); }
  .stat-val {
    font-family: var(--orb); font-size: 1.5rem; font-weight: 700;
    line-height: 1; margin-bottom: 6px; transition: color 0.3s; letter-spacing: 1px;
  }
  .val-red    { color: var(--red);    text-shadow: 0 0 16px rgba(239,68,68,0.4); }
  .val-green  { color: var(--green);  text-shadow: 0 0 16px rgba(16,217,138,0.4); }
  .val-amber  { color: var(--amber);  text-shadow: 0 0 16px rgba(245,158,11,0.4); }
  .val-purple { color: #a78bfa;       text-shadow: 0 0 16px rgba(124,58,237,0.5); }
  .val-muted  { color: var(--muted2); }
  .stat-sub   { font-size: 0.56rem; letter-spacing: 2px; color: var(--muted2); text-transform: uppercase; line-height: 1.4; }

  /* BOTTOM ROW */
  .bottom-row { display: grid; grid-template-columns: 1fr 370px; gap: 14px; align-items: start; }

  /* IR PANEL */
  .ir-panel {
    background: var(--card); border: 1px solid var(--border);
    border-radius: 8px; padding: 18px 20px;
    display: flex; flex-direction: column; gap: 16px;
  }
  .panel-hdr {
    font-size: 0.6rem; letter-spacing: 3px; color: var(--muted2); text-transform: uppercase;
    padding-bottom: 10px; border-bottom: 1px solid var(--border);
    display: flex; align-items: center; gap: 10px;
  }
  .panel-hdr::after { content: ''; flex: 1; height: 1px; background: linear-gradient(90deg, var(--border), transparent); }
  .ir-main { display: flex; align-items: center; gap: 24px; }
  .ir-orb {
    width: 80px; height: 80px; border-radius: 50%;
    border: 2px solid var(--border2); flex-shrink: 0;
    display: flex; align-items: center; justify-content: center;
    font-size: 2.2rem; transition: all 0.4s;
  }
  .orb-offline { border-color: var(--red);   box-shadow: 0 0 16px rgba(239,68,68,0.25); }
  .orb-clear   { border-color: var(--amber); box-shadow: 0 0 20px rgba(245,158,11,0.3); }
  .orb-detect  { border-color: var(--amber); box-shadow: 0 0 24px rgba(245,158,11,0.45); animation: orbPulse 0.7s ease infinite alternate; }
  .orb-worn    { border-color: var(--green); box-shadow: 0 0 28px rgba(16,217,138,0.6);  animation: wornPulse 2s ease infinite alternate; }
  @keyframes orbPulse  { from{box-shadow:0 0 14px rgba(245,158,11,0.3)} to{box-shadow:0 0 32px rgba(245,158,11,0.6)} }
  @keyframes wornPulse { from{box-shadow:0 0 18px rgba(16,217,138,0.4)} to{box-shadow:0 0 36px rgba(16,217,138,0.7)} }
  .ir-info { flex: 1; }
  .ir-status-txt { font-family: var(--orb); font-size: 1.1rem; font-weight: 700; margin-bottom: 6px; transition: color 0.3s; }
  .s-offline { color: var(--red); }
  .s-clear   { color: var(--amber); }
  .s-detect  { color: var(--green); }
  .ir-desc { font-size: 0.65rem; color: var(--muted2); letter-spacing: 1px; margin-bottom: 12px; }
  .ir-bar-row { display: flex; align-items: center; gap: 8px; }
  .bar-lbl { font-size: 0.55rem; color: var(--muted2); letter-spacing: 1px; }
  .bar-track { flex: 1; height: 6px; background: var(--border); border-radius: 3px; overflow: hidden; }
  .bar-fill  { height: 100%; border-radius: 3px; transition: width 0.5s ease, background 0.3s; }
  .hist-hdr  { font-size: 0.58rem; letter-spacing: 3px; color: var(--muted2); text-transform: uppercase; }
  .hist-ticks { display: flex; gap: 4px; flex-wrap: wrap; margin-top: 8px; }
  .tick { width: 14px; height: 22px; border-radius: 3px; transition: background 0.3s; }

  /* CONNECTION PANEL */
  .conn-panel {
    background: var(--card); border: 1px solid var(--border);
    border-radius: 8px; padding: 18px 20px;
  }
  .conn-section { padding: 12px 0; border-bottom: 1px solid var(--border); }
  .conn-section:last-child { border-bottom: none; padding-bottom: 0; }
  .conn-section:first-child { padding-top: 0; }
  .conn-row { display: flex; justify-content: space-between; align-items: center; margin-bottom: 6px; }
  .conn-lbl { font-size: 0.6rem; color: var(--muted2); letter-spacing: 1px; }
  .conn-val { font-family: var(--mono); font-size: 0.72rem; color: var(--text); }
  .conn-bar-track { height: 5px; background: var(--border); border-radius: 3px; overflow: hidden; margin-bottom: 10px; }
  .conn-bar-fill  { height: 100%; border-radius: 3px; transition: width 0.5s ease; }
  .fill-green { background: linear-gradient(90deg, var(--green-d), var(--green)); }
  .fill-amber { background: linear-gradient(90deg, var(--amber-d), var(--amber)); }
  .fill-blue  { background: linear-gradient(90deg, var(--blue-d),  var(--blue)); }
  .hb-row  { display: flex; align-items: center; gap: 8px; }
  .hb-lbl  { font-size: 0.58rem; color: var(--muted2); letter-spacing: 1px; width: 20px; }
  .hb-bars { display: flex; align-items: flex-end; gap: 3px; height: 26px; }
  .hb-bar  { width: 5px; border-radius: 2px; }
  .info-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px 16px; margin-top: 10px; }
  .info-cell-lbl { font-size: 0.55rem; color: var(--muted2); letter-spacing: 1px; margin-bottom: 3px; text-transform: uppercase; }
  .info-cell-val { font-family: var(--orb); font-size: 1rem; font-weight: 700; }
  .val-lg-red   { color: var(--red);   font-size: 1.15rem; }
  .val-lg-white { color: var(--text);  font-size: 1.05rem; }
  .val-sm       { font-family: var(--mono); font-size: 0.68rem; color: var(--text); }

  /* LOG */
  .log-panel { background: var(--card); border: 1px solid var(--border); border-radius: 8px; padding: 16px 20px; }
  .log-entries { max-height: 160px; overflow-y: auto; margin-top: 10px; display: flex; flex-direction: column; gap: 2px; }
  .log-entries::-webkit-scrollbar { width: 4px; }
  .log-entries::-webkit-scrollbar-thumb { background: var(--border); border-radius: 2px; }
  .log-entry { display: flex; align-items: baseline; gap: 10px; padding: 5px 8px; border-radius: 4px; font-size: 0.75rem; animation: fadeIn 0.3s ease; }
  @keyframes fadeIn { from{opacity:0;transform:translateX(-6px)} to{opacity:1;transform:translateX(0)} }
  .log-time { font-size: 0.6rem; color: var(--muted2); flex-shrink: 0; }
  .log-msg  { color: var(--text); flex: 1; }
  .log-entry.is-theft .log-msg { color: #c4b5fd; font-weight: 600; }
  .log-entry.is-alert .log-msg { color: #fca5a5; font-weight: 600; }
  .log-entry.is-warn  .log-msg { color: #fde68a; }
  .log-entry.is-ok    .log-msg { color: var(--green); }
  .log-entry.is-info  .log-msg { color: var(--blue); }
  .log-tag { font-size: 0.56rem; padding: 1px 6px; border-radius: 3px; flex-shrink: 0; letter-spacing: 1px; }
  .tag-theft { background: rgba(124,58,237,0.2);  color: #c4b5fd; border: 1px solid rgba(124,58,237,0.4); }
  .tag-alert { background: rgba(239,68,68,0.15);  color: var(--red);   border: 1px solid rgba(239,68,68,0.3); }
  .tag-warn  { background: rgba(245,158,11,0.15); color: var(--amber); border: 1px solid rgba(245,158,11,0.3); }
  .tag-ok    { background: rgba(16,217,138,0.1);  color: var(--green); border: 1px solid rgba(16,217,138,0.2); }
  .tag-info  { background: rgba(56,189,248,0.1);  color: var(--blue);  border: 1px solid rgba(56,189,248,0.2); }
  .tag-sys   { background: rgba(255,255,255,0.04); color: var(--muted2); border: 1px solid var(--border); }

  @media(max-width:1100px){ .cards-row{ grid-template-columns:repeat(3,1fr); } }
  @media(max-width:800px) { .cards-row{ grid-template-columns:1fr 1fr; } .bottom-row{ grid-template-columns:1fr; } }
  @media(max-width:480px) { .cards-row{ grid-template-columns:1fr; } main{ padding:12px; } }
</style>
</head>
<body>

<header>
  <div class="logo">
    <div class="logo-icon">&#127949;</div>
    <div>
      <div class="logo-text">SMART HELMET</div>
      <div class="logo-sub">Command Center v2.1</div>
    </div>
  </div>
  <div class="header-right">
    <span class="uptime" id="uptimeLbl">UP: 00:00:00</span>
    <div class="ws-pill disc" id="wsPill">
      <span class="ws-dot"></span>
      <span id="wsText">CONNECTING</span>
    </div>
  </div>
</header>

<!-- THEFT ALERT -->
<div class="alert-strip theft" id="theftAlert">
  <span class="alert-ico">&#128274;</span>
  <span class="alert-badge badge-theft">THEFT DETECTED</span>
  <span class="alert-msg-text" id="theftMsg">HELMET DISCONNECTED WHILE BIKE IS OFF</span>
  <button class="alert-close" onclick="this.parentElement.classList.remove('show')">DISMISS</button>
</div>

<!-- DANGER ALERT -->
<div class="alert-strip danger" id="dangerAlert">
  <span class="alert-ico">&#9888;&#65039;</span>
  <span class="alert-badge badge-danger">SAFETY ALERT</span>
  <span class="alert-msg-text" id="dangerMsg"></span>
  <button class="alert-close" onclick="this.parentElement.classList.remove('show')">DISMISS</button>
</div>

<!-- WARN ALERT -->
<div class="alert-strip warn" id="warnAlert">
  <span class="alert-ico">&#128683;</span>
  <span class="alert-badge badge-warn">WARNING</span>
  <span class="alert-msg-text" id="warnMsg"></span>
  <button class="alert-close" onclick="this.parentElement.classList.remove('show')">DISMISS</button>
</div>

<main>

  <!-- BUZZER ACTIVE BANNER -->
  <div id="buzzerBanner">
    <span class="buzzer-icon">&#128266;</span>
    <div class="buzzer-waves">
      <div class="wave-bar"></div>
      <div class="wave-bar"></div>
      <div class="wave-bar"></div>
      <div class="wave-bar"></div>
      <div class="wave-bar"></div>
    </div>
    <div class="buzzer-info">
      <div class="buzzer-title">BUZZER ACTIVE</div>
      <div class="buzzer-reason" id="buzzerReason">Alert triggered</div>
    </div>
    <button class="stop-btn" onclick="stopBuzzer()">
      <span class="stop-btn-icon">&#9646;&#9646;</span>
      STOP BUZZER
    </button>
  </div>

  <!-- WEAR COUNTDOWN -->
  <div id="wearCountBar">
    <div class="wcb-top">
      <span class="wcb-label">&#9888; Waiting for rider to wear helmet...</span>
      <span class="wcb-timer" id="wcbTimer">10s</span>
    </div>
    <div class="wcb-track">
      <div class="wcb-fill" id="wcbFill" style="width:100%"></div>
    </div>
  </div>

  <!-- STATUS CARDS -->
  <div class="cards-row">
    <div class="stat-card c-red" id="cardBike">
      <div class="stat-label">BIKE STATUS</div>
      <div class="stat-val val-red" id="bikeVal">OFF</div>
      <div class="stat-sub" id="bikeSub">KEY SWITCH OPEN</div>
    </div>
    <div class="stat-card c-red" id="cardHelmet">
      <div class="stat-label">HELMET UNIT</div>
      <div class="stat-val val-red" id="helmetVal">OFFLINE</div>
      <div class="stat-sub" id="helmetSub">NO HEARTBEAT</div>
    </div>
    <div class="stat-card c-muted" id="cardIR">
      <div class="stat-label">IR / HELMET WORN</div>
      <div class="stat-val val-muted" id="irVal">UNKNOWN</div>
      <div class="stat-sub" id="irSub">HELMET OFFLINE</div>
    </div>
    <div class="stat-card c-muted" id="cardSafety">
      <div class="stat-label">RIDER SAFETY</div>
      <div class="stat-val val-muted" id="safetyVal">&#8212;</div>
      <div class="stat-sub" id="safetySub">BIKE IS OFF</div>
    </div>
    <div class="stat-card c-red" id="cardHB">
      <div class="stat-label">LAST HEARTBEAT</div>
      <div class="stat-val val-red" id="hbVal">LOST</div>
      <div class="stat-sub" id="hbSub">TIMEOUT &gt; 6s</div>
    </div>
  </div>

  <!-- BOTTOM ROW -->
  <div class="bottom-row">

    <!-- IR PANEL -->
    <div class="ir-panel">
      <div class="panel-hdr">HELMET WEAR DETECTION (IR SENSOR)</div>
      <div class="ir-main">
        <div class="ir-orb orb-offline" id="irOrb">&#128308;</div>
        <div class="ir-info">
          <div class="ir-status-txt s-offline" id="irStatusTxt">OFFLINE</div>
          <div class="ir-desc" id="irDesc">Helmet IR sensor &middot; Detects if rider has worn helmet</div>
          <div class="ir-bar-row">
            <span class="bar-lbl">NOT WORN</span>
            <div class="bar-track">
              <div class="bar-fill" id="irBarFill" style="width:0%;background:var(--muted);"></div>
            </div>
            <span class="bar-lbl">WORN</span>
          </div>
        </div>
      </div>
      <div class="hist-hdr">WEAR HISTORY (LAST 30)</div>
      <div class="hist-ticks" id="histTicks"></div>
    </div>

    <!-- CONNECTION PANEL -->
    <div class="conn-panel">
      <div class="panel-hdr">CONNECTION INFO</div>
      <div class="conn-section">
        <div class="conn-row"><span class="conn-lbl">Signal</span><span class="conn-val" id="sigVal">&#8212;</span></div>
        <div class="conn-bar-track"><div class="conn-bar-fill fill-green" id="sigBar" style="width:0%"></div></div>
        <div class="conn-row"><span class="conn-lbl">Latency</span><span class="conn-val" id="latVal">&#8212;</span></div>
        <div class="conn-bar-track"><div class="conn-bar-fill fill-amber" id="latBar" style="width:0%"></div></div>
        <div class="conn-row"><span class="conn-lbl">Uptime</span><span class="conn-val" id="connUptimeVal">&#8212;</span></div>
        <div class="conn-bar-track" style="margin-bottom:0">
          <div class="conn-bar-fill fill-blue" id="connUptimeBar" style="width:0%"></div>
        </div>
      </div>
      <div class="conn-section">
        <div class="panel-hdr" style="border:none;padding:0;margin-bottom:10px;">HEARTBEAT</div>
        <div class="hb-row">
          <span class="hb-lbl">HB</span>
          <div class="hb-bars" id="hbBars"></div>
        </div>
      </div>
      <div class="conn-section">
        <div class="info-grid">
          <div><div class="info-cell-lbl">HB Interval</div><div class="info-cell-val val-lg-white">2.0s</div></div>
          <div><div class="info-cell-lbl">Timeout</div><div class="info-cell-val val-lg-red">6.0s</div></div>
          <div><div class="info-cell-lbl">IP (Helmet)</div><div class="info-cell-val val-sm" id="helmetIP">&#8212;</div></div>
          <div><div class="info-cell-lbl">Master IP</div><div class="info-cell-val val-sm">192.168.4.1</div></div>
        </div>
      </div>
    </div>
  </div>

  <!-- EVENT LOG -->
  <div class="log-panel">
    <div class="panel-hdr">EVENT LOG</div>
    <div class="log-entries" id="logEntries"></div>
  </div>

</main>

<script>
  var irHist=[], hbTimes=[], helmetStart=null, uptimeStart=Date.now();
  var wearTimerHandle=null, wearRemaining=10;
  var ws;
  for(var i=0;i<12;i++) irHist.push(false);

  function fmtTime(s){
    return String(Math.floor(s/3600)).padStart(2,'0')+':'+
           String(Math.floor((s%3600)/60)).padStart(2,'0')+':'+
           String(s%60).padStart(2,'0');
  }
  function $(id){ return document.getElementById(id); }

  setInterval(function(){
    $('uptimeLbl').textContent='UP: '+fmtTime(Math.floor((Date.now()-uptimeStart)/1000));
  },1000);

  function renderTicks(){
    var h='';
    for(var i=0;i<irHist.length;i++)
      h+='<div class="tick" style="background:'+(irHist[i]?'var(--green)':'rgba(239,68,68,0.3)')+'"></div>';
    $('histTicks').innerHTML=h;
  }
  renderTicks();

  function renderHB(conn){
    var h='',n=12,arr=hbTimes.slice(-n);
    while(arr.length<n) arr.unshift(0);
    for(var i=0;i<arr.length;i++){
      var ht=arr[i]?(8+Math.floor(Math.random()*16)):4;
      var op=conn?(0.2+(i/n)*0.8):0.2;
      var c=conn?'var(--green)':'var(--muted)';
      h+='<div class="hb-bar" style="height:'+ht+'px;opacity:'+op+';background:'+c+';"></div>';
    }
    $('hbBars').innerHTML=h;
  }
  renderHB(false);

  function addLog(msg,type){
    type=type||'sys';
    var el=$('logEntries'), d=document.createElement('div');
    d.className='log-entry is-'+type;
    var t=new Date().toLocaleTimeString();
    var tags={theft:'THEFT',alert:'ALERT',warn:'WARN',ok:'OK',info:'INFO',sys:'SYS'};
    var tc={theft:'tag-theft',alert:'tag-alert',warn:'tag-warn',ok:'tag-ok',info:'tag-info',sys:'tag-sys'};
    d.innerHTML='<span class="log-time">'+t+'</span><span class="log-msg">'+msg+'</span><span class="log-tag '+tc[type]+'">'+tags[type]+'</span>';
    el.prepend(d);
    while(el.children.length>80) el.removeChild(el.lastChild);
  }

  // Buzzer banner
  function showBuzzer(reason){
    $('buzzerReason').textContent=reason;
    $('buzzerBanner').classList.add('show');
    addLog('Buzzer activated: '+reason,'alert');
  }
  function hideBuzzer(){
    $('buzzerBanner').classList.remove('show');
  }

  // Stop buzzer — sends WS message to ESP32
  function stopBuzzer(){
    if(ws && ws.readyState===1){
      ws.send(JSON.stringify({cmd:'stop_buzzer'}));
    }
    hideBuzzer();
    addLog('Buzzer silenced by user','info');
  }

  function showTheft(msg){
    $('theftMsg').textContent=msg;
    $('theftAlert').classList.add('show');
    addLog(msg,'theft');
  }
  function showDanger(msg){
    $('dangerMsg').textContent=msg;
    $('dangerAlert').classList.add('show');
    addLog(msg,'alert');
    setTimeout(function(){ $('dangerAlert').classList.remove('show'); },15000);
  }
  function showWarn(msg){
    $('warnMsg').textContent=msg;
    $('warnAlert').classList.add('show');
    addLog(msg,'warn');
    setTimeout(function(){ $('warnAlert').classList.remove('show'); },12000);
  }

  function startWearCountdown(){
    wearRemaining=10;
    $('wearCountBar').classList.add('show');
    if(wearTimerHandle) clearInterval(wearTimerHandle);
    wearTimerHandle=setInterval(function(){
      wearRemaining--;
      var pct=(wearRemaining/10)*100;
      $('wcbTimer').textContent=wearRemaining+'s';
      $('wcbFill').style.width=pct+'%';
      $('wcbFill').style.background=wearRemaining>5?'var(--amber)':(wearRemaining>2?'#f97316':'var(--red)');
      if(wearRemaining<=0){ clearInterval(wearTimerHandle); wearTimerHandle=null; }
    },1000);
  }
  function stopWearCountdown(){
    if(wearTimerHandle){ clearInterval(wearTimerHandle); wearTimerHandle=null; }
    $('wearCountBar').classList.remove('show');
  }

  function applyState(d){
    // Bike card
    var cBike=$('cardBike'),vBike=$('bikeVal'),sBike=$('bikeSub');
    if(d.bikeOn){
      cBike.className='stat-card c-green'; vBike.className='stat-val val-green';
      vBike.textContent='ON'; sBike.textContent='KEY SWITCH CLOSED';
    } else {
      cBike.className='stat-card c-red'; vBike.className='stat-val val-red';
      vBike.textContent='OFF'; sBike.textContent='KEY SWITCH OPEN';
    }

    // Helmet card
    var cHel=$('cardHelmet'),vHel=$('helmetVal'),sHel=$('helmetSub');
    var cHB=$('cardHB'),vHB=$('hbVal'),sHB=$('hbSub');
    if(d.helmetConnected){
      cHel.className='stat-card c-green'; vHel.className='stat-val val-green';
      vHel.textContent='ONLINE'; sHel.textContent='RECEIVING HEARTBEAT';
      cHB.className='stat-card c-green';  vHB.className='stat-val val-green';
      vHB.textContent='< 2.0s'; sHB.textContent='WITHIN THRESHOLD';
      $('helmetIP').textContent='192.168.4.2';
      $('sigVal').textContent='-42 dBm'; $('sigBar').style.width='82%';
      $('latVal').textContent='18 ms';   $('latBar').style.width='22%';
      if(!helmetStart) helmetStart=Date.now();
      hbTimes.push(Date.now()); if(hbTimes.length>20) hbTimes.shift();
    } else {
      cHel.className='stat-card c-red'; vHel.className='stat-val val-red';
      vHel.textContent='OFFLINE'; sHel.textContent='NO HEARTBEAT';
      cHB.className='stat-card c-red';   vHB.className='stat-val val-red';
      vHB.textContent='LOST'; sHB.textContent='TIMEOUT > 6s';
      $('helmetIP').textContent='—';
      $('sigVal').textContent='—'; $('sigBar').style.width='0%';
      $('latVal').textContent='—'; $('latBar').style.width='0%';
      $('connUptimeVal').textContent='—'; $('connUptimeBar').style.width='0%';
      helmetStart=null;
    }
    if(helmetStart){
      var sec=Math.floor((Date.now()-helmetStart)/1000);
      $('connUptimeVal').textContent=fmtTime(sec);
      $('connUptimeBar').style.width=Math.min(sec/300*100,100)+'%';
    }
    renderHB(d.helmetConnected);

    // IR / Wear card
    var cIR=$('cardIR'),vIR=$('irVal'),sIR=$('irSub');
    var orb=$('irOrb'),txt=$('irStatusTxt'),bar=$('irBarFill'),desc=$('irDesc');
    var worn=(d.ir==='DETECTED');

    if(!d.helmetConnected){
      cIR.className='stat-card c-muted'; vIR.className='stat-val val-muted';
      vIR.textContent='UNKNOWN'; sIR.textContent='HELMET OFFLINE';
      orb.className='ir-orb orb-offline'; orb.innerHTML='&#128308;';
      txt.className='ir-status-txt s-offline'; txt.textContent='OFFLINE';
      desc.textContent='Helmet IR sensor · Detects if rider has worn helmet';
      bar.style.width='0%'; bar.style.background='var(--muted)';
    } else if(worn){
      cIR.className='stat-card c-green'; vIR.className='stat-val val-green';
      vIR.textContent='WORN'; sIR.textContent='HELMET ON HEAD';
      orb.className='ir-orb orb-worn'; orb.innerHTML='&#10004;';
      txt.className='ir-status-txt s-detect'; txt.textContent='HELMET WORN';
      desc.textContent='IR confirmed · Rider has put on the helmet';
      bar.style.width='95%'; bar.style.background='linear-gradient(90deg,var(--green-d),var(--green))';
      irHist.push(true); if(irHist.length>30) irHist.shift();
      stopWearCountdown();
    } else {
      cIR.className='stat-card c-amber'; vIR.className='stat-val val-amber';
      vIR.textContent='NOT WORN'; sIR.textContent='HELMET NOT ON HEAD';
      orb.className='ir-orb orb-detect'; orb.innerHTML='&#9888;';
      txt.className='ir-status-txt s-clear'; txt.textContent='NOT WORN';
      desc.textContent='IR sensor clear · Helmet not detected on head';
      bar.style.width='5%'; bar.style.background='linear-gradient(90deg,var(--amber-d),var(--amber))';
      irHist.push(false); if(irHist.length>30) irHist.shift();
    }
    renderTicks();

    // Rider safety card
    var cSafe=$('cardSafety'),vSafe=$('safetyVal'),sSafe=$('safetySub');
    if(!d.bikeOn){
      cSafe.className='stat-card c-muted'; vSafe.className='stat-val val-muted';
      vSafe.innerHTML='&#8212;'; sSafe.textContent='BIKE IS OFF';
    } else if(!d.helmetConnected){
      cSafe.className='stat-card c-red'; vSafe.className='stat-val val-red';
      vSafe.textContent='UNSAFE'; sSafe.textContent='NO HELMET SIGNAL';
    } else if(!worn){
      cSafe.className='stat-card c-amber'; vSafe.className='stat-val val-amber';
      vSafe.textContent='WAIT'; sSafe.textContent='HELMET NOT WORN YET';
    } else {
      cSafe.className='stat-card c-green'; vSafe.className='stat-val val-green';
      vSafe.textContent='SAFE'; sSafe.textContent='HELMET CONFIRMED ON';
    }

    // Auto-hide buzzer banner if buzzer stopped on device side
    if(d.buzzerOff) hideBuzzer();
  }

  // WebSocket
  function connect(){
    ws=new WebSocket('ws://'+location.hostname+'/ws');
    ws.onopen=function(){
      $('wsPill').className='ws-pill conn';
      $('wsText').textContent='LIVE';
      addLog('Connected to master ESP32','ok');
    };
    ws.onclose=function(){
      $('wsPill').className='ws-pill disc';
      $('wsText').textContent='RECONNECTING';
      addLog('Connection lost — retrying...','alert');
      setTimeout(connect,3000);
    };
    ws.onmessage=function(e){
      try{
        var d=JSON.parse(e.data);
        if(d.type==='state')          applyState(d);
        if(d.type==='theft')        { showTheft(d.message);  showBuzzer(d.message); }
        if(d.type==='danger')       { showDanger(d.message); showBuzzer(d.message); }
        if(d.type==='warn')         { showWarn(d.message);   showBuzzer(d.message); }
        if(d.type==='wear_countdown') startWearCountdown();
        if(d.type==='buzzer_off')     hideBuzzer();
        if(d.type==='log')            addLog(d.message,'info');
      } catch(err){ console.error(err); }
    };
  }
  connect();
</script>
</body>
</html>
)rawliteral";
