'use strict';

const crypto = require('crypto');
const fs = require('fs');
const path = require('path');
const express = require('express');

const PORT = Number(process.env.GUARD_PORT || 4789);
const ADMIN_TOKEN = process.env.GUARD_ADMIN_TOKEN || 'change-me-in-production';
const DATA_PATH = process.env.GUARD_DB || path.join(__dirname, '..', 'data', 'licenses.json');

const app = express();
app.use(express.json({ limit: '32kb' }));

const dataDir = path.dirname(DATA_PATH);
fs.mkdirSync(dataDir, { recursive: true });

function loadStore() {
  if (!fs.existsSync(DATA_PATH)) {
    return { next_id: 1, licenses: [] };
  }
  try {
    return JSON.parse(fs.readFileSync(DATA_PATH, 'utf8'));
  } catch {
    return { next_id: 1, licenses: [] };
  }
}

function saveStore(store) {
  const temp = DATA_PATH + '.tmp';
  fs.writeFileSync(temp, JSON.stringify(store, null, 2), 'utf8');
  fs.renameSync(temp, DATA_PATH);
}

function sha256(text) {
  return crypto.createHash('sha256').update(text, 'utf8').digest('hex');
}

function normalizeKey(key) {
  return String(key || '')
    .trim()
    .toUpperCase()
    .replace(/\s+/g, '');
}

function randomKey() {
  const part = () => crypto.randomBytes(2).toString('hex').toUpperCase();
  return `C4-${part()}-${part()}-${part()}-${part()}`;
}

function now() {
  return Math.floor(Date.now() / 1000);
}

function rowToLicense(row) {
  if (!row) return null;
  return {
    id: row.id,
    key_hint: row.key_hint,
    hwid: row.hwid,
    active: row.active === 1 || row.active === true,
    expires_at: row.expires_at,
    created_at: row.created_at,
    updated_at: row.updated_at,
    note: row.note || '',
    expired: row.expires_at < now(),
  };
}

function findByHash(store, hash) {
  return store.licenses.find((lic) => lic.key_hash === hash);
}

function findById(store, id) {
  return store.licenses.find((lic) => lic.id === id);
}

function requireAdmin(req, res, next) {
  const auth = req.headers.authorization || '';
  const token = auth.startsWith('Bearer ') ? auth.slice(7) : '';
  if (!token || token !== ADMIN_TOKEN) {
    res.status(401).json({ error: 'unauthorized' });
    return;
  }
  next();
}

app.get('/api/v1/health', (_req, res) => {
  res.json({ ok: true, service: 'c4-guard', time: now() });
});

app.post('/api/v1/validate', (req, res) => {
  const key = normalizeKey(req.body?.key);
  const hwid = String(req.body?.hwid || '').trim().toUpperCase();
  const product = String(req.body?.product || '');
  if (!key || !hwid) {
    res.status(400).json({ ok: false, message: 'key and hwid required' });
    return;
  }
  if (product && product !== 'c4') {
    res.status(400).json({ ok: false, message: 'unknown product' });
    return;
  }

  const store = loadStore();
  const hash = sha256(key);
  const row = findByHash(store, hash);
  if (!row) {
    res.json({ ok: false, message: 'Invalid license key.' });
    return;
  }
  if (row.active !== 1) {
    res.json({ ok: false, message: 'License disabled.' });
    return;
  }
  if (row.expires_at < now()) {
    res.json({ ok: false, message: 'License expired.' });
    return;
  }
  if (row.hwid && row.hwid !== hwid) {
    res.json({ ok: false, message: 'License bound to another PC (HWID mismatch).' });
    return;
  }
  if (!row.hwid) {
    row.hwid = hwid;
    row.updated_at = now();
    saveStore(store);
  }
  const token = crypto.randomBytes(16).toString('hex');
  res.json({
    ok: true,
    expires_at: row.expires_at,
    token,
    message: `Licensed until ${new Date(row.expires_at * 1000).toISOString().slice(0, 10)}.`,
  });
});

app.get('/admin/api/licenses', requireAdmin, (_req, res) => {
  const store = loadStore();
  const licenses = store.licenses
    .slice()
    .sort((a, b) => b.id - a.id)
    .map(rowToLicense);
  res.json({ licenses });
});

app.post('/admin/api/licenses', requireAdmin, (req, res) => {
  const days = Number(req.body?.days || 3);
  const note = String(req.body?.note || '');
  const key = normalizeKey(req.body?.key) || randomKey();
  const hash = sha256(key);
  const store = loadStore();
  if (findByHash(store, hash)) {
    res.status(409).json({ error: 'key_exists' });
    return;
  }
  const expires = now() + Math.max(1, days) * 86400;
  const t = now();
  const id = store.next_id++;
  store.licenses.push({
    id,
    key_hash: hash,
    key_hint: key.slice(-8),
    hwid: null,
    active: 1,
    expires_at: expires,
    created_at: t,
    updated_at: t,
    note,
  });
  saveStore(store);
  res.status(201).json({ id, key, expires_at: expires });
});

app.delete('/admin/api/licenses/:id', requireAdmin, (req, res) => {
  const id = Number(req.params.id);
  const store = loadStore();
  const before = store.licenses.length;
  store.licenses = store.licenses.filter((lic) => lic.id !== id);
  if (store.licenses.length === before) {
    res.status(404).json({ error: 'not_found' });
    return;
  }
  saveStore(store);
  res.json({ ok: true });
});

app.patch('/admin/api/licenses/:id', requireAdmin, (req, res) => {
  const id = Number(req.params.id);
  const store = loadStore();
  const row = findById(store, id);
  if (!row) {
    res.status(404).json({ error: 'not_found' });
    return;
  }
  const action = String(req.body?.action || '');
  const t = now();
  if (action === 'disable') {
    row.active = 0;
    row.updated_at = t;
  } else if (action === 'enable') {
    row.active = 1;
    row.updated_at = t;
  } else if (action === 'reset_hwid') {
    row.hwid = null;
    row.updated_at = t;
  } else if (action === 'add_days') {
    const days = Number(req.body?.days || 0);
    row.expires_at = Math.max(row.expires_at, now()) + Math.max(1, days) * 86400;
    row.updated_at = t;
  } else if (action === 'transfer') {
    const hwid = String(req.body?.hwid || '').trim().toUpperCase();
    if (!hwid) {
      res.status(400).json({ error: 'hwid_required' });
      return;
    }
    row.hwid = hwid;
    row.updated_at = t;
  } else {
    res.status(400).json({ error: 'unknown_action' });
    return;
  }
  saveStore(store);
  res.json({ license: rowToLicense(row) });
});

app.use('/admin', express.static(path.join(__dirname, '..', 'public', 'admin')));

const HOST = process.env.GUARD_HOST || '0.0.0.0';

app.listen(PORT, HOST, () => {
  console.log(`C4 Guard listening on http://${HOST}:${PORT}`);
  console.log(`Local admin: http://127.0.0.1:${PORT}/admin/`);
  console.log(`Data file: ${DATA_PATH}`);
  console.log('Remote clients: guard.ini -> api_url=http://YOUR_PUBLIC_IP:' + PORT);
  if (ADMIN_TOKEN === 'change-me-in-production') {
    console.log('WARNING: set GUARD_ADMIN_TOKEN to a strong secret.');
  }
});