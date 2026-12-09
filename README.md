# Dynamic Island for Windows

This is the `security-audit` working branch for a reduced Windhawk build and a planned standalone native Windows application.

## Selected feature scope

- Media playback and controls
- Clock and date
- Weather (off by default; requires a city entered by the user)
- Live lyrics and local lyrics cache
- Audio visualizer
- Hardware monitor
- Windows notifications
- Bluetooth device status and battery
- Shazam song recognition (off by default; user-triggered)
- Manual Quick Lookup

Features intentionally excluded from this branch: clipboard previews, File Tray, calendar dashboard, webcam/microphone privacy indicators, Caps/NumLock alerts, focus timer, USB/progress alerts, volume/brightness flyouts, and game overlay.

## Privacy and network behavior

Weather does not run until enabled and supplied with a city. It does not use the blank-city IP lookup path. Shazam is disabled by default and sends a locally generated audio fingerprint only after the user triggers recognition. Quick Lookup opens empty; explicit Ctrl+V is still available, but clipboard content is not previewed automatically.

Network requests use an HTTPS-only host allowlist, finite WinHTTP timeouts, redirects disabled, and bounded response bodies. The exact services and data handled are documented in [docs/SECURITY.md](docs/SECURITY.md).

## Development status

This branch is under active hardening. The source changes are static-reviewed but have not yet been built or validated in a Windows VM. Notification permission acquisition has been moved to the overlay UI thread using an asynchronous message/event handoff. It still needs Windows runtime tests for allow, deny, dismiss, later settings changes, revocation, and shutdown. Some excluded feature code remains dormant in the original large source file and is still scheduled for cleanup.

The source-contract checks can be run with `python -m unittest discover -s tests -v`. The local x64 Windhawk compiler script and Windows runtime checklist are in [docs/BUILDING.md](docs/BUILDING.md). The native application architecture is documented in [standalone/README.md](standalone/README.md). No standalone executable or installer is implemented yet.

## Branch safety

All work described here is on `security-audit`. The original `main` branch remains unchanged.

## License

This project uses the [MIT License](LICENSE).
