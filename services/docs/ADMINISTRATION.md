# 15T.10D — Publisher administration

This phase adds a responsive same-origin dashboard at `/admin/` and a separate
administrator API. It is disabled by default. It lists products, releases,
accounts (local IDs only), entitlements, devices, activations, and administrative
mutation audit records, with counts and pages of 50. It stages immutable release
metadata, publishes unsigned Developer Preview releases only when explicitly
enabled, withdraws releases, changes product visibility, and revokes devices or
entitlements. Revocation prevents new tickets; existing offline tickets may
remain valid for seven days. Counts are database records, not active users or
verified downloads. Activation counts are unique account/installation/product
records, not launches. No payment, file upload, product runtime enforcement,
production catalog signing or account deletion is provided. Hub self-update
signing remains a separate release process. Existing operator CLI commands are
unchanged and bypass dashboard audit; database administrators remain trusted.

## Configure after 15T.10B and 15T.10C

1. Follow `ACCOUNTS.md` to configure the trusted HTTPS Keycloak-compatible
   identity provider and resource introspection client. In the same realm,
   create a **separate public client** `eleeveon-admin`. Enable standard flow,
   require PKCE S256, disable implicit and direct grants and service accounts.
   Register the exact HTTPS redirect, e.g. `https://api.eleeveon.com/admin/`,
   and the exact origin `https://api.eleeveon.com` for token-endpoint CORS.
   Give this client's access tokens the `eleeveon-services` audience using the
   same introspection claim profile. Require MFA for admin accounts at the
   identity provider; do not grant this client to untrusted operators. No
   browser client secret is required. Actual provider and DNS are not deployed.
2. Obtain the immutable provider subject of each administrator from trusted
   provider records (not email, display name or unverified JWT). Use consistent
   subject identifiers for the realm. Add to your existing private `.env`:

   ```dotenv
   ENABLE_ADMIN=true
   ADMIN_SUBJECTS_JSON='["replace-with-real-provider-subject"]'
   ADMIN_DASHBOARD_URL=https://api.eleeveon.com/admin/
   ```

   Set the URL to your real, owned HTTPS origin. The API permits only tokens
   issued to `eleeveon-admin` and matching allowlisted subjects, not ordinary
   Hub tokens. Admin tokens cannot use the normal Hub account API. Remove a
   subject and restart Services to revoke dashboard access. Keep the allowlist
   small. Do not expose the environment or include secrets in source control.
3. In the `services` directory, using the existing database configuration:

   ```powershell
   npm install
   npm run db:deploy
   npm run build
   npm test
   npm start
   ```

   Apply migrations first to a disposable database and back up any real data.
   Deploy the `admin/` and `lib/` directories alongside `dist/`. Use a reverse
   proxy with TLS, restrictive access to `/admin/` and `/v1/admin/` (VPN/IP
   allowlist recommended), request limits, rate limits, authorization-header
   and query-string redaction. Disable access logs of OAuth callback queries.
   The browser stores the short-lived PKCE verifier/state in sessionStorage
   during redirect; access tokens remain in memory. Local sign-out does not
   terminate provider SSO. Refresh requires sign-in again. No refresh tokens
   are retained. Review real provider CORS and callback behavior before use.
4. Visit the exact configured `/admin/` URL, sign in as an approved account,
   and verify overview and all record pages. No deployment is implied by this
   package. If enabled, the API re-introspects each request.

## Releases

Prepare a sealed package with the existing package builder; host it at an
owned HTTPS URL. Generate and independently verify the hash and byte count.
Choose Releases → Stage release and paste a single release object matching
`lib/catalog.cjs`. See `README.md` for the catalog contract. Android records
include `packageName` and `minApi`. The dashboard does not fetch or verify the
binary itself, so the operator must verify its content before publication.
Published records are immutable; stage a new version for different bytes.
`ENABLE_UNSIGNED_PREVIEW_CATALOG=true` enables the explicit preview publish
button. Leave it false for production until catalog signing is implemented.
Withdrawal removes the record from new catalog fetches, not installed copies
or offline caches. Hiding a product also blocks future activations. Dashboard
mutations and their audit rows commit together in serializable transactions;
retry conflicts. Revocation is deliberately one-way in this UI.

## Acceptance checks

- Migrate a test PostgreSQL database; build and start NestJS. Test no token,
  ordinary Hub token, admin client token from non-allowlisted subject, expired
  token, disabled admin, and correct admin on every read/write route.
- Verify browser PKCE state and callback cancellation, HTTPS origin, token
  exchange and no bearer/query logging. Test mobile browser and system themes.
- Stage a real test release, reject altered bytes under the same version,
  publish with preview off/on, verify both Hub clients accept the public
  catalog, withdraw and confirm it disappears. Check transaction/audit rollback.
- Activate a test installation, revoke entitlement/device and confirm renewal
  denied; verify expiry on existing offline tickets. Confirm pagination and
  account privacy. Confirm audit records and backups; CLI mutations are not
  audited here. Do not deploy broadly until authentication, migrations and
  the live acceptance tests succeed.

Host tests use a fake Prisma adapter and simulated introspection. They cannot
replace actual PostgreSQL transactions, NestJS integration or browser/provider
acceptance tests. No npm packages or live identity provider were available in
this environment.
