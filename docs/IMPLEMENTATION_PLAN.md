# Security Audit and Implementation Plan

## Target

Deliver two related outputs while preserving the original project:
1. A reduced, hardened Windhawk build containing only the agreed features.
2. A separate native Windows application, with no dependency on Windhawk.

Selected features: media, clock, weather, lyrics, visualizer, hardware, notifications, Bluetooth, Shazam, and manual quick lookup.

Explicitly excluded from the selected build: clipboard previews, File Tray, calendar dashboard, camera/microphone privacy indicators, Caps/NumLock alerts, focus timer, USB/progress alerts, volume/brightness flyouts, and game overlay.

## Work phases

### 0. Baseline and source preservation
- Work only on `security-audit`; do not modify `main`.
- Record the original source revision and security observations.
- Keep the original single-file mod available for diffing and rollback.
- Establish a change log and Windows validation checklist.

### 1. Windhawk hardening
- Remove excluded features completely, including UI, settings, listeners, hooks, workers, caches, and unused imports/dependencies.
- Consolidate HTTP requests into a bounded, HTTPS-only client with timeout, status, cancellation, host, and redirect controls.
- Disable weather by default and require an explicitly configured city.
- Disable Shazam by default; require a user action and use system loopback by default. Microphone use, if retained, is a separate explicit opt-in.
- Keep audio visualizer capture demand-driven.
- Make notification permission requests from the UI thread and handle denial without breaking other features.
- Document local storage and external-service data flows.

### 2. Windhawk validation
- Build with the supported Windhawk toolchain and inspect compiler output.
- Run on a clean Windows VM/Sandbox.
- Observe network, filesystem, registry, child-process, hook, and audio-device activity.
- Test every kept feature, disabled states, offline mode, denied permissions, shutdown, and cache deletion.
- Do not label the build hardened until these tests are recorded.

### 3. Standalone application foundation
- Create a separate C++23 / Win32 application project.
- Separate application lifecycle, overlay window, rendering, settings, platform adapters, and feature modules.
- Use Direct2D / DirectWrite for native rendering, with explicit ownership of worker threads and cancellation.
- Start with clock, hardware telemetry, and media-session integration; then port the remaining selected features.
- Do not carry over Windhawk hooks, tool-mod bootstrap, or Windhawk storage APIs.

### 4. Standalone feature port
- Port weather and lyrics behind the hardened network client.
- Port visualizer and Shazam behind explicit audio-consent controls.
- Port Bluetooth and notification access with clear permission handling.
- Port manual lookup without clipboard reading.
- Add settings, diagnostics, cache management, and graceful shutdown.

### 5. Packaging and release
- Validate the Windows package identity and capability requirements for notification and media-session APIs on supported Windows versions.
- Choose MSIX or sparse-package identity if required by the selected Windows APIs; verify the exact requirements during implementation.
- Provide signed release artifacts, checksums, privacy/security documentation, upgrade/uninstall tests, and a reproducible build process.

## Acceptance criteria

- No unexplained network activity while idle.
- Disabled weather and disabled Shazam generate no requests.
- Weather queries use only the city entered by the user.
- Shazam sends a fingerprint only after user activation; no microphone capture without explicit opt-in.
- Visualizer audio capture stops when not needed.
- Notification permission denial does not prevent other features from working.
- No clipboard listener or excluded feature remains in the selected build.
- All workers, hooks, audio clients, and listeners stop on exit.
- Cache deletion removes documented cached data.
- Standalone build and package are validated separately from the Windhawk mod.

## Current status

- `security-audit` branch created from `main`.
- Source-level baseline review recorded in `docs/SECURITY.md`.
- No claim of runtime validation or completed hardening is made yet.
