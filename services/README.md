# Eleeveon Services — 15T.10A

A separate NestJS/TypeScript service and PostgreSQL database. It is not required
for offline gameplay, local Hub installs or local Studio projects. The existing
Schools backend, accounts, tenant data and offline sync are untouched.

## Local developer setup (Windows PowerShell)

Prerequisites: Node.js 22 or 24 with npm, a reachable PostgreSQL server and an
operator with permission to create a dedicated database and role. Use your
existing PostgreSQL server if suitable, but never the Schools database. These
commands assume a fresh `eleeveon_services` database and role. In psql or pgAdmin
as an authorized database administrator, execute:

```sql
CREATE ROLE eleeveon_services LOGIN;
CREATE DATABASE eleeveon_services OWNER eleeveon_services;
```

In psql use `\password eleeveon_services` to set a strong password interactively
(or use pgAdmin's role password dialog). Do not put the password into shared
scripts. URL-encode special characters in the database URL password.

```powershell
cd D:\eleeveon-engine\services
Copy-Item .env.example .env # first setup only; do not overwrite an existing .env
notepad .env
npm install
npm run db:deploy
npm run build
npm run db:seed
npm test
npm start
```

Use your actual PostgreSQL host/port, user and password in `.env`. Keep it out
of source control. `npm install` resolves dependency ranges and generates a
local lockfile. Review and commit that lockfile after a successful build; use
`npm ci` on subsequent clean installs. The supplied Prisma 6.19 baseline uses
schema-based datasource configuration. It is intentionally not a claim of the
latest Prisma release. Dependency installation, compatibility and security
review are required before deployment.

In a second PowerShell window:

```powershell
cd D:\eleeveon-engine\services
node .\test\smoke.cjs
Invoke-RestMethod http://127.0.0.1:4100/v1/products
Invoke-RestMethod http://127.0.0.1:4100/v1/catalog
```

## HTTP API (read-only)

| Path | Purpose |
| --- | --- |
| GET /health | Service liveness |
| GET /health/ready | Database connectivity |
| GET /v1/products | Visible product registry (native, PWA, planned) |
| GET /v1/products/:id | Visible product detail; unknown is 404 |
| GET /v1/catalog | Existing Hub schemaVersion 1 release catalog |

Catalog returns `{"schemaVersion":1,"releases":[]}` by default. No fake release
URLs, hashes, sizes or version claims are seeded. Products are seeded idempotently
and existing product records preserved. Hub and Engine remain separate products;
Worlds is under Applications, Schools remains a PWA and Learn remains planned.
Hub's own signed update channel stays separate from the application catalog.

This phase adds no public mutation endpoints, identity provider, credentials,
account telemetry, licence enforcement, payments, or internet deployment. No
installation data is collected. Authentication (10B) and entitlements/devices
(10C) will add their own migrations; production release administration (10D)
will require authenticated roles, auditing and verified publisher signatures.

## Optional controlled preview release import

A local operator with DB write access can stage a catalog JSON in the existing
15T.9E format (including real package URL, size, SHA-256 and matching identity).
The server does not upload or download the artifacts itself. Only use packages
whose checksums, signatures, contents, and distribution rights have been reviewed.
Create a real catalog using the existing packaging tools; no example release is
published here. Use the registered product names and divisions from /v1/products.

```powershell
npm run catalog:stage -- D:\path\to\catalog.json
# Only for controlled unsigned developer-preview testing:
# Set ENABLE_UNSIGNED_PREVIEW_CATALOG=true in .env and restart service.
npm run catalog:publish-preview -- D:\path\to\catalog.json
npm run catalog:withdraw -- D:\path\to\catalog.json
```

Stage is idempotent for identical metadata, and rejects changed metadata for the
same release identity. Publication only accepts an exact existing draft or
already published record, and withdrawal cannot be reversed in this preview CLI.
Publish is transactional; duplicate targets and catalog size limits are enforced.
No auto-publication or automatic client install. Use distinct versions for
changed artifacts. Withdrawn releases disappear from freshly fetched catalogs;
cached clients may retain earlier metadata until refreshed (not revocation).
A hash from an unsigned catalog does not establish publisher authenticity.

## Connecting Hub later

Existing Windows and Android clients accept HTTPS catalog URLs only. The local
HTTP endpoint is for development smoke tests, not directly usable as a Hub
publisher URL. After secure hosting and publisher signing are implemented,
configure a valid HTTPS URL (proposed: `https://api.eleeveon.com/v1/catalog`).
No DNS or deployment is configured here. Keep the default listener bound to
127.0.0.1 and the unsigned release flag off. Do not expose this preview service
as a production public trust source. No changes to the current Hub clients or
native build are necessary for this phase.

## Verification and limitations

`npm test` exercises the dependency-free wire contract and configuration. The
HTTP smoke script needs a running service and migrated seeded database. The
build environment could not resolve registry.npmjs.org and had no PostgreSQL
server/client; therefore dependency installation, Prisma generation, TypeScript
compilation, migration application, database transaction behavior and HTTP smoke
checks have not been executed there. The package does not include node_modules,
a generated client, a dependency lockfile or compiled service. Test these on a
local disposable database before using a real deployment. Earlier Android and
Windows binary/device checks remain outstanding as documented in previous phases.

## 15T.10B update — account integration

The account migration and disabled-by-default OAuth resource endpoint are now
included. The preceding 10A scope statement describes the foundation before
this addition. See [Accounts setup and verification](docs/ACCOUNTS.md) for the
provider configuration, Windows/Android sign-in and production limitations.

### Developer Preview product licences (15T.10C)

See [LICENCES.md](docs/LICENCES.md) for account-bound entitlements, installation registration, signed offline tickets and opt-in publisher setup. The migration is additive; licensing is disabled in the shipped configuration.

## Publisher administration (15T.10D)

The optional `/admin/` dashboard is disabled by default. Follow
[`docs/ADMINISTRATION.md`](docs/ADMINISTRATION.md) to set up a dedicated OIDC
administrator client, explicit subject allowlist and HTTPS dashboard URL. It
requires the new database migration. The dashboard can stage and withdraw
releases, publish explicitly enabled unsigned developer previews, inspect
account/device/activation records, and revoke entitlements or devices.
Production signing and live acceptance tests remain outstanding.
