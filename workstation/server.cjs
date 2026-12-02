'use strict';
const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const { createHash, randomUUID } = require('node:crypto');
const { orcaClient } = require('./orca.cjs');
const { workstationTelemetry } = require('./telemetry.cjs');
const { usageMonitor } = require('./usage.cjs');

const config = JSON.parse(fs.readFileSync(path.join(__dirname, 'settings.json'), 'utf8'));
const local = '127.0.0.1';
const hub = `http://${local}:${config.companionPort}`;
const sessions = new Map();
const activity = [];
const instance = `workstation-${randomUUID()}`;
const actionNonce = randomUUID();
const orca = orcaClient(config.orcaPath);
const screen = fs.readFileSync(path.join(__dirname, 'dashboard.html'));
const bluetoothScript = fs.readFileSync(path.join(__dirname, 'bluetooth.js'));
const bluetoothClients = new Set();
const telemetry = workstationTelemetry(config.weather, publish);
const usage = usageMonitor(config.orcaPath, publish);
const usb = process.argv[2]?.toUpperCase() === 'USB' ? require('./usb.cjs').usbLink(publish, openFromKnob) : undefined;
const labels = { claude: 'Claude', copilot: 'Copilot' };
const wireStates = { ready: 'idle', working: 'processing', waiting: 'awaiting_permission', done: 'idle', error: 'idle' };
const ranks = { waiting: 0, error: 1, working: 2, ready: 3, done: 4 };
let socket;
let acknowledged = false;
let connecting = false;
let orcaRows = [];
let orcaStatus = 'connecting';
let lastOrcaSeen = 0;
let polling = false;
let openingFromKnob = false;
let knobResult;

// A live Claude or Copilot turn keeps posting hook events. One that died
// without SessionEnd used to stay "working" for 12 hours.
const hookQuietMs = 8 * 60 * 1000;
function hookCurrent(row, now) {
  if (row.source !== 'hook') return true;
  if (row.status === 'waiting' || row.status === 'done') return true;
  return now - row.updated < hookQuietMs;
}

function snapshot() {
  const now = Date.now();
  for (const [id, row] of sessions) {
    if (now - row.updated > 12 * 60 * 60 * 1000) sessions.delete(id);
  }
  const observed = now - lastOrcaSeen <= 30000 ? orcaRows : [];
  const hooked = [...sessions.values()].filter(row => hookCurrent(row, now) && (!row.orca || !observed.some(other =>
    other.agent === row.agent && other.project.toLowerCase() === row.project.toLowerCase())));
  return [...observed, ...hooked].sort((left, right) => ranks[left.status] - ranks[right.status] || right.updated - left.updated);
}

function knobRows() {
  const now = Date.now();
  // The knob shows Orca's agent list. Windows hook rows stay on the dashboard.
  return snapshot().filter(row => row.source !== 'hook' && (row.status !== 'done' || now - row.updated < 15 * 60 * 1000)).slice(0, 10);
}

function deviceRows() {
  const rows = knobRows().map(row => ({
    id: row.id, alive: true, controllable: false, answerable: false,
    agentType: row.agent === 'claude' ? 'claude-code' : row.agent === 'copilot' ? 'github-copilot' :
      row.agent === 'codex' ? row.action === 'Open worktree' ? 'codex-app' : 'codex-cli' : row.agent,
    projectName: text(row.title || row.project, 40),
    ...(row.question ? { question: row.question } : {}),
    ...(row.options?.length >= 2 ? {
      options: row.options.slice(0, 2).map((label, index) => ({ label, index })),
    } : {}),
    state: row.status === 'error' ? 'awaiting_input' : wireStates[row.status],
    modelName: row.model || undefined,
    // The existing activity field survives the standard bridge relay unchanged.
    activity: row.target ? `Orca:${row.target.kind === 'terminal' ? 'T' : 'W'}:${row.status === 'done' ? 'F' : '-'}${
      knobResult?.id === row.id && Date.now() < knobResult.expires ? `:${knobResult.request}:${knobResult.result}` : ''
    }` : row.status === 'done' ? 'Finished' : undefined,
    startedAt: new Date(row.started).toISOString(),
  }));
  const metrics = telemetry.row();
  if (metrics) rows.push(metrics);
  const usageRow = usage.row();
  if (usageRow) rows.push(usageRow);
  return rows;
}

function publish() {
  const wifi = acknowledged && socket?.readyState === WebSocket.OPEN;
  if (!wifi && !usb?.ready() && !bluetoothClients.size) return;
  const rows = deviceRows();
  if (wifi) socket.send(JSON.stringify({ type: 'relay_sessions', sessions: rows }));
  usb?.publish(rows);
  if (bluetoothClients.size) {
    const line = JSON.stringify({ type: 'sessions_list', sessions: rows }) + '\n';
    for (const client of bluetoothClients) {
      if (client.writableLength < 32768) client.write(line);
    }
  }
}

async function openFromKnob(message) {
  const { sessionId, command } = message ?? {};
  const request = command?.request;
  if (message?.type !== 'session_command' || command?.type !== 'workstation_open_orca' ||
      typeof sessionId !== 'string' || !/^orca-[0-9a-f]{22}$/.test(sessionId) ||
      typeof request !== 'string' || !/^[0-9a-f]{8}$/.test(request) || openingFromKnob) return;
  if (knobResult?.id === sessionId && knobResult.request === request && Date.now() < knobResult.expires) return;
  const row = knobRows().find(item => item.id === sessionId);
  if (!row?.target) return;
  let result = 'failed';
  openingFromKnob = true;
  try {
    if (orcaStatus === 'online') {
      await orca.open(row.target);
      result = 'opened';
    }
  } catch { /* The target may have closed after the last refresh. */ }
  finally {
    openingFromKnob = false;
    knobResult = { id: sessionId, request, result, expires: Date.now() + 12000 };
    publish();
  }
}

function addActivity(agent, project, status, time) {
  activity.unshift({ agent, project, status, time });
  activity.length = Math.min(activity.length, 36);
}

async function pollOrca() {
  if (polling) return;
  polling = true;
  try {
    const latest = await orca.sessions();
    if (lastOrcaSeen) for (const row of latest) {
      const previous = orcaRows.find(item => item.id === row.id);
      if (previous && previous.status !== row.status) addActivity(row.agent, row.project, row.status, Date.now());
    }
    orcaRows = latest;
    lastOrcaSeen = Date.now();
    orcaStatus = 'online';
    publish();
  } catch { orcaStatus = 'unavailable'; }
  finally { polling = false; }
}

async function connect() {
  if (connecting || socket) return;
  connecting = true;
  try {
    const health = await fetch(`${hub}/health`, { signal: AbortSignal.timeout(1600) }).then(r => r.json());
    if (!health.pairingToken) return;
    const next = new WebSocket(`ws://${local}:${config.companionPort}/?clientType=daemon-relay&token=${encodeURIComponent(health.pairingToken)}`);
    socket = next;
    const deadline = setTimeout(() => { if (!acknowledged) next.close(); }, 6500);
    next.addEventListener('open', () => next.send(JSON.stringify({ type: 'relay_hello', v: 1, instanceId: instance, host: 'Workstation' })));
    next.addEventListener('message', event => {
      let frame;
      try { frame = JSON.parse(event.data); } catch { return; }
      if (frame.type === 'relay_command_down' && acknowledged) {
        void openFromKnob(frame.command);
        return;
      }
      if (frame.type !== 'relay_ack') return;
      clearTimeout(deadline);
      acknowledged = true;
      publish();
    });
    next.addEventListener('error', () => next.close());
    next.addEventListener('close', () => {
      clearTimeout(deadline);
      if (socket !== next) return;
      socket = undefined;
      acknowledged = false;
    });
  } catch { /* Companion may still be starting. */ }
  finally { connecting = false; }
}

function text(value, max) {
  return typeof value === 'string' ? value.replace(/[\u0000-\u001f\u007f]/g, '').trim().slice(0, max) : '';
}

function record(event) {
  if (!Object.hasOwn(labels, event.agent) || !Object.hasOwn(wireStates, event.status) && event.status !== 'ended') return false;
  const project = text(event.project, 40) || 'Terminal';
  const key = text(event.session, 160) || project;
  const id = `desk-${createHash('sha256').update(`${event.agent}:${key}`).digest('hex').slice(0, 23)}`;
  const before = sessions.get(id);
  const now = Date.now();
  if (event.status === 'ended') sessions.delete(id);
  else sessions.set(id, { id, agent: event.agent, project, status: event.status, orca: Boolean(event.orca), source: 'hook',
    model: text(event.model, 64) || before?.model || '', started: before?.started ?? now, updated: now });
  if (before?.status !== event.status) addActivity(event.agent, project, event.status, now);
  while (sessions.size > 16) sessions.delete(sessions.keys().next().value);
  publish();
  return true;
}

function respond(res, status, data) {
  res.writeHead(status, { 'content-type': 'application/json', 'cache-control': 'no-store' });
  res.end(JSON.stringify(data));
}

const server = http.createServer(async (req, res) => {
  if (![`${local}:${config.dashboardPort}`, `localhost:${config.dashboardPort}`].includes(req.headers.host)) return respond(res, 403, {});
  if (req.method === 'GET' && req.url === '/') {
    res.writeHead(200, { 'content-type': 'text/html; charset=utf-8', 'cache-control': 'no-store',
      'x-content-type-options': 'nosniff', 'x-frame-options': 'DENY' });
    return res.end(screen);
  }
  if (req.method === 'GET' && req.url === '/bluetooth.js') {
    res.writeHead(200, { 'content-type': 'text/javascript; charset=utf-8', 'cache-control': 'no-store',
      'x-content-type-options': 'nosniff' });
    return res.end(bluetoothScript);
  }
  if (req.method === 'GET' && req.url === '/status') {
    const device = usb?.status() ?? null;
    return respond(res, 200, {
      relay: acknowledged, orca: orcaStatus, companionPort: config.companionPort,
      knob: usb ? (device ? { state: 'connected', port: device.port, sessions: device.sessionCount } : { state: 'waiting' }) : { state: 'off' },
      usage: usage.text(),
      sessions: snapshot().map(({ target, ...display }) => display), activity, actionNonce });
  }
  if (req.url === '/bluetooth') {
    if (req.headers['x-workstation-action'] !== actionNonce) return respond(res, 403, {});
    if (req.method === 'GET') {
      if (bluetoothClients.size >= 2) return respond(res, 409, {});
      res.writeHead(200, { 'content-type': 'application/x-ndjson', 'cache-control': 'no-store' });
      res.once('close', () => bluetoothClients.delete(res));
      bluetoothClients.add(res);
      res.write(JSON.stringify({ type: 'sessions_list', sessions: deviceRows() }) + '\n');
      return;
    }
    if (req.method !== 'POST' || req.headers.origin !== `http://${req.headers.host}`) return respond(res, 403, {});
    let body = '';
    try {
      for await (const chunk of req) {
        body += chunk;
        if (body.length > 400) return respond(res, 413, {});
      }
      await openFromKnob(JSON.parse(body));
      return respond(res, 200, {});
    } catch { return respond(res, 400, {}); }
  }
  if (req.method === 'POST' && req.url?.startsWith('/open/')) {
    if (req.headers.origin !== `http://${req.headers.host}` || req.headers['x-workstation-action'] !== actionNonce) {
      return respond(res, 403, {});
    }
    if (orcaStatus !== 'online') return respond(res, 409, { error: 'Orca is unavailable. Try again after reconnecting.' });
    const row = snapshot().find(item => item.id === req.url.slice('/open/'.length));
    if (!row?.target) return respond(res, 404, { error: 'This session is no longer available.' });
    try { await orca.open(row.target); return respond(res, 200, { opened: true }); }
    catch { return respond(res, 409, { error: 'Orca could not open that target. Refresh and try again.' }); }
  }
  if (req.method !== 'POST' || req.url !== '/hook') return respond(res, 404, {});
  if (req.headers.authorization !== `Bearer ${config.hookToken}` || req.headers['content-type'] !== 'application/json') return respond(res, 403, {});
  let body = '';
  try {
    for await (const chunk of req) {
      body += chunk;
      if (body.length > 4096) return respond(res, 413, {});
    }
    const event = JSON.parse(body);
    if (!event || typeof event !== 'object' || !record(event)) return respond(res, 400, {});
    respond(res, 200, { accepted: true });
  } catch { respond(res, 400, {}); }
});

server.on('error', error => {
  console.error(`Workstation dashboard: ${error.code ?? error.message}`);
  process.exitCode = 1;
  clearInterval(heartbeat);
  clearInterval(orcaPoll);
  socket?.close();
});
server.listen(config.dashboardPort, local, () => console.log(`Workstation dashboard on http://${local}:${config.dashboardPort}`));
const heartbeat = setInterval(() => { connect(); publish(); }, 4000);
const orcaPoll = setInterval(pollOrca, 8000);
connect();
pollOrca();
telemetry.start();
usage.start();
