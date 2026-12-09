# Security Audit and Implementation Plan

## Target

Deliver two related outputs while preserving the original project:
1. A reduced Windhawk build containing only the agreed features.
2. A separate native Windows application with no dependency on Windhawk.

Selected features: media, clock, weather, lyrics, visualizer, hardware, notifications, Bluetooth, Shazam, and manual quick lookup.

Excluded features: clipboard previews, File Tray, calendar dashboard, camera/microphone privacy indicators, Caps/NumLock alerts, focus timer, USB/progress alerts, volume/brightness flyouts, and game overlay.

## Work phases

### 0. Baseline and source preservation
- Work only on `security-audit`; do not modify `main`.
- Preserve the original source revision for diffing and rollback.
- Record the review findings and a Windows validation checklist.

### 1. Windhawk hardening
Committed on the branch:
- Weather and Shazam are off by default.
- Weather requires an explicitly entered city; blank-city IP lookup is removed.
- Weather uses the bounded HTTP helper; the unbounded legacy helper is removed.
- HTTP is HTTPS-only, host-allowlisted, redirect-disabled, and bounded by timeouts and fixed-size response reads.
- Shazam request host and body size are restricted; artwork downloads are host-allowlisted.
- Removed features are hard-disabled even when old settings profiles contain enabled values.
- Key clipboard, File Tray, USB/device, privacy registry, progress polling, and keyboard-hook activation paths have been detached or removed.
- Quick Lookup no longer reads clipboard automatically; explicit Ctrl+V is retained.

Still to do:
- Remove remaining dormant implementation code for the excluded modules, safely and in small reviewable changes.
- Notification permission is now initiated asynchronously in the overlay UI thread and returned to the worker through a message/event handoff. The worker rechecks `GetAccessStatus()` before polling and avoids repeated prompts. Windows runtime tests are still required for allow/deny/dismiss, later settings changes, revocation, and shutdown.
- Audit visualizer and Shazam audio capture lifecycles.
- Review all worker shutdown and network cancellation paths.
- Reconcile the embedded Windhawk README/settings and all documentation with final behavior.

### 2. Windhawk validation
- Build with the supported Windhawk toolchain and inspect compiler output.
- Run on a clean Windows VM/Sandbox.
- Observe network, filesystem, registry, child-process, hook, and audio-device activity.
- Test all kept features, disabled states, offline mode, denied permissions, shutdown, and cache deletion.
- Do not call the build hardened until these tests are recorded.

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
- Validate package identity and capability requirements for notification and media-session APIs on supported Windows versions.
- Choose MSIX or sparse-package identity only after verifying requirements for the selected APIs.
- Provide signed release artifacts, checksums, privacy/security documentation, upgrade/uninstall tests, and a reproducible build process.

## Acceptance criteria

- No unexplained network activity while idle.
- Disabled weather and disabled Shazam generate no requests.
- Weather queries use only the city entered by the user.
- Shazam sends a fingerprint only after user activation; microphone capture requires a separate explicit choice.
- Visualizer audio capture stops when not needed.
- Notification permission denial does not prevent other features from working.
- No clipboard listener or excluded feature remains in the final reduced build.
- All workers, hooks, audio clients, and listeners stop on exit.
- Cache deletion removes documented cached data.
- Standalone build and package are validated separately from the Windhawk mod.

## Current status

- `security-audit` exists from `main`; `main` has not been modified.
- Security baseline, implementation plan, and standalone architecture note are committed.
- Weather, Shazam, HTTP boundaries, and several excluded feature activation paths have been hardened.
- A standard-library source-contract suite is included at `tests/test_source_contract.py` (run with `python -m unittest discover -s tests -v`); the latest GitHub Actions run on this branch passed.
- A local x64 Windhawk build script is available at `scripts/build-windhawk.ps1`, with instructions in `docs/BUILDING.md`.
- The Windows DLL build and runtime validation have not been executed yet; the build script requires the Windhawk compiler, headers, and matching engine import library on a Windows machine.
- The standalone directory currently contains architecture documentation only, not an executable project.
