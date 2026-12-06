# C4 Guard (license server + admin)

HTTP API for **C4.exe** license + HWID binding, with a browser admin panel (Guard-style workflow).

## Quick start (local)

```bat
cd guard-server
npm install
set GUARD_ADMIN_TOKEN=your-secret-admin-token
npm start
```

- API: `http://127.0.0.1:4789/api/v1/validate`
- Admin: `http://127.0.0.1:4789/admin/` (paste the same token in the UI)

Create a license in the admin panel, copy the key, then activate inside **C4.exe**.

## Client configuration

On the user PC, optional file:

`%ProgramData%\FeloniousSpoofer\guard.ini`

```ini
api_url=https://your-vps.example.com
```

Default if missing: `http://127.0.0.1:4789` (see `C4_GUARD_DEFAULT_API` in `app/guard.h` to change the build default).

## VDS deployment

Full steps (systemd + nginx + HTTPS + client `guard.ini`): see **[DEPLOY-VDS.md](DEPLOY-VDS.md)**.

## Production

- Put **HTTPS** in front (Caddy, nginx, or a cloud load balancer).
- Set a strong `GUARD_ADMIN_TOKEN`; never ship it in the client.
- Back up `guard-server/data/guard.db`.
- Open firewall **only** to 443; keep admin token private.

## API

### `POST /api/v1/validate`

```json
{ "key": "C4-....", "hwid": "<64 hex SHA-256>", "product": "c4" }
```

Response on success:

```json
{ "ok": true, "expires_at": 1735689600, "token": "...", "message": "..." }
```

### Admin (header `Authorization: Bearer <GUARD_ADMIN_TOKEN>`)

| Method | Path | Purpose |
|--------|------|---------|
| GET | `/admin/api/licenses` | List |
| POST | `/admin/api/licenses` | Create (`days`, optional `key`, `note`) |
| DELETE | `/admin/api/licenses/:id` | Delete |
| PATCH | `/admin/api/licenses/:id` | `action`: `disable`, `enable`, `reset_hwid`, `add_days`, `transfer` |

License keys are stored **hashed** (SHA-256); plain keys are shown only once at creation.