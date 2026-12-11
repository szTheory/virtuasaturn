#!/usr/bin/env node
/*
 * Project-local gsd-tools shim.
 *
 * Planning artifacts live in a private repository mounted at `.planning/` and
 * are ignored by the public repository. OpenGSD's real commit helper treats an
 * ignored `.planning/` as "commit_docs is off" and skips EVERY commit, and its
 * `git add` cannot cross a nested repository boundary. This shim keeps the
 * workflows working:
 *
 *   - `query commit` with paths under `.planning/` (or no paths) commits in the
 *     private planning repository.
 *   - `query commit` with code paths commits in the public repository.
 *   - Every other command is delegated verbatim to the real gsd-tools.
 *
 * The shim is intentionally small and only covers the flags the workflows use:
 * `--files`, `--files-removed`, `--amend`, `--no-verify`, `--raw`.
 * Branching strategies other than `none` are not implemented here; this project
 * uses `none`. The real tool remains at GSD_REAL_TOOLS or
 * ~/.claude/gsd-core/bin/gsd-tools.cjs.
 */
'use strict';

const { spawnSync } = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');

const ROOT = path.resolve(__dirname, '..', '..');
const PLANNING = path.join(ROOT, '.planning');
const REAL = process.env.GSD_REAL_TOOLS ||
  path.join(os.homedir(), '.claude', 'gsd-core', 'bin', 'gsd-tools.cjs');

function die(message, code) {
  process.stderr.write(`gsd-tools shim: ${message}\n`);
  process.exit(code === undefined ? 1 : code);
}

if (!fs.existsSync(REAL)) {
  die(`real gsd-tools not found at ${REAL}; set GSD_REAL_TOOLS`);
}

function delegate(args) {
  const child = spawnSync(process.execPath, [REAL, ...args], { stdio: 'inherit' });
  if (child.error) die(`could not run ${REAL}: ${child.error.message}`);
  process.exit(child.status === null ? 1 : child.status);
}

function isCommitInvocation(args) {
  const verb = args[0] === 'query' ? args[1] : args[0];
  return verb === 'commit';
}

function commitArgs(args) {
  const out = { message: [], files: [], removed: [], amend: false, noVerify: false, raw: false };
  const start = args[0] === 'query' && args[1] === 'commit' ? 2 : 1;
  let list = null;
  for (let i = start; i < args.length; i += 1) {
    const a = args[i];
    if (a === '--files') { list = 'files'; continue; }
    if (a === '--files-removed') { list = 'removed'; continue; }
    if (a === '--amend') { out.amend = true; list = null; continue; }
    if (a === '--no-verify') { out.noVerify = true; list = null; continue; }
    if (a === '--raw') { out.raw = true; list = null; continue; }
    if (a.startsWith('--')) { list = null; continue; }
    if (list === null) out.message.push(a);
    else out[list].push(a);
  }
  return out;
}

function runGit(cwd, argv) {
  return spawnSync('git', ['-C', cwd, ...argv], { encoding: 'utf8' });
}

function emit(result, raw, rawText) {
  if (raw) process.stdout.write(`${rawText}\n`);
  else process.stdout.write(`${JSON.stringify(result)}\n`);
}

function commitIn(cwd, message, files, removed, amend, noVerify, all) {
  const staged = [];
  if (all) {
    const addAll = runGit(cwd, ['add', '-A']);
    if (addAll.status !== 0) return { failed: addAll.stderr || addAll.stdout };
  } else {
    for (const file of files) {
      const abs = path.isAbsolute(file) ? file : path.resolve(ROOT, file);
      if (!fs.existsSync(abs)) continue; // explicit missing files are skipped
      const rel = path.relative(cwd, abs);
      const add = runGit(cwd, ['add', '--', rel]);
      if (add.status !== 0) return { failed: add.stderr || add.stdout };
      staged.push(rel);
    }
  }
  for (const file of removed) {
    const abs = path.isAbsolute(file) ? file : path.resolve(ROOT, file);
    const rel = path.relative(cwd, abs);
    const rm = runGit(cwd, ['rm', '--cached', '--ignore-unmatch', '--', rel]);
    if (rm.status !== 0) return { failed: rm.stderr || rm.stdout };
  }
  const diff = runGit(cwd, ['diff', '--cached', '--quiet']);
  if (diff.status === 0) return { nothing: true };
  const argv = ['commit', '-m', message];
  if (amend) argv.push('--amend');
  if (noVerify) argv.push('--no-verify');
  const commit = runGit(cwd, argv);
  if (commit.status !== 0) return { failed: commit.stderr || commit.stdout };
  const hash = runGit(cwd, ['rev-parse', '--short', 'HEAD']);
  return { hash: hash.status === 0 ? hash.stdout.trim() : null };
}

function isPlanningPath(file) {
  const abs = path.isAbsolute(file) ? file : path.resolve(ROOT, file);
  const rel = path.relative(PLANNING, abs);
  if (rel === '') return true; // the planning root itself (default scope)
  return !rel.startsWith('..') && !path.isAbsolute(rel);
}

function planningRepoPresent() {
  return fs.existsSync(path.join(PLANNING, '.git'));
}

function commitDocsEnabled() {
  try {
    const config = JSON.parse(fs.readFileSync(path.join(PLANNING, 'config.json'), 'utf8'));
    return config.commit_docs !== false;
  } catch {
    return true;
  }
}

function handleCommit(args) {
  const parsed = commitArgs(args);
  const message = parsed.message.join(' ');
  if (!message && !parsed.amend) die('commit message required');
  const explicit = parsed.files.length > 0 || parsed.removed.length > 0;
  const files = explicit ? parsed.files : [];
  const planningFiles = files.filter(isPlanningPath);
  const codeFiles = files.filter((f) => !isPlanningPath(f));
  const planningRemoved = parsed.removed.filter(isPlanningPath);
  const codeRemoved = parsed.removed.filter((f) => !isPlanningPath(f));
  const planningAll = !explicit; // the real helper's default scope is .planning/

  // Code first, so a mixed commit reports the public commit hash.
  let codeResult = null;
  if (codeFiles.length > 0 || codeRemoved.length > 0) {
    codeResult = commitIn(ROOT, message, codeFiles, codeRemoved, parsed.amend, parsed.noVerify);
    if (codeResult.failed) {
      emit({ committed: false, hash: null, reason: 'commit_failed', error: codeResult.failed }, parsed.raw, 'failed');
      process.exit(1);
    }
  }

  let planningResult = null;
  if (planningAll || planningFiles.length > 0 || planningRemoved.length > 0) {
    if (!planningRepoPresent()) {
      planningResult = { skipped: true };
    } else if (!commitDocsEnabled()) {
      planningResult = { skipped: true };
    } else {
      planningResult = commitIn(PLANNING, message, planningFiles, planningRemoved, parsed.amend, parsed.noVerify, planningAll);
      if (planningResult.failed) {
        emit({ committed: false, hash: null, reason: 'commit_failed', error: planningResult.failed }, parsed.raw, 'failed');
        process.exit(1);
      }
    }
  }

  if (codeResult && codeResult.hash) {
    emit({ committed: true, hash: codeResult.hash, reason: 'committed' }, parsed.raw, codeResult.hash);
    return;
  }
  if (planningResult && planningResult.hash) {
    emit({ committed: true, hash: planningResult.hash, reason: 'committed' }, parsed.raw, planningResult.hash);
    return;
  }
  if (planningResult && planningResult.skipped) {
    emit({ committed: false, skipped: true, hash: null, reason: 'skipped_gitignored' }, parsed.raw, 'skipped');
    return;
  }
  emit({ committed: false, hash: null, reason: 'nothing_to_commit' }, parsed.raw, 'nothing_to_commit');
}

const args = process.argv.slice(2);
if (isCommitInvocation(args)) handleCommit(args);
else delegate(args);
