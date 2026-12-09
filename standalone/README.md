# Standalone Windows Application

This is a separate native Windows application. It does not load into Windhawk and does not use the Windhawk mod host.

## Current prototype

The first native shell is a small always-on-top overlay with a live clock. It validates the standalone window, rendering, timer, and Windows build pipeline before feature migration.

The preview currently supports:
- Native Win32 application entry point and message loop.
- Direct2D and DirectWrite rendering.
- Always-on-top, non-activating overlay window.
- Live local clock.
- Right-click menu to exit.

This is a foundation build, not the complete Dynamic Island feature set. Media, weather, lyrics, visualizer, hardware telemetry, notifications, Bluetooth, Shazam, and manual lookup still need to be ported and validated independently.

## Build without installing development tools locally

GitHub Actions builds the x64 executable on a Windows runner. After a successful run:

1. Open the repository Actions tab.
2. Select the workflow named Build standalone Windows app.
3. Open the latest successful run on the security-audit branch.
4. Download the DynamicIsland-windows-x64 artifact and extract it.
5. Run DynamicIsland.exe.

The preview uses Windows built-in Win32, Direct2D, DirectWrite, and Desktop Window Manager APIs. The MSVC runtime is linked statically for this build.

## Local developer build

On a Windows development machine with Visual Studio 2022 C++ tools and CMake, run these commands in PowerShell:

    cmake -S standalone -B build/standalone -A x64
    cmake --build build/standalone --config Release

## Planned architecture

    standalone/
    ├── CMakeLists.txt
    ├── app/
    │   └── main.cpp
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

## Porting rules

- Reuse feature logic only where it is independent of Windhawk.
- Replace Windhawk callbacks, settings, hooks, logging, and lifecycle APIs with native application services.
- Keep network access behind one policy-enforcing client.
- Make background work cancellable and stop all workers on application exit.
- Keep system-audio capture demand-driven; microphone capture remains a separate opt-in.
- Do not add clipboard monitoring or the previously excluded features.
- Verify Windows package identity and capabilities before implementing APIs that require them, especially notification access and media-session integration.

The standalone app is developed and validated independently from the Windhawk mod. The main branch remains untouched.
