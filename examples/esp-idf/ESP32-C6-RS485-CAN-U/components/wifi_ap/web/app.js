'use strict';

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
    text('page-description', `${device} · ${wifiView ? 'Access point and nearby networks' : 'Access point and device status'}`);
    text('ssid', wifi.ssid);
    text('ip', wifi.ip);
    text('channel', `2.4 GHz · CH ${wifi.channel}`);
    text('network-mode', 'Access point');
    text('overview-clients', wifi.clients.length);
    text('uptime', formatUptime(wifi.uptime));
    if (wifiView) renderClients(wifi.clients);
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
    await request('/api/time', 'json', {method: 'POST', body: String(seconds)});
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
text('page-description', wifiView ? 'Access point and nearby networks' : 'Access point and device status');
refreshButton.addEventListener('click', refreshStatus);
refreshStatus();
setInterval(refreshStatus, 1200);
