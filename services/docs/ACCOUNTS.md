# 15T.10B — Eleeveon Accounts developer-preview integration

## Architecture and scope

Eleeveon Services is the OAuth resource server. A separately operated, trusted
Keycloak-compatible OpenID Connect provider supplies login, registration, email
verification, MFA, password recovery and browser sessions. This phase implements
client-side Authorization Code + PKCE (S256), server-side OAuth token
introspection (RFC 7662), and mapping the provider's immutable `iss` + `sub` to a
local Account UUID. It does not implement or deploy an authorization server. It
uses verified access-token identity, not unverified ID-token claims; no password
or refresh token is stored by Hub. Schools' existing authentication and tenant
permissions are unchanged. No entitlement enforcement yet (15T.10C).

The supported provider profile uses Keycloak realm endpoints relative to the
configured HTTPS issuer. Other OIDC providers require an adapter; do not assume
arbitrary providers have these endpoint paths or introspection claims. Read the
provider documentation and run a real integration test before public rollout.

## 1. Configure the identity provider

Use an appropriately maintained Keycloak installation with valid HTTPS, e.g.
`https://accounts.eleeveon.com/realms/eleeveon` (proposed, NOT deployed). Use its
production guidance for database, hostname, secrets, TLS, security updates,
email delivery, rate limiting and backups. Keep the admin console restricted.
Create an `eleeveon` realm. Enable user registration and verify-email flows only
once email delivery is configured, and enforce a password and MFA policy as
appropriate. The public provider login screen is where credentials are entered.

Create two OIDC public clients, exactly:

| Client ID | Redirect |
| --- | --- |
| `eleeveon-hub-desktop` | `http://127.0.0.1:*/oauth/callback` if supported by provider; Keycloak loopback port handling may require registration as `http://127.0.0.1/oauth/callback` and verification of dynamic port matching |
| `eleeveon-hub-android` | `com.eleeveon.hub://oauth/callback` |

Enable Standard Flow; disable client authentication, implicit flow, direct access
grants and service accounts on both public clients. Require PKCE S256 at the
provider for both clients. No wildcard redirect hosts or unrestricted origins.
Confirm the exact loopback redirect pattern for your provider/version, using its
RFC 8252 dynamic-port support. Reject any non-loopback redirect. Native apps use
an external browser, not a WebView. Android custom-scheme redirects can be
claimed by another installed app; PKCE protects the code exchange but not denial
of service. Use verified HTTPS Android App Links before production and configure
Digital Asset Links for the actual release signing certificate.

Create `eleeveon-services` as a confidential OIDC client for introspection only.
Enable client authentication and generate a strong unique client secret. Disable
interactive and direct/password grants and unused service-account features.
Configure a dedicated Audience protocol mapper on both native clients so that
**access tokens** include `eleeveon-services` in `aud`. Do not give arbitrary
clients this audience. Use ordinary bearer access tokens with introspection
claims `active: true`, `iss`, `sub`, `aud`, `exp`, `typ: Bearer`, and `azp` or
`client_id` matching the native client. If both authorized-client claims are
present they must agree. Disable lightweight token configurations that omit
required claims unless introspection provides them. Use short-lived access
tokens (e.g. 5 minutes during initial testing). This deliberately narrow profile
fails closed if the response differs. Review this profile against the deployed
provider before enabling.

References: https://www.rfc-editor.org/info/rfc8252/ ;
https://www.rfc-editor.org/info/rfc7662/ ;
https://www.keycloak.org/securing-apps/oidc-layers .

## 2. Configure Services

Preserve the existing `.env`; append these variables manually after creating
the provider. Use the exact real issuer and keep the secret on the server only.

```dotenv
ENABLE_ACCOUNTS=true
OIDC_ISSUER=https://accounts.eleeveon.com/realms/eleeveon
OIDC_RESOURCE_CLIENT_ID=eleeveon-services
OIDC_RESOURCE_CLIENT_SECRET=<your-real-server-only-secret>
```

Do not commit `.env` or paste secrets in logs. Deploy the new migration and
rebuild using the existing Services README. Put Services behind a trusted HTTPS
reverse proxy with an appropriate request-body limit, authorization-header
redaction, rate limits and per-IP concurrency limits before exposing the API.
No bearer token or provider response should be logged. The endpoint introspects
every account request, so no local cache can outlive token expiry or an inactive
provider response. Introspection availability is required to create a session.

`POST /v1/account/session` requires `Authorization: Bearer <access token>` and
returns `201 {"schemaVersion":1,"accountId":"<uuid>"}`. It creates the local
identity on first authenticated use and reuses it for the same issuer/subject.
An invalid token yields 401; disabled provider or unavailable provider/database
yields 503. A local account has no entitlement or device record yet. Provider
registration and recovery are not implemented in Services itself. The provider
must use consistent non-pairwise subject identifiers for both native clients
if the same user is to map to the same local Account.

## 3. Configure the clients

Edit the bundled `eleeveon_ui/assets/accounts-config.json` in the source before
staging Hub. This is public configuration (not a secret), distributed as part
of the sealed/installed Hub assets, not fetched from a user-entered catalog.
Use the same trusted issuer as the API, and your real HTTPS API base:

```json
{"schemaVersion":1,"issuer":"https://accounts.eleeveon.com/realms/eleeveon","apiBase":"https://api.eleeveon.com"}
```

The delivered config has blank values. Do NOT configure fake or unowned domains.
Reinstall desktop Hub with `Install-EleeveonHub.cmd`. Rebuild Android Hub with
`scripts/hub_android.py build` using the configured Android environment, then
install with the existing deployment command. Windows version is 0.1.2; Android
versionCode 2 (0.1.1-platform-preview). Both use browser sign-in and independently
random state and S256 PKCE verifier. Sign-in is a temporary in-memory session;
restart or expiration requires new login. Local sign-out does not terminate the
provider's browser SSO session or revoke tokens. No ID token claims are used by
these clients, and no refresh token is requested or retained for offline use.
Android process death during browser sign-in requires starting again. The
existing local catalog, offline games and saved PWAs remain usable without login.

## 4. Acceptance checklist (not executed in this environment)

- Apply migration on a disposable PostgreSQL database, generate Prisma client,
  compile NestJS and test the endpoint against a real configured provider.
- Register and verify a test account in the provider; sign in from Windows and
  Android using the same account and confirm the same UUID is returned.
- Verify cancellation, expiry, wrong audience, wrong client, tampering and revoked
  token behavior. Confirm neither authorization headers, browser callback query
  parameters nor provider tokens appear in production logs.
- Test random desktop ports, Android browser handoff and process death; exercise
  login and sign-out from actual devices. Confirm malicious Android callback
  schemes cannot redeem codes (verified App Links are a production requirement).
- Review rate limiting, database backups, provider hardening and TLS configuration.
  No production release until all relevant acceptance checks pass.

## Verification performed

Dependency-free Node tests exercise provider configuration, bearer parsing,
strict introspection claims and mocked HTTP responses; Python tests exercise
PKCE, callback state and issuer validation, real ephemeral loopback callback
with mocked token/API responses, and installer staging. Existing Hub regression
suite ran under Linux/Xvfb. The Android SDK, live provider and PostgreSQL/NestJS
runtime are unavailable in this environment. Android Java app compilation,
Prisma migration application and real authentication remain unverified.
