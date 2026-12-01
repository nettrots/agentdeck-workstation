'use strict';
const os = require('node:os');
const net = require('node:net');
const { statfs } = require('node:fs/promises');

const ports = [3000, 5173, 8000, 8080];
const percent = ratio => Math.round(100 * Math.max(0, Math.min(1, ratio)));

function cpuTimes() {
  return os.cpus().reduce((sum, { times }) => ({
    total: sum.total + Object.values(times).reduce((a, b) => a + b, 0),
    idle: sum.idle + times.idle,
  }), { total: 0, idle: 0 });
}

function portListening(port) {
  return new Promise(resolve => {
    const socket = net.createConnection({ port, host: 'localhost', autoSelectFamily: true });
    const finish = listening => { socket.destroy(); resolve(listening); };
    socket.setTimeout(600);
    socket.once('connect', () => finish(true));
    socket.once('error', () => finish(false));
    socket.once('timeout', () => finish(false));
  });
}

function workstationTelemetry(location, publish) {
  const validLocation = typeof location?.name === 'string' && location.name.trim() &&
    Number.isFinite(location.latitude) && Math.abs(location.latitude) <= 90 &&
    Number.isFinite(location.longitude) && Math.abs(location.longitude) <= 180;
  const city = validLocation ? location.name.replace(/[\u0000-\u001f\u007f]/g, '').trim().slice(0, 32) : '';
  let cpuBefore = cpuTimes();
  let resources;
  let weather;

  async function sample() {
    const current = cpuTimes();
    const interval = current.total - cpuBefore.total;
    const cpu = interval > 0 ? percent(1 - (current.idle - cpuBefore.idle) / interval) : -1;
    cpuBefore = current;
    const [disk, listening] = await Promise.all([
      statfs(`${process.env.SystemDrive || 'C:'}\\`).catch(() => null),
      Promise.all(ports.map(portListening)),
    ]);
    const memory = percent(1 - os.freemem() / os.totalmem());
    const diskUsed = disk?.blocks ? percent(1 - disk.bfree / disk.blocks) : -1;
    const freeGiB = disk?.blocks ? Math.floor(disk.bavail * disk.bsize / 1024 ** 3) : -1;
    const mask = listening.reduce((bits, open, index) => bits | (Number(open) << index), 0);
    resources = [cpu, memory, diskUsed, freeGiB, mask, Math.floor(Date.now() / 1000)];
    publish();
  }

  async function refreshWeather() {
    if (!city) return;
    let delay = 60000;
    const params = new URLSearchParams({ latitude: location.latitude, longitude: location.longitude,
      current: 'temperature_2m,weather_code',
      daily: 'temperature_2m_max,temperature_2m_min,precipitation_probability_max',
      temperature_unit: 'fahrenheit', timezone: 'auto', forecast_days: '1' });
    try {
      const response = await fetch(`https://api.open-meteo.com/v1/forecast?${params}`, { signal: AbortSignal.timeout(8000) });
      if (!response.ok) return;
      const { current, daily } = await response.json();
      const values = [current?.temperature_2m, current?.weather_code, daily?.temperature_2m_max?.[0],
        daily?.temperature_2m_min?.[0], daily?.precipitation_probability_max?.[0]];
      if (!values.every(Number.isFinite)) return;
      weather = { values: values.map(Math.round), at: Date.now() };
      delay = 15 * 60 * 1000;
      publish();
    } catch { /* Keep a recent forecast through transient connectivity issues. */ }
    finally { setTimeout(refreshWeather, delay).unref(); }
  }

  return {
    start() {
      setTimeout(sample, 1000).unref();
      setInterval(sample, 5000).unref();
      void refreshWeather();
    },
    row() {
      if (!resources) return null;
      const age = weather ? Math.floor((Date.now() - weather.at) / 60000) : -1;
      const forecast = age >= 0 && age <= 60 ? [...weather.values, age] : [0, -1, 0, 0, 0, -1];
      return { id: 'workstation-telemetry-v1', agentType: 'workstation-metrics', projectName: city || 'PC telemetry',
        alive: true, controllable: false, answerable: false, state: 'idle',
        activity: [...resources, ...forecast].join(',') };
    },
  };
}

module.exports = { workstationTelemetry };
