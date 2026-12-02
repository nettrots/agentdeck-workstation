'use strict';
const { SerialPort } = require('serialport');

function usbLink(publish, onCommand) {
  let port;
  let scanning = false;
  let ready = false;
  let buffer = '';
  let identify;
  let connectedAt;
  let rejectedPath;
  let device;

  // The knob's USB reader discards a line that does not fit in its 4096-byte buffer.
  const frameLimit = 3900;

  function frameLine(frame) {
    return JSON.stringify(frame) + '\n';
  }

  function writeLine(line) {
    if (port?.isOpen && Buffer.byteLength(line) < frameLimit) port.write(line);
  }

  function write(frame) {
    writeLine(frameLine(frame));
  }

  function receive(chunk) {
    buffer += chunk.toString('utf8');
    const lines = buffer.split('\n');
    buffer = lines.pop();
    if (buffer.length > 8192) buffer = '';
    for (const line of lines) {
      if (!line.startsWith('{')) continue;
      let message;
      const logStart = line.indexOf('}[');
      try { message = JSON.parse(logStart < 0 ? line : line.slice(0, logStart + 1)); } catch { continue; }
      if (message?.type === 'device_info') {
        if (message.board !== 'jc3636k518') {
          rejectedPath = port.path;
          port.close();
          return;
        }
        device = { port: port.path, wifiConnected: message.wifiConnected === true,
          sessionCount: Number(message.sessionCount ?? 0), pcMetrics: message.pcMetrics === true,
          weatherReady: message.weatherReady === true, uptime: Number(message.uptimeSec ?? 0) };
        if (!ready) {
          ready = true;
          clearInterval(identify);
          console.log(`Knob USB connected on ${port.path}`);
          publish();
        }
      } else if (ready && message?.type === 'session_command') {
        void onCommand(message);
      }
    }
  }

  async function scan() {
    if (port || scanning) return;
    scanning = true;
    try {
      const candidates = (await SerialPort.list()).filter(item =>
        item.vendorId?.toUpperCase() === '303A' && item.productId?.toUpperCase() === '1001');
      if (!candidates.some(item => item.path === rejectedPath)) rejectedPath = undefined;
      if (candidates.length !== 1 || candidates[0].path === rejectedPath) return;

      const next = new SerialPort({ path: candidates[0].path, baudRate: 115200, autoOpen: false });
      port = next;
      const reset = () => {
        if (port !== next) return;
        clearInterval(identify);
        ready = false;
        device = undefined;
        buffer = '';
        port = undefined;
      };
      next.on('data', receive);
      next.once('close', reset);
      next.on('error', () => { if (next.isOpen) next.close(); });
      next.open(error => {
        if (error) { reset(); return; }
        connectedAt = Date.now();
        identify = setInterval(() => {
          if (Date.now() - connectedAt >= 12000) { next.close(); return; }
          write({ type: 'device_info_request' });
        }, 1000);
      });
    } catch { /* Serial enumeration can fail temporarily during a USB reconnect. */ }
    finally { scanning = false; }
  }

  void scan();
  setInterval(scan, 3000).unref();
  setInterval(() => { if (ready) write({ type: 'device_info_request' }); }, 12000).unref();

  return {
    ready: () => ready,
    status: () => device ?? null,
    publish(sessions) {
      if (!ready) return;
      const kept = new Set(['workstation-telemetry-v1', 'workstation-usage-v1']);
      const metrics = sessions.filter(row => kept.has(row.id));
      const cards = sessions.filter(row => !kept.has(row.id));
      let count = cards.length;
      let line;
      do {
        line = frameLine({ type: 'sessions_list', sessions: [...cards.slice(0, count), ...metrics] });
        count -= 1;
      } while (Buffer.byteLength(line) >= frameLimit && count >= 0);
      writeLine(line);
    },
  };
}

module.exports = { usbLink };
