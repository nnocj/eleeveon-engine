# 15P.17 — Shared application services

Eleeveon Hub, Eleeveon Applications, Eleeveon Studio and Eleeveon Engine share a general-purpose C++17 services API (`eleeveon/application/Services.hpp`). Raylib remains the production backend; the services API has no graphics dependency. It builds into `eleeveon_engine` and reuses existing `platform::Storage` and `platform::HostLifecycle` rather than creating duplicate implementations.

The host supplies a trusted writable directory. `Services(root, "eleeveon.worlds")` creates an app-specific subdirectory; Studio, Hub and other apps use their own stable dotted IDs. For managed desktop packages, use `user-data/` relative to the application working directory. Android uses the private runtime directory established by its existing startup preparation. Do not store writable state in package payloads. Existing Zevotu settings, saves and custom music remain in their existing locations; no migration or gameplay settings replacement is attempted in this stage. The Worlds launcher now records startup, caught exception termination and normal shutdown. If diagnostics cannot initialize, the launcher continues. Existing Android lifecycle hooks are unchanged; other apps can call `suspend`, `resume`, `stop` on the service as appropriate.

## APIs and safeguards

- Versioned settings file (`settings.v1`) with strict bounded key/value validation, quoted UTF-8 strings and same-directory temporary replacement; refuses malformed documents and interrupted transactions instead of silently overwriting them. 64 KiB maximum per document, 4 KiB maximum per value. Unknown valid keys are retained when callers read, change and save. Consumers interpret and validate their own values. No credentials or secrets should be stored here.
- Immutable save slots through the existing Storage class under `saves/`, 8 MiB per slot. New applications can use these without touching legacy Worlds files.
- Local diagnostic logs (`runtime.log` and `runtime.previous.log`), each capped at 256 KiB for generated records, with timestamp in Unix milliseconds, severity and sanitized message. No automatic upload, telemetry or collection of personal information. Do not log secrets. Logs are best-effort.
- Lifecycle transitions use existing `HostLifecycle`, with idempotent suspend/resume/stop and rejection of resume after stop. This is a reusable API, not a replacement for the Android event loop.
- Single writer, trusted local directory; not a cross-process lock, secure sandbox, encrypted store or power-loss recovery system. Do not edit settings or run package updates while the app is running. A stale `settings.v1.tmp` requires inspection and manual recovery after closing the app. Current and previous logs are not crash dumps.

## Host diagnostic tool

Build target `eleeveon-app-services` on desktop. From a working application directory (use `.exe` on Windows):

```
eleeveon-app-services user-data eleeveon.worlds paths
eleeveon-app-services user-data eleeveon.worlds check-settings
eleeveon-app-services user-data eleeveon.studio set ui.theme dark
eleeveon-app-services user-data eleeveon.studio get ui.theme
```

This CLI edits the new services settings only, not legacy gameplay preferences. It is a developer tool, not an installed Hub interface. Future Hub/Studio can call the same library. Generic packaging excludes `user-data/`, preserves it on upgrades and does not remove it on uninstall. The Windows release staging script now copies existing `user-data/` forward after sealing the payload. Legacy installer does not copy source user data into an installation; its uninstall retains installed data. No platform-specific data migration has been added.

## Verification scope

Linux headless C++ service and existing platform/session tests; package manager fixture tests (including new settings preservation); Android deployment fixture tests; host CLI round trip. Actual graphical Worlds startup, Android and Windows compilation and real-device lifecycle remain unverified. No APK, Hub or Studio binary included.
