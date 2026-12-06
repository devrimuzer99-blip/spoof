# C4 license gate (client + server)

## User flow

1. User starts `C4.exe` → license window (key only).
2. HWID is computed in the background for server-side binding only (not shown in the client UI).
3. Default license length when you create a key in the admin panel is **3 days** (configurable per key).
4. Client calls your Guard server; on success the key is saved with DPAPI under `%ProgramData%\FeloniousSpoofer\guard.lic`.
5. CLI commands (`apply`, `scan`, …) reuse the cached session until expiry, then re-validate online.

## Operator setup

1. Deploy [`guard-server`](../guard-server/README.md).
2. Point clients at your API via `guard.ini` or rebuild with a production `C4_GUARD_DEFAULT_API`.
3. Create keys in the admin panel (3-day default); send the user only the key.

## HWID reset / transfer

Use the admin panel **Reset HWID** or **Set HWID** so a customer can move to a new machine without issuing a new key.