# Security and Privacy Baseline

## Scope and limitations

This is a source-level review of `dynamic-island-for-windows.wh.cpp` on the `security-audit` branch. The review is not a formal security audit, binary-integrity check, build verification, or runtime sandbox test. It cannot prove that the project or any resulting executable is malware-free.

The baseline source was 25,860 lines and had blob SHA `21956744a23f11d8f003ee9ff75db5e8bdc212f3`. The original implementation remains available from the repository's `main` branch for comparison. Work described here is confined to `security-audit`.

## Changes committed on this branch

- Weather is disabled by default. It skips network access until enabled and a city is explicitly entered; the blank-city IP-location fallback has been removed.
- Shazam is disabled by default and remains user-triggered. Its request no longer includes fabricated latitude/longitude or a fabricated Paris timezone; it sends an empty geolocation object and a neutral UTC timezone.
- The legacy weather GET helper, which had no explicit timeout or response-size limit, was removed.
- GET requests are HTTPS-only and limited to the hosts used by weather, lyrics, dictionary, quick lookup, and known Shazam artwork hosts.
- Shazam POST requests are limited to `amp.shazam.com`.
- Request paths reject control characters and backslashes. Automatic redirects are disabled.
- HTTP response bodies are read in fixed 16 KiB chunks and capped at 4 MiB. Shazam request bodies are capped at 1 MiB.
- The volume, brightness, clipboard preview, progress, Caps/NumLock, focus timer, File Tray, game overlay, and privacy-indicator settings are forced off even when old Windhawk settings contain `true`.
- The clipboard change listener, File Tray OLE drop registration, File Tray startup restore, `WM_DROPFILES` path, `WM_CLIPBOARDUPDATE` path, `WM_DEVICECHANGE` alert path, and removed context-menu actions are detached.
- Quick Lookup opens empty instead of automatically reading clipboard content. Explicit Ctrl+V paste remains user initiated.
- The calendar dashboard has been removed from the active dashboard tab lists.
- Progress polling, microphone/webcam ConsentStore enumeration, and the Caps/NumLock low-level keyboard hook and worker thread have been removed. The low-level mouse hook remains only while the island is parked and unhide-on-hover is enabled; it checks the pointer against the island's dock rectangle and posts a wake message.

## Network services in the selected feature set

| Host | Feature | Data and trigger |
| --- | --- | --- |
| `wttr.in` | Weather | Explicitly entered city; only when Weather is enabled and the city field is non-empty. |
| `lrclib.net` | Lyrics | Track title, artist, album, and duration are used for lyric matching. |
| `api.dictionaryapi.dev` | Dictionary lookup | User-entered search term. |
| `en.wikipedia.org` | Quick Lookup | User-entered search term. |
| `en.wiktionary.org` | Quick Lookup | User-entered search term. |
| `amp.shazam.com` | Shazam recognition | User-triggered audio fingerprint request. The capture/signature path is processed locally before the fingerprint request. |
| `is1-ssl.mzstatic.com`, `images.shazam.com` | Shazam artwork | Artwork host returned by Shazam, only when it matches the allowlist. |

A request being enabled by a user does not make the remote provider trusted. The app should continue to minimize submitted data, bound responses, and handle network failures.

## Selected feature scope

Keep: media, clock, weather, lyrics, visualizer, hardware, notifications, Bluetooth, Shazam, and manual Quick Lookup.

Excluded: clipboard previews, File Tray, calendar dashboard, camera/microphone privacy indicators, Caps/NumLock alerts, focus timer, USB/progress alerts, volume/brightness flyouts, and game overlay.

Weather and Shazam are opt-in. Shazam defaults to system loopback audio; microphone capture is a separate source option that the user must deliberately choose. Quick Lookup retains explicit Ctrl+V but does not automatically suggest clipboard contents.

## Remaining implementation work

Some removed modules still have dormant data structures, drawing routines, or helper code in the original large source file. The branch disables their settings and removes key event registrations/activation paths, but this is not yet a complete physical deletion of every unused code path. Continue dead-code removal only after checking all references and preserving the selected modules.

Additional items still requiring implementation or validation:
- The notification permission request now starts asynchronously from the overlay window's UI-thread message handler. The worker waits on a separate event and uses `GetAccessStatus()` before each poll; it does not repeatedly show the permission prompt after denial or dismissal. This source change still requires a Windows runtime test. See [Microsoft's notification listener guidance](https://learn.microsoft.com/en-us/windows/apps/develop/notifications/app-notifications/notification-listener).
- Review microphone-source Shazam consent and make the consent choice unmistakable.
- Verify visualizer audio capture starts only when a visible feature needs it and stops promptly when not needed.
- Check cancellation behavior for WinHTTP operations and long-running feature workers.
- Build with the supported Windhawk toolchain and inspect all compiler warnings/errors.
- Run on a clean Windows VM/Sandbox and observe network, filesystem, registry, child-process, hook, and audio-device activity.
- Test network-offline mode, denied notification permission, feature opt-in/opt-out, clean shutdown, cache deletion, update, and uninstall.
- Record the exact source commit and build artifact hash.

## Source-contract checks\n\nA standard-library test file is included at `tests/test_source_contract.py`. Run `python -m unittest discover -s tests -v` from the repository root. These checks guard selected source invariants; they are not a C++ build or runtime security test.\n\n## Review conclusion

The source changes reduce unnecessary network, clipboard, registry, keyboard-hook, and background polling behavior in the selected branch. The retained mouse hook is narrowly gated to the parked-island hover wake behavior. No claim of completed hardening, compile success, runtime correctness, or malware-free status is made until the remaining implementation work and Windows validation are complete.
