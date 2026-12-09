# Security and Privacy Baseline

## Scope

This document records a source-level review of the Windhawk mod at the starting point of the `security-audit` branch. The reviewed source was `dynamic-island-for-windows.wh.cpp` (25,860 lines; original blob `21956744a23f11d8f003ee9ff75db5e8bdc212f3`).

This is a static review, not a binary-integrity check, formal security assessment, or runtime sandbox test. It cannot prove that every code path is safe. Findings should be revalidated after code changes and against the exact build being distributed.

## Preliminary findings

- The reviewed source contains no obvious credential-stealing logic, remote-thread injection, process-memory writing, or executable-download-and-run path in the areas searched.
- The Windhawk tool-mod process is a separate helper mechanism used by this mod. It launches the mod's own tool mode; it is not, by itself, evidence of malicious behavior. The standalone application must not carry this Windhawk-specific mechanism forward.
- Process inspection found uses of limited process-query access for metadata and token/SID inspection. These are distinct from broad process manipulation.
- Low-level keyboard and mouse hooks are present. The keyboard hook is tied to Caps Lock / Num Lock state notifications; the mouse hook supports waking or revealing the island near its dock. The selected feature set does not require the keyboard hook, so it should be removed. Any retained mouse hook must stay narrowly scoped and have a reliable shutdown path.
- Clipboard monitoring and file-path/snippet tray functionality exist in the original source, but are out of scope for the selected build and should be removed, not merely hidden in settings.
- Webcam/microphone privacy indicators and lock-key alerts are also out of scope and should be removed with their associated registry reads and hooks.

These are preliminary observations from source inspection. They are not a guarantee that the project is malware-free.

## Observed network services

The original source includes requests to these services:

| Service | Purpose | Data / trigger to verify and document |
| --- | --- | --- |
| `wttr.in` | Weather | Weather query; an empty city setting may allow IP-derived location. Change to explicit city configuration and make weather opt-in. |
| `lrclib.net` | Lyrics | Track title, artist, album, and duration are used for lyric lookup. |
| `api.dictionaryapi.dev` | Dictionary | User-entered lookup term. |
| `en.wikipedia.org` | Quick lookup | User-entered lookup term. |
| `en.wiktionary.org` | Quick lookup | User-entered lookup term. |
| `amp.shazam.com` | Song recognition | A locally generated Shazam fingerprint is submitted after the user triggers recognition. The captured audio is processed locally in the reviewed flow; confirm this remains true after refactoring. |

Artwork URLs may be returned by an external service. The original code checks for an HTTPS prefix, but HTTPS alone is not a host allowlist. The hardened build should allowlist the artwork hosts it actually needs and reject redirects or destinations outside that policy.

## Required hardening

1. Centralize HTTP operations behind one client with HTTPS-only policy, explicit host allowlists, bounded response sizes, finite connect/send/receive timeouts, status-code checks, redirect policy, and cancellation.
2. Remove automatic IP-based weather lookup. Weather should be disabled until the user enables it and enters a city.
3. Make Shazam disabled by default, initiated only by an explicit user action, and use system-audio loopback by default. Microphone capture must require a separate, explicit opt-in. Never persist captured audio.
4. Keep visualizer capture demand-driven and stop loopback capture when no visible feature needs it.
5. Remove clipboard monitoring, File Tray, calendar dashboard, webcam/microphone privacy indicators, Caps/NumLock alerts, focus timer, USB/progress alerts, volume/brightness flyouts, and game overlay from the selected build.
6. Store settings and caches in the app's documented per-user data location. Provide a clear-cache action and document exactly what is retained.
7. Request notification access from the application UI thread, explain the permission, and continue operating when access is denied.
8. Ensure hooks, audio clients, listeners, worker threads, and network operations are stopped or cancelled during shutdown.
9. Add privacy and security documentation that matches the shipped behavior; do not claim that a static review proves the binary safe.

## Selected feature set

Keep: media, clock, weather, lyrics, visualizer, hardware, notifications, Bluetooth, Shazam, and manual quick lookup.

Weather and Shazam should be opt-in. Notifications require Windows permission. Microphone-based Shazam, if offered, is a separate opt-in. Quick lookup should use manually entered text only; clipboard suggestions are excluded.

## Validation still required

Before calling a build hardened, test it on a clean Windows VM or Sandbox and record:
- outbound DNS/HTTP(S) destinations per feature and while idle;
- audio-device access and whether capture stops when the visualizer is inactive;
- filesystem and registry writes, child processes, hooks, and startup behavior;
- operation with network unavailable and with each Windows permission denied;
- clean shutdown, upgrade, uninstall, and cache deletion;
- exact source commit and build artifact hash.

## Change policy

Every feature removal must remove its activation path, background worker, hook/listener, settings, UI, and now-unused dependencies where possible. Hiding a control is not sufficient. Preserve the original Windhawk implementation for comparison until the replacement is validated.
