'use strict';
(() => {
  const button = document.getElementById('bluetooth');
  const status = document.getElementById('bluetooth-status');
  const service = '7c4ae420-4951-4de7-b03f-8f8c710505e0';
  const receive = '7c4ae421-4951-4de7-b03f-8f8c710505e0';
  const transmit = '7c4ae422-4951-4de7-b03f-8f8c710505e0';
  const encoder = new TextEncoder();
  let active;

  function show(message) {
    status.hidden = !message;
    status.textContent = message;
  }

  function disconnect(link, message) {
    if (active !== link) return;
    active = undefined;
    link.controller.abort();
    if (link.device?.gatt.connected) link.device.gatt.disconnect();
    button.disabled = false;
    button.textContent = 'Connect Bluetooth';
    show(message);
  }

  async function write(characteristic, frame, chunk) {
    const bytes = encoder.encode(frame);
    if (bytes.length >= 4096) throw Error('The device update is too large');
    for (let index = 0; index < bytes.length; index += chunk) {
      await characteristic.writeValueWithResponse(bytes.subarray(index, index + chunk));
    }
  }

  async function runLink(link) {
    const { signal } = link.controller;
    const statusResponse = await fetch('/status', { signal });
    const { actionNonce } = await statusResponse.json();
    const headers = { 'X-Workstation-Action': actionNonce };
    const gatt = await link.device.gatt.connect();
    const channel = await gatt.getPrimaryService(service);
    const rx = await channel.getCharacteristic(receive);
    const tx = await channel.getCharacteristic(transmit);
    let pending = '';
    const decoder = new TextDecoder();
    let resolveHello;
    const hello = new Promise(resolve => { resolveHello = resolve; });
    tx.addEventListener('characteristicvaluechanged', event => {
      pending += decoder.decode(event.target.value, { stream: true });
      const lines = pending.split('\n');
      pending = lines.pop();
      if (pending.length > 4096) pending = '';
      for (const line of lines) {
        let data;
        try { data = JSON.parse(line); } catch { continue; }
        if (data?.type === 'ble_ready') resolveHello(data.chunk);
        if (data?.type === 'session_command') {
          void fetch('/bluetooth', { method: 'POST', headers: { ...headers, 'Content-Type': 'application/json' }, body: line, signal })
            .catch(() => {});
        }
      }
    });
    await tx.startNotifications();
    show('Enter the knob PIN if Windows asks.');
    await write(rx, '{"type":"keepalive"}\n', 20);
    let timeout;
    const mtu = await Promise.race([hello, new Promise((_, reject) => {
      timeout = setTimeout(() => reject(Error('No response from the paired knob')), 7000);
    })]).finally(() => clearTimeout(timeout));
    const chunk = Number.isInteger(mtu) ? Math.min(240, Math.max(mtu, 20)) : 20;
    const feed = await fetch('/bluetooth', { headers, signal });
    if (!feed.ok || !feed.body) throw Error('Workstation could not start the Bluetooth feed');
    button.disabled = false;
    button.textContent = 'Disconnect Bluetooth';
    show('Bluetooth connected');

    const reader = feed.body.pipeThrough(new TextDecoderStream()).getReader();
    try {
      let frame = '';
      while (active === link) {
        const { done, value } = await reader.read();
        if (done) break;
        frame += value;
        const lines = frame.split('\n');
        frame = lines.pop();
        const latest = lines.at(-1);
        if (latest) await write(rx, latest + '\n', chunk);
      }
    } finally { reader.releaseLock(); }
  }

  if (!navigator.bluetooth) {
    button.disabled = true;
    show('Open this page in Chrome or Edge for Bluetooth.');
    return;
  }
  button.addEventListener('click', async () => {
    if (active) { disconnect(active, 'Bluetooth disconnected'); return; }
    const link = { controller: new AbortController() };
    active = link;
    button.disabled = true;
    try {
      show('Choose Vince Knob.');
      link.device = await navigator.bluetooth.requestDevice({ filters: [{ services: [service] }] });
      link.device.addEventListener('gattserverdisconnected', () => disconnect(link, 'Bluetooth disconnected'), { once: true });
      await runLink(link);
      disconnect(link, 'Bluetooth disconnected');
    } catch (error) {
      disconnect(link, error.name === 'NotFoundError' ? 'Bluetooth selection cancelled' : error.message);
    }
  });
  window.addEventListener('pagehide', () => { if (active) disconnect(active, ''); });
})();
