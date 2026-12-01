'use strict';
const fs = require('node:fs');
const path = require('node:path');

async function main() {
  const [, , agent, status] = process.argv;
  const input = JSON.parse(fs.readFileSync(0, 'utf8'));
  const config = JSON.parse(fs.readFileSync(path.join(__dirname, 'settings.json'), 'utf8'));
  const cwd = typeof input.cwd === 'string' && input.cwd ? input.cwd : process.cwd();
  const session = input.session_id ?? input.sessionId ?? input.thread_id ?? cwd;
  const model = input.model?.id ?? input.model_name ?? input.modelName ?? input.model;
  const orca = Boolean(process.env.ORCA_TERMINAL_HANDLE || process.env.ORCA_WORKTREE_ID || process.env.ORCA_CLI_COMMAND);
  await fetch(`http://127.0.0.1:${config.dashboardPort}/hook`, {
    method: 'POST',
    headers: { authorization: `Bearer ${config.hookToken}`, 'content-type': 'application/json' },
    signal: AbortSignal.timeout(1000),
    body: JSON.stringify({ agent, status, session, orca, model, project: path.basename(cwd) }),
  });
}
main().catch(() => {});
