/* SPDX-License-Identifier: Apache-2.0 */
// Device Console assets ported from the ESP-IDF example and served from flash.
#pragma once
#include <pgmspace.h>

const char PAGE_HTML[] PROGMEM = R"WEB_ASSET(<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#f6f7fb">
  <title>Device Console</title>
  <link rel="icon" href="data:,">
  <link rel="stylesheet" href="/style.css">
  <script src="/app.js" defer></script>
</head>
<body>
  <aside class="sidebar">
    <a class="brand" href="/">
      <span class="brand-mark" aria-hidden="true">W</span>
      <span><strong>Device Console</strong><small>Waveshare</small></span>
    </a>
    <nav aria-label="Main navigation">
      <a class="nav-link" href="/" id="nav-overview" aria-current="page"><span class="icon icon-grid" aria-hidden="true"></span>Overview</a>
      <a class="nav-link" href="/WiFi_Test" id="nav-wifi"><span class="icon icon-wifi" aria-hidden="true"></span>Wi-Fi Diagnostics</a>
    </nav>
    <div class="sidebar-device" id="sidebar-device" hidden>
      <span class="sidebar-indicator" aria-hidden="true"></span>
      <span><strong id="device-label">—</strong><small id="sidebar-address">—</small></span>
    </div>
  </aside>

  <main>
    <header class="topbar">
      <div class="breadcrumb">My Devices <span aria-hidden="true">/</span> <b id="page-location">Overview</b></div>
      <span class="state state-idle" id="connection-state" role="status">Connecting</span>
    </header>
    <section class="page-head">
      <div><h1 id="page-title">Device Console</h1><p id="page-description">Network and device status</p></div>
      <button class="button button-secondary" id="refresh-status" type="button"><span aria-hidden="true">↻</span> Refresh Status</button>
    </section>

    <section class="metric-grid" aria-label="Device status" id="overview-metrics">
      <article class="metric"><span class="metric-icon metric-indigo"><span class="icon icon-wifi" aria-hidden="true"></span></span>
        <div><h2>Network Mode</h2><p id="network-mode">—</p></div>
      </article>
      <article class="metric"><span class="metric-icon metric-teal"><span class="icon icon-clients" aria-hidden="true"></span></span>
        <div><h2 id="overview-link-label">Connected Clients</h2><p id="overview-clients">—</p></div>
      </article>
      <article class="metric"><span class="metric-icon metric-amber"><span class="icon icon-clock" aria-hidden="true"></span></span>
        <div><h2>Uptime</h2><p id="uptime">—</p></div>
      </article>
    </section>

    <div class="panels" id="panels">
      <section class="card ap-card" aria-labelledby="ap-title">
        <header class="card-head"><h2 id="ap-title">Wi-Fi Access Point</h2><span class="badge" id="wifi-mode-badge">AP Mode</span></header>
        <dl class="field-grid">
          <div class="field-wide"><dt>SSID</dt><dd id="ssid">—</dd></div>
          <div><dt id="ip-label">AP IP Address</dt><dd id="ip">—</dd></div>
          <div><dt>Band / Channel</dt><dd id="channel">—</dd></div>
          <div id="station-signal" hidden><dt>Signal Strength</dt><dd id="rssi">—</dd></div>
        </dl>
        <div class="card-footer" id="ap-footer"><a class="button button-secondary" href="/WiFi_Test">Wi-Fi Diagnostics <span aria-hidden="true">↗</span></a></div>
        <section class="client-details" id="clients-panel" aria-labelledby="clients-title" hidden>
          <div class="clients-head"><h3 id="clients-title">Connected Clients</h3><span class="badge badge-neutral" id="client-count">—</span></div>
          <ul class="clients-list" id="clients" aria-label="Client addresses and signal strength"><li class="empty">Reading clients…</li></ul>
        </section>
      </section>

      <section class="card rtc-card" id="clock" aria-labelledby="rtc-title">
        <header class="card-head"><h2 id="rtc-title">Onboard RTC</h2><span class="badge badge-neutral">UTC+08:00</span></header>
        <p class="clock-value" id="rtc-time">--:--:--</p>
        <p class="clock-date" id="rtc-date">—</p>
        <p class="rtc-status" id="rtc-state">Reading RTC…</p>
        <div class="card-footer">
          <button class="button button-secondary" id="sync-time" type="button" disabled><span aria-hidden="true">↻</span> Sync Clock</button>
          <p class="feedback" id="sync-result" role="status" hidden></p>
        </div>
      </section>

      <section class="card scan-card" id="scan-panel" aria-labelledby="scan-title" hidden>
        <header class="card-head scan-heading">
          <h2 id="scan-title">Nearby Networks</h2>
          <button class="button button-secondary" id="wifi-scan" type="button" disabled><span aria-hidden="true">↻</span> Scan Wi-Fi</button>
        </header>
        <p class="feedback" id="scan-message" role="status">Scan for nearby 2.4 GHz networks.</p>
        <ul class="wifi-networks" id="wifi-networks" aria-label="Nearby networks and signal strength"><li class="test-empty">No scan run yet</li></ul>
      </section>
    </div>
  </main>
</body>
</html>
)WEB_ASSET";

const char PAGE_CSS[] PROGMEM = R"WEB_ASSET(:root {
  color-scheme: light;
  --bg: #f6f7fb;
  --surface: #fff;
  --ink: #202536;
  --muted: #656e80;
  --line: #e9edf4;
  --indigo: #6349da;
  --indigo-tint: #f0ecff;
  --positive: #076747;
  --positive-tint: #e4f5ed;
  --negative: #a62b39;
  --negative-tint: #faedf0;
  font: 14px/1.5 Inter, "Segoe UI", "Microsoft YaHei", system-ui, sans-serif;
  background: var(--bg);
  color: var(--ink);
}

* { box-sizing: border-box; }
[hidden] { display: none !important; }
body { margin: 0; min-width: 0; }
a { color: inherit; }
button { font: inherit; }
button:focus-visible, a:focus-visible { outline: 2px solid #7a71f2; outline-offset: 4px; }
h1, h2, h3, p, dl, dd { margin: 0; }

.sidebar {
  position: fixed;
  inset: 0 auto 0 0;
  width: 234px;
  display: flex;
  flex-direction: column;
  padding: 35px 22px 25px;
  background: var(--surface);
  border-right: 1px solid var(--line);
}
.brand { display: flex; align-items: center; gap: 11px; padding: 2px 5px; text-decoration: none; }
.brand-mark {
  width: 43px;
  height: 43px;
  flex: 0 0 auto;
  display: grid;
  place-items: center;
  border-radius: 13px;
  background: #7057e8;
  color: #fff;
  font-size: 25px;
  font-weight: 800;
}
.brand strong, .sidebar-device strong { display: block; font-size: 1rem; }
.brand strong { letter-spacing: -.03em; font-size: 1.2rem; }
.brand small, .sidebar-device small { display: block; color: var(--muted); font-size: .77rem; }
.brand small { text-transform: uppercase; letter-spacing: 2px; font-size: .65rem; }
.sidebar nav { display: grid; gap: 5px; margin-top: 48px; }
.nav-link {
  display: flex;
  align-items: center;
  gap: 10px;
  min-height: 44px;
  padding: 9px 11px;
  border: 1px solid transparent;
  border-radius: 9px;
  color: #616b7e;
  text-decoration: none;
  font-size: .9rem;
  font-weight: 600;
}
.nav-link:hover { background: #f7f5ff; }
.nav-link[aria-current="page"] { background: var(--indigo-tint); color: var(--indigo); }
.sidebar-device {
  margin-top: auto;
  display: flex;
  align-items: flex-start;
  gap: 11px;
  min-width: 0;
  padding: 16px 5px 2px;
  border-top: 1px solid var(--line);
  overflow-wrap: anywhere;
}
.sidebar-indicator { margin-top: .5em; width: 8px; height: 8px; flex: 0 0 auto; border-radius: 50%; background: #8e9bb4; }
.sidebar-device.online .sidebar-indicator { background: #22ac86; }

.icon { position: relative; width: 18px; height: 18px; flex: 0 0 auto; display: inline-block; }
.icon-grid::before {
  content: "";
  position: absolute;
  top: 2px;
  left: 2px;
  width: 6px;
  height: 6px;
  border-radius: 2px;
  background: currentColor;
  box-shadow: 8px 0, 0 8px, 8px 8px;
}
.icon-wifi { border-top: 2px solid currentColor; border-radius: 50%; transform: translateY(3px); }
.icon-wifi::before { content: ""; position: absolute; top: 3px; left: 4px; right: 4px; height: 8px; border-top: 2px solid currentColor; border-radius: 50%; }
.icon-wifi::after { content: ""; position: absolute; left: 7px; top: 8px; width: 4px; height: 4px; border-radius: 50%; background: currentColor; }
.icon-clients::before, .icon-clients::after { content: ""; position: absolute; border: 1.5px solid currentColor; }
.icon-clients::before { left: 6px; top: 1px; width: 6px; height: 6px; border-radius: 50%; }
.icon-clients::after { top: 10px; left: 2px; width: 14px; height: 7px; border-radius: 5px 5px 2px 2px; }
.icon-clock { border: 1.7px solid currentColor; border-radius: 50%; }
.icon-clock::before { content: ""; position: absolute; left: 6px; top: 3px; width: 5px; height: 5px; border-left: 1.6px solid currentColor; border-bottom: 1.6px solid currentColor; }

main { width: calc(100% - 234px); max-width: 1534px; margin-left: 234px; padding: 0 clamp(24px, 3vw, 52px) 32px; }
.topbar { min-height: 82px; display: flex; justify-content: space-between; align-items: center; gap: 12px; border-bottom: 1px solid var(--line); }
.breadcrumb { color: var(--muted); font-size: .85rem; }
.breadcrumb span { margin: 0 10px; color: #929aab; }
.breadcrumb b { color: var(--ink); font-weight: 600; }
.page-head { display: flex; align-items: center; justify-content: space-between; flex-wrap: wrap; gap: 18px; padding: 32px 0 26px; }
h1 { font-size: clamp(1.8rem, 3.4vw, 2.23rem); line-height: 1.15; letter-spacing: -.045em; font-weight: 720; }
.page-head p { margin-top: 7px; color: var(--muted); }
.state, .badge { display: inline-flex; align-items: center; gap: 7px; border-radius: 6px; font-size: .78rem; font-weight: 650; padding: 4px 9px; white-space: nowrap; }
.state::before { content: ""; width: 7px; height: 7px; border-radius: 50%; background: currentColor; }
.state-idle, .badge-neutral { color: var(--muted); background: #edf0f6; }
.state-online { color: var(--positive); background: var(--positive-tint); }
.state-offline { color: var(--negative); background: var(--negative-tint); }
.badge { color: var(--indigo); background: var(--indigo-tint); }
.badge-neutral { color: var(--muted); background: #edf0f6; }
.button {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  gap: 8px;
  min-height: 40px;
  padding: 8px 13px;
  border: 1px solid transparent;
  border-radius: 8px;
  text-decoration: none;
  font-size: .88rem;
  font-weight: 650;
  cursor: pointer;
}
.button:disabled { opacity: .55; cursor: default; }
.button-primary { color: #fff; background: var(--indigo); }
.button-primary:hover:not(:disabled) { background: #423ab3; }
.button-secondary { color: var(--ink); background: var(--surface); border-color: #dce2ef; }
.button-secondary:hover:not(:disabled) { border-color: #bfb9ed; color: var(--indigo); }

.metric-grid { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 14px; margin-bottom: 18px; }
.metric, .card { min-width: 0; background: var(--surface); border: 1px solid var(--line); border-radius: 18px; box-shadow: 0 4px 20px #262c4309; }
.metric { display: flex; align-items: center; gap: 13px; min-height: 88px; padding: 14px 17px; }
.metric-icon { display: grid; place-items: center; flex: 0 0 auto; width: 38px; height: 38px; border-radius: 10px; }
.metric-indigo { background: var(--indigo-tint); color: var(--indigo); }
.metric-teal { background: #def4f2; color: #177571; }
.metric-amber { background: #fbf0de; color: #93520b; }
.metric h2 { color: var(--muted); font-size: .76rem; font-weight: 650; }
.metric p { margin-top: 1px; font-size: 1rem; font-weight: 720; font-variant-numeric: tabular-nums; }
.panels { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 18px; }
.wifi-view .panels { grid-template-columns: 1.15fr minmax(0, 1fr); align-items: start; }
.panels.single-column { grid-template-columns: minmax(0, 1fr); }
.card { display: flex; flex-direction: column; padding: 22px; }
.card-head { display: flex; align-items: center; justify-content: space-between; gap: 12px; margin-bottom: 17px; }
.card-head h2 { font-size: 1.21rem; letter-spacing: -.018em; font-weight: 720; }
.field-grid { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 15px; padding: 16px 0; border-block: 1px solid var(--line); }
.field-grid > div { min-width: 0; }
.field-wide { grid-column: 1 / -1; }
dt { font-size: .8rem; font-weight: 600; color: var(--muted); }
dd { margin-top: 3px; font-weight: 650; overflow-wrap: anywhere; }
.card-footer { margin-top: auto; padding-top: 17px; }
.clock-value { font-size: clamp(2.4rem, 5.6vw, 3.8rem); line-height: 1.05; letter-spacing: -.05em; font-weight: 740; font-variant-numeric: tabular-nums; }
.clock-date { margin-top: 6px; color: var(--muted); font-size: .95rem; font-variant-numeric: tabular-nums; }
.rtc-status { color: var(--muted); font-size: .83rem; margin-top: 12px; overflow-wrap: anywhere; }
.feedback { color: var(--muted); font-size: .83rem; margin-top: 10px; overflow-wrap: anywhere; }
.error { color: var(--negative); }

.client-details { margin-top: 16px; }
.clients-head { display: flex; align-items: center; justify-content: space-between; gap: 8px; margin-bottom: 5px; }
.clients-head h3 { font-size: .94rem; font-weight: 650; }
.clients-list { list-style: none; margin: 0; padding: 0; max-height: 215px; overflow: auto; }
.clients-list li { display: flex; align-items: center; justify-content: space-between; gap: 8px; border-top: 1px solid var(--line); padding: 10px 2px; }
.clients-list li:first-child { border-top: 0; }
.client-address { font: .87rem/1.4 ui-monospace, Consolas, monospace; overflow-wrap: anywhere; }
.client-signal { color: var(--muted); font-size: .82rem; white-space: nowrap; }
.clients-list .empty { color: var(--muted); font-size: .87rem; }
.scan-heading { flex-wrap: wrap; margin-bottom: 10px; }
.scan-card .feedback { margin: 0 0 10px; }
.wifi-networks { max-height: 420px; overflow: auto; list-style: none; padding: 0; margin: 0; }
.network-item {
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 12px;
  padding: 11px 13px;
  margin: 7px 0;
  border: 1px solid var(--line);
  border-radius: 10px;
}
.network-item strong { display: block; overflow-wrap: anywhere; }
.network-item small { display: block; margin-top: 2px; color: var(--muted); }
.network-rssi { color: var(--indigo); font-weight: 650; font-size: .85rem; white-space: nowrap; }
.test-empty { padding: 28px 8px; text-align: center; color: var(--muted); font-size: .88rem; }

@media (max-width: 970px) {
  .sidebar { width: 190px; }
  main { width: calc(100% - 190px); margin-left: 190px; padding: 0 25px 25px; }
  .metric { padding-inline: 12px; gap: 9px; }
}

@media (max-width: 720px) {
  .sidebar { position: static; width: auto; padding: 14px 15px 0; }
  .sidebar nav { display: flex; flex-wrap: wrap; margin-top: 12px; }
  .sidebar-device { display: none; }
  .nav-link { min-height: 39px; margin-bottom: 9px; }
  main { width: auto; margin: 0; padding: 0 15px 22px; }
  .topbar { min-height: 55px; }
  .page-head { padding: 22px 0 19px; }
  .metric-grid { gap: 8px; margin-bottom: 13px; }
  .metric { flex-direction: column; align-items: flex-start; gap: 5px; min-height: 0; padding: 10px; }
  .metric-icon { width: 30px; height: 30px; }
  .metric p { font-size: .9rem; }
  .panels, .wifi-view .panels { grid-template-columns: 1fr; gap: 13px; }
  .card { padding: 16px; }
}

@media (max-width: 365px) {
  .metric { padding-inline: 7px; }
}
)WEB_ASSET";

const char PAGE_JS[] PROGMEM = R"WEB_ASSET('use strict';

const byId = (id) => document.getElementById(id);
const wifiView = location.pathname === '/WiFi_Test';
const refreshButton = byId('refresh-status');
const syncButton = byId('sync-time');
const scanButton = byId('wifi-scan');
let refreshing = false;
let scanStarting = false;
let scanning = false;
let scanStartError = "";
let syncing = false;
let wifiOnline = false;
let rtcAvailable = true;
let rtcReadable = false;
let lastClients = '';
let lastNetworks = '';

if (wifiView) {
  document.body.classList.add('wifi-view');
  byId('nav-overview').removeAttribute('aria-current');
  byId('nav-wifi').setAttribute('aria-current', 'page');
  byId('overview-metrics').hidden = true;
  byId('clock').hidden = true;
  byId('ap-footer').hidden = true;
  byId('clients-panel').hidden = false;
  byId('scan-panel').hidden = false;
  byId('ap-title').textContent = 'Current Network';
  byId('page-location').textContent = 'Wi-Fi Diagnostics';
}

function text(id, value) {
  const node = byId(id);
  const label = String(value);
  if (node.textContent !== label) node.textContent = label;
}

function feedback(id, message, error = false) {
  text(id, message);
  const node = byId(id);
  node.classList.toggle('error', error);
  node.hidden = false;
}

async function request(path, format, options = {}) {
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 3500);
  try {
    const response = await fetch(path, {cache: 'no-store', ...options, signal: controller.signal});
    if (!response.ok) {
      const details = (await response.text()).trim();
      const error = new Error(details.slice(0, 120) || `HTTP ${response.status}`);
      error.status = response.status;
      throw error;
    }
    return await response[format]();
  } finally {
    clearTimeout(timeout);
  }
}

function formatUptime(seconds) {
  const days = Math.floor(seconds / 86400);
  const hours = Math.floor(seconds / 3600) % 24;
  const minutes = Math.floor(seconds / 60) % 60;
  if (days) return `${days}d ${hours}h`;
  if (hours) return `${hours}h ${minutes}m`;
  if (minutes) return `${minutes}m ${seconds % 60}s`;
  return `${seconds}s`;
}

function renderClients(clients) {
  text('client-count', clients.length);
  const signature = JSON.stringify(clients);
  if (signature === lastClients) return;
  lastClients = signature;
  const items = clients.map(({mac, rssi}) => {
    const row = document.createElement('li');
    const address = document.createElement('span');
    address.className = 'client-address';
    address.textContent = mac;
    const signal = document.createElement('span');
    signal.className = 'client-signal';
    signal.textContent = `${rssi} dBm`;
    row.append(address, signal);
    return row;
  });
  if (!items.length) {
    const empty = document.createElement('li');
    empty.className = 'empty';
    empty.textContent = 'No clients connected';
    items.push(empty);
  }
  byId('clients').replaceChildren(...items);
}

function setConnection(online) {
  wifiOnline = online;
  text('connection-state', online ? 'Device online' : 'Device unavailable');
  byId('connection-state').className = `state ${online ? 'state-online' : 'state-offline'}`;
  byId('sidebar-device').classList.toggle('online', online);
  updateScanButton();
}

async function readWifi() {
  try {
    const wifi = await request('/api/wifi', 'json');
    const device = wifi.deviceLabel || 'Device';
    document.title = `${device} · ${wifiView ? 'Wi-Fi Diagnostics' : 'Device Console'}`;
    text('device-label', device);
    text('sidebar-address', wifi.ip);
    byId('sidebar-device').hidden = false;
    const station = wifi.mode === 'sta';
    const network = station ? 'Station' : 'Access point';
    const signal = `${wifi.rssi} dBm`;
    text('page-description', `${device} · ${network} and ${wifiView ? 'nearby networks' : 'device status'}`);
    text('ap-title', wifiView ? 'Current Network' : station ? 'Wi-Fi Station' : 'Wi-Fi Access Point');
    text('wifi-mode-badge', station ? 'STA Mode' : 'AP Mode');
    text('ip-label', station ? 'STA IP Address' : 'AP IP Address');
    text('ssid', wifi.ssid);
    text('ip', wifi.ip);
    text('channel', `2.4 GHz · CH ${wifi.channel}`);
    text('network-mode', network);
    text('overview-link-label', station ? 'Signal Strength' : 'Connected Clients');
    text('overview-clients', station ? signal : wifi.clients.length);
    text('uptime', formatUptime(wifi.uptime));
    byId('station-signal').hidden = !station;
    byId('clients-panel').hidden = !wifiView || station;
    if (station) text('rssi', signal);
    if (wifiView && !station) renderClients(wifi.clients);
    setConnection(true);
  } catch {
    setConnection(false);
  }
}

async function readClock() {
  try {
    const state = await request('/api/status', 'json');
    rtcReadable = state.rtcReadOk;
    const [date, time] = state.rtc.split('T');
    text('rtc-date', state.rtcValid ? date : '—');
    text('rtc-time', state.rtcValid ? time : '--:--:--');
    let detail = 'Clock running';
    if (!state.rtcReadOk) {
      detail = `Read failed (${state.rtcReadError})`;
    } else if (!state.rtcValid) {
      detail = 'Clock needs to be set';
    } else if (state.lastSync) {
      detail = `Last synchronized ${state.lastSync}`;
    }
    feedback('rtc-state', detail, !state.rtcValid);
  } catch (error) {
    rtcReadable = false;
    if (error.status === 404) {
      rtcAvailable = false;
      byId('clock').hidden = true;
      byId('panels').classList.add('single-column');
    } else {
      feedback('rtc-state', 'RTC status unavailable', true);
    }
  }
  syncButton.disabled = syncing || !rtcReadable;
}

syncButton.addEventListener('click', async () => {
  syncing = true;
  syncButton.disabled = true;
  feedback('sync-result', 'Setting clock…');
  try {
    const seconds = Math.floor(Date.now() / 1000);
    await request('/api/time', 'json', {
      method: 'POST',
      headers: {'X-RTC-Source': 'browser'},
      body: String(seconds)
    });
    feedback('sync-result', 'Clock set from browser');
  } catch (error) {
    feedback('sync-result', `Clock sync failed (${error.message})`, true);
  } finally {
    await readClock();
    syncing = false;
    syncButton.disabled = !rtcReadable;
  }
});

function updateScanButton() {
  scanButton.disabled = !wifiOnline || scanStarting || scanning;
}

function renderScan(scan) {
  scanning = scan.state === 'scanning';
  const networks = scan.networks;
  if (scanning) {
    scanStartError = '';
    const progress = scan.total ? ` · CH ${scan.channel || '—'} · ${scan.progress}/${scan.total} channels` : '';
    feedback('scan-message', `Scanning 2.4 GHz${progress}`);
  } else if (scan.state === 'error' || scanStartError) {
    feedback('scan-message', `Scan failed · ${scanStartError || scan.error}`, true);
  } else if (scan.state === 'done') {
    const count = `${networks.length} network${networks.length === 1 ? '' : 's'} found`;
    const limit = networks.length === scan.limit ? ` · Strongest ${scan.limit} shown` : '';
    feedback('scan-message', `2.4 GHz · ${count}${limit}`);
  } else {
    feedback('scan-message', 'Scan for nearby 2.4 GHz networks.');
  }

  const signature = JSON.stringify([scan.state, networks]);
  if (signature !== lastNetworks) {
    lastNetworks = signature;
    const items = networks.map(({ssid, channel, rssi, open}) => {
      const row = document.createElement('li');
      row.className = 'network-item';
      const title = document.createElement('span');
      const name = document.createElement('strong');
      const detail = document.createElement('small');
      const signal = document.createElement('span');
      name.textContent = ssid;
      detail.textContent = `2.4 GHz · CH ${channel} · ${open ? 'Open network' : 'Secured network'}`;
      signal.className = 'network-rssi';
      signal.textContent = `${rssi} dBm`;
      title.append(name, detail);
      row.append(title, signal);
      return row;
    });
    if (!items.length) {
      const empty = document.createElement('li');
      empty.className = 'test-empty';
      const messages = {idle: 'No scan run yet', scanning: 'Scanning…', done: 'No networks found', error: 'No scan results'};
      empty.textContent = messages[scan.state] || messages.idle;
      items.push(empty);
    }
    byId('wifi-networks').replaceChildren(...items);
  }
  updateScanButton();
}

async function readScan() {
  try {
    renderScan(await request('/api/wifi/scan', 'json'));
  } catch {
    feedback('scan-message', 'Scan status unavailable. Retrying…', true);
  }
}

scanButton.addEventListener('click', async () => {
  scanStarting = true;
  scanStartError = '';
  updateScanButton();
  feedback('scan-message', 'Starting Wi-Fi scan…');
  try {
    renderScan(await request('/api/wifi/scan', 'json', {method: 'POST'}));
  } catch (error) {
    if (error.status === 409) {
      await readScan();
    } else {
      scanStartError = error.message;
      feedback('scan-message', `Scan failed · ${scanStartError}`, true);
    }
  } finally {
    scanStarting = false;
    updateScanButton();
  }
});

async function refreshStatus() {
  if (refreshing) return;
  refreshing = true;
  refreshButton.disabled = true;
  try {
    await readWifi();
    if (wifiView && wifiOnline && !scanStarting) {
      await readScan();
    } else if (!wifiView && rtcAvailable && !syncing) {
      await readClock();
    }
  } finally {
    refreshing = false;
    refreshButton.disabled = false;
  }
}

text('page-title', wifiView ? 'Wi-Fi Diagnostics' : 'Device Console');
text('page-description', wifiView ? 'Current and nearby networks' : 'Network and device status');
refreshButton.addEventListener('click', refreshStatus);
refreshStatus();
setInterval(refreshStatus, 1200);
)WEB_ASSET";
