'use strict';
const { execFile } = require('node:child_process');
const { promisify } = require('node:util');
const run = promisify(execFile);

const titles = {
  codex: 'Codex', claude: 'Claude', grok: 'Grok', cursor: 'Cursor',
  'opencode-go': 'OpenCode', opencodeGo: 'OpenCode', kimi: 'Kimi',
  minimax: 'MiniMax', muse: 'Muse', zcode: 'Zcode', antigravity: 'AntiG',
};

function clean(value, max) {
  return typeof value === 'string' ? value.replace(/[^A-Za-z0-9 .+-]/g, '').trim().slice(0, max) : '';
}

function percent(node) {
  const value = Number(node?.usedPercent);
  return Number.isFinite(value) ? Math.max(0, Math.min(100, Math.round(value))) : -1;
}

function titleFor(key, node) {
  const provider = typeof node?.provider === 'string' ? node.provider : key;
  if (titles[provider]) return titles[provider];
  if (titles[key]) return titles[key];
  const text = clean(provider, 16);
  return text ? text.charAt(0).toUpperCase() + text.slice(1) : 'Acct';
}

function windowName(node, fallback) {
  const minutes = Number(node?.windowMinutes);
  if (!(minutes > 0)) return fallback;
  if (minutes <= 360) return '5h';
  if (minutes <= 1500) return '1d';
  if (minutes <= 11520) return '7d';
  return '30d';
}

function resetSeconds(node, now) {
  const stamp = Number(node?.resetsAt);
  if (!Number.isFinite(stamp) || stamp <= 0) return 0;
  const ms = stamp > 1e12 ? stamp : stamp > 1e9 ? stamp * 1000 : now + stamp * 1000;
  const seconds = Math.round((ms - now) / 1000);
  return seconds > 0 && seconds <= 40 * 24 * 3600 ? seconds : 0;
}

function soonest(nodes, now) {
  const values = nodes.map(node => resetSeconds(node, now)).filter(value => value > 0);
  return values.length ? Math.min(...values) : 0;
}

function spanNode(node) {
  if (percent(node?.weekly) >= 0) return node.weekly;
  if (percent(node?.monthly) >= 0) return node.monthly;
  return null;
}

function line(provider, account, sessionNode, span, now) {
  const session = percent(sessionNode);
  const spanPercent = percent(span);
  if (session < 0 && spanPercent < 0) return '';
  const spanName = spanPercent >= 0 ? windowName(span, 'span') : '-';
  const sessionName = session >= 0 ? windowName(sessionNode, 'now') : '-';
  const reset = soonest([session >= 0 ? sessionNode : null, spanPercent >= 0 ? span : null], now);
  return [clean(provider, 16) || 'Acct', clean(account, 10) || 'main', session, spanPercent, spanName, sessionName, reset].join('|');
}

function pushNode(rows, provider, account, node, now) {
  if (!node || typeof node !== 'object' || rows.length >= 5) return;
  const buckets = Array.isArray(node.buckets) ? node.buckets.filter(bucket => percent(bucket) >= 0) : [];
  if (buckets.length) {
    buckets.forEach((bucket, index) => {
      if (rows.length >= 5) return;
      const name = clean(bucket.name, 16) || provider;
      const text = line(name, account, index === 0 ? node.session : null, bucket, now);
      if (text) rows.push(text);
    });
    return;
  }
  const text = line(provider, account, node.session, spanNode(node), now);
  if (text) rows.push(text);
}

function usageLines(result, now = Date.now()) {
  const limits = result?.rateLimits ?? {};
  const rows = [];
  const reserved = new Set(['inactiveClaudeAccounts', 'inactiveCodexAccounts', 'antigravityAccounts', 'claudeTarget', 'codexTarget']);
  for (const [key, node] of Object.entries(limits)) {
    if (reserved.has(key) || /Configured$|Target$/.test(key) || !node || typeof node !== 'object' || Array.isArray(node)) continue;
    pushNode(rows, titleFor(key, node), node.planType || 'main', node, now);
  }
  for (const extra of limits.inactiveClaudeAccounts ?? []) pushNode(rows, 'Claude', 'other', extra.rateLimits, now);
  for (const extra of limits.inactiveCodexAccounts ?? []) pushNode(rows, 'Codex', 'other', extra.rateLimits, now);
  for (const extra of limits.antigravityAccounts ?? []) pushNode(rows, 'AntiG', 'acct', extra.rateLimits ?? extra, now);
  const antigravityCount = Array.isArray(result?.antigravity?.accounts) ? result.antigravity.accounts.length : 0;
  if (antigravityCount > 1 && rows.length < 5 && !rows.some(row => row.startsWith('AntiG|'))) {
    rows.push(`AntiG|${antigravityCount} accts|-1|-1|-|-|0`);
  }
  return rows;
}

function usageMonitor(binary, publish) {
  let activity = '';
  let polling = false;

  async function refresh() {
    if (polling) return;
    polling = true;
    try {
      const { stdout } = await run(binary || 'orca', ['account', 'list', '--json'], {
        windowsHide: true, timeout: 12000, maxBuffer: 4 * 1024 * 1024,
      });
      const response = JSON.parse(stdout);
      const next = response.ok ? usageLines(response.result).join(';') : '';
      if (next !== activity) {
        activity = next;
        publish();
      }
    } catch { /* Keep the last good usage list. */ }
    finally { polling = false; }
  }

  return {
    start() {
      setTimeout(() => void refresh(), 2000).unref();
      setInterval(() => void refresh(), 60000).unref();
    },
    text() { return activity; },
    row() {
      if (!activity) return null;
      return { id: 'workstation-usage-v1', agentType: 'workstation-metrics', projectName: 'Model usage',
        alive: true, controllable: false, answerable: false, state: 'idle', activity };
    },
  };
}

module.exports = { usageMonitor, usageLines };
