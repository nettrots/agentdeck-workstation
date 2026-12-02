'use strict';
const { execFile } = require('node:child_process');
const { promisify } = require('node:util');
const { createHash } = require('node:crypto');
const path = require('node:path');
const run = promisify(execFile);

function clean(value, max) {
  return typeof value === 'string' ? value.replace(/[\u0000-\u001f\u007f]/g, '').trim().slice(0, max) : '';
}

function statusFromOrca(value) {
  const state = clean(value, 40).toLowerCase();
  if (/awaiting|waiting|attention|permission|blocked/.test(state)) return 'waiting';
  if (/working|running|processing|thinking/.test(state)) return 'working';
  if (/error|failed/.test(state)) return 'error';
  if (/done|complete|finish|stopped/.test(state)) return 'done';
  return 'ready';
}

function normalizeAgent(value) {
  const agent = clean(value, 24).toLowerCase();
  if (agent === 'github-copilot' || agent === 'copilot-cli') return 'copilot';
  if (agent === 'claude-code') return 'claude';
  return /^[a-z][a-z0-9-]*$/.test(agent) ? agent : '';
}

// Orca's agent list has the last assistant sentence, not the chat's button widget.
// A question followed by a short written list becomes the knob's choice line.
function conversationPrompt(message) {
  if (typeof message !== 'string') return { question: '', options: [] };
  const text = message.replace(/[\u0000-\u0009\u000b-\u001f\u007f]/g, '').trim().slice(0, 600);
  if (!text) return { question: '', options: [] };
  const lines = text.split(/\n+/).map(line => line.trim()).filter(Boolean);
  const prose = [];
  const options = [];
  for (const line of lines) {
    const match = line.match(/^(?:\d+[.)]|[-*])\s+(\S(?:.*\S)?)$/);
    if (match && prose.length && options.length < 2 && match[1].length <= 28) {
      options.push(match[1]);
      continue;
    }
    if (options.length) break;
    prose.push(line);
  }
  const body = prose.join(' ').replace(/\s+/g, ' ').trim();
  const asked = body.includes('?');
  return {
    question: clean(body || text, asked && options.length >= 2 ? 58 : 90),
    options: asked && options.length >= 2 ? options : [],
  };
}

function orcaClient(binary = process.env.ORCA_CLI_COMMAND || 'orca') {
  async function command(args) {
    const { stdout } = await run(binary, [...args, '--environment', 'local', '--json'], {
      windowsHide: true, timeout: 4500, maxBuffer: 4 * 1024 * 1024,
    });
    const response = JSON.parse(stdout);
    if (!response.ok || !response.result) throw Error('Orca did not accept the request');
    return response.result;
  }

  async function sessions() {
    const result = await command(['agent', 'list']);
    if (!Array.isArray(result.agents)) throw Error('Orca returned an unusable session list');
    return result.agents.slice(0, 64).flatMap(item => {
      const agent = normalizeAgent(item.agent);
      const sourceId = clean(item.orcaSessionId, 160);
      if (!agent || !sourceId) return [];
      const worktree = clean(item.worktreeId, 500);
      const pane = clean(item.paneKey, 300);
      const project = clean(path.basename(clean(item.workspace, 300)) || clean(item.repo, 300), 80) || 'Orca workspace';
      const updated = Date.parse(item.updatedAt) || Number(item.updatedAt) || Date.now();
      const id = `orca-${createHash('sha256').update(`${sourceId}:${pane}`).digest('hex').slice(0, 22)}`;
      const target = item.kind === 'terminal' && pane && worktree ? { kind: 'terminal', worktree, pane }
        : item.kind === 'chat' && worktree.includes('::') ? { kind: 'worktree', worktree } : undefined;
      const prompt = item.kind === 'chat' ? conversationPrompt(item.lastAssistantMessage) : { question: '', options: [] };
      return [{ id, agent, project, title: clean(item.title, 40), question: prompt.question,
        options: prompt.options, status: statusFromOrca(item.state), orca: true, source: 'orca',
        model: clean(item.modelName ?? item.model, 64), updated, started: updated, target,
        action: target?.kind === 'terminal' ? 'Open terminal' : target ? 'Open worktree' : '' }];
    });
  }

  async function open(target) {
    if (target.kind === 'worktree') {
      await command(['worktree', 'activate', '--worktree', `id:${target.worktree}`]);
      return;
    }
    const result = await command(['terminal', 'list', '--limit', '100']);
    const matches = (result.terminals ?? []).filter(term => term.connected && term.handle &&
      term.worktreeId === target.worktree && `${term.tabId}:${term.leafId}` === target.pane);
    if (matches.length !== 1) throw Error('Orca terminal is no longer uniquely available');
    await command(['terminal', 'switch', '--terminal', matches[0].handle]);
  }

  return { sessions, open };
}

module.exports = { orcaClient, statusFromOrca, conversationPrompt };
