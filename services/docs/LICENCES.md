# 15T.10C — Free Developer Preview licences

Prerequisite: 15T.10B applied. This is an incremental patch, not a fresh source tree. Licence enforcement is opt-in; the existing local development workflow is preserved with the shipped disabled configuration. No live endpoint or signing key is bundled.

## What is implemented

- Account-bound entitlement to each of Worlds, Studio and Engine. Schools keeps its existing authentication; Learn is not released.
- Registered installation UUID and platform, scoped to an authenticated account. Product activation records retain first/last issuance timestamps. These are activation counts, not proof of a completed download, actual launch or a unique physical device.
- Authenticated `POST /v1/licences/activate` (body `{productId,installationId,platform}`), `POST /v1/licences/list` (empty body), and `POST /v1/licences/revoke-device` (body `{installationId}`). The account is resolved exclusively from the validated access token; it is never accepted from the client. The activation request must target a visible native built-in product. Grants are idempotent via composite database keys. Activation uses a serializable transaction; retry a transaction conflict. Revocation disables subsequent issuance for that account/installation pair.
- Seven-day signed offline tickets using a separate RSA signing key. Signature, purpose, account, installation ID, product, platform and issue/expiry are verified. No OAuth access token is stored on disk. The installation identifier is random, not collected from hardware identifiers.
- Desktop Hub: Product licences panel, acquire/renew, registered installations list, revoke, clear offline licences/sign out. GUI install requires a current signed-in session when licensing is enabled; launch can use a valid cached ticket or obtain a new one when signed in. Hub CLI checks cached tickets for protected installs/launches. Android Hub: Settings contains Worlds licence status, acquire/renew and clear local licence. Install obtains an online ticket; launch uses a valid offline ticket. Android users can manage devices through desktop Hub for now.

## Local verification and database setup

From the applied source tree (PowerShell):

```powershell
cd D:\eleeveon-engine\services
npm install
npm test
npm run db:deploy
npm run db:seed
npm run build
```

Use the existing Services `.env` and PostgreSQL database from 15T.10A/B. The migration adds tables only. Do not reset/drop the database. First test with accounts/licensing disabled, then configure an HTTPS OIDC provider following `ACCOUNTS.md` and a trusted HTTPS API. The database migration, full NestJS build and live HTTP tests have not been run in the delivery environment.

## Publisher configuration (after the identity provider is working)

Generate a dedicated publisher RSA private key in a protected directory **outside the source repository**. The directory must already exist and have access restricted to the publisher/service account. Never distribute the private key to Hub users or reuse the Hub updater key. Use Windows ACLs to protect it; Unix file mode 0600 alone is not a Windows ACL. Keep a protected backup. The key generator refuses to overwrite an existing key or public config file.

```powershell
# Run from D:\eleeveon-engine\services; use your own secure key directory.
node lib/licence-key.cjs generate 'D:\PublisherSecrets\licence-key.pem' 'D:\PublisherSecrets\licence-public.json'
```

If the key exists, use `public` instead of `generate` with an unused output filename. Set the following in the existing server `.env` only after accounts work:

```dotenv
ENABLE_LICENCES=true
LICENCE_PRIVATE_KEY_FILE=D:/PublisherSecrets/licence-key.pem
```

Copy **only the public** JSON config into the Hub source:

```powershell
Copy-Item 'D:\PublisherSecrets\licence-public.json' 'D:\eleeveon-engine\eleeveon_ui\assets\licence-config.json' -Force
```

Ensure `eleeveon_ui/assets/accounts-config.json` points at the same trusted issuer and API as the server. Reinstall desktop Hub, rebuild Android Hub, and test using an account from that provider. The public config enables licence enforcement in the delivered Hub builds. Do not enable it in distribution builds until the backend and sign-in work reliably.

## Acceptance checks

1. Sign in and acquire a Worlds licence. The account receives one product entitlement and an installation activation. Repeated acquisition renews the same records, not a duplicate entitlement.
2. Install/launch a compatible package through Hub. Disconnect the network and launch again using the signed offline ticket. Repeat after closing and reopening Hub. Sign-out clears offline access; closing the application does not.
3. Sign in with another account and verify that the former account's local ticket is cleared. Attempt to use tampered or expired tickets and tickets for a different product/installation/platform; they must fail.
4. From a different signed-in device, revoke a registered installation. It must fail its next activation/renewal. Already issued offline tickets remain valid up to expiry; immediate remote revocation while offline is impossible. The same revoked installation ID cannot renew; a new installation can register. This preview does not enforce a device limit.
5. Verify the license-disabled local developer workflow and Schools PWA still work. Use real Windows and Android hardware for acceptance.

## Remaining security boundaries

This is **not DRM**. The enforcement is currently in Hub, not inside the independent Worlds/Studio binaries, Engine SDK, OS shortcuts or external package installer. A copied application may run outside Hub, and a sufficiently privileged user can modify local software, copy the installation identity and ticket together, or change the system clock. Before public account-required distribution, add runtime verification and device proof-of-possession, signed production release catalogs, OS-protected installation state, clock/renewal hardening, replay/abuse controls and rate limits, privacy/retention policies, key rotation and live end-to-end security tests. The package intentionally does not claim those are implemented. Do not count activations as telemetry of actual usage. No hardware identifiers, passwords, payment information or secret keys are added to the client. Payments, limits, admin entitlement revocation UI and production telemetry are deferred. The existing in-memory account session requires a fresh sign-in to renew after expiry.

## Tests

`npm test` runs Node contract tests without a live provider/database. `python tests/test_hub_licences.py` from the repository root runs Node-generated signatures through the Python verifier with a temporary key and tests installation store, account switching and disabled configuration. The full Hub Python regression suite can be run with `python -m unittest discover -s tests -p 'test_hub*.py'` (requires a display, Pillow, Node and Java for relevant tests). Android native licence integration still requires full Android SDK compilation and device testing.
