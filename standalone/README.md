# Standalone Windows Application

This directory is reserved for the native application. It is intentionally separate from the Windhawk mod.

## Direction

- Language: C++23.
- Platform: native Win32 / Windows APIs.
- Rendering: Direct2D and DirectWrite.
- Build: CMake with a Windows toolchain.
- Packaging: evaluate MSIX or sparse-package identity where required by Windows media-session and notification APIs.

## Planned layout

```text
standalone/
├── CMakeLists.txt
├── app/
│   ├── main.cpp
│   ├── application.*
│   ├── island_window.*
│   └── settings.*
├── features/
│   ├── media/
│   ├── clock/
│   ├── weather/
│   ├── lyrics/
│   ├── visualizer/
│   ├── hardware/
│   ├── notifications/
│   ├── bluetooth/
│   ├── shazam/
│   └── lookup/
├── platform/
│   ├── audio/
│   ├── networking/
│   ├── rendering/
│   ├── storage/
│   └── windows/
├── packaging/
└── tests/
```

## Architecture rules

- Features are independent modules with explicit start, stop, and settings lifecycles.
- Background work is cancellable and reports results to the UI through a controlled message/event boundary.
- Network access goes through one policy-enforcing client. Feature modules do not create ad-hoc WinHTTP sessions.
- Audio capture is demand-driven. Microphone use is a separate opt-in from system loopback.
- Clipboard access is not part of the application.
- Settings and caches use a documented per-user location. Secrets are not stored in plaintext.
- Notifications and media-session access are implemented against the actual Windows capability and package-identity requirements for the supported OS versions.
- The overlay must not require global keyboard hooks. Any global input hook requires a written justification, narrow behavior, and a lifecycle test.

## Build status

Scaffolding only. No executable, installer, or runtime behavior is implemented in this directory yet. The Windows build and packaging requirements must be validated before claiming support.
