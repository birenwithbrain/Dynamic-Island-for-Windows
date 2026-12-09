# Standalone Windows Application

This is the native Windows host for the original Dynamic Island implementation. It does not load into Windhawk and does not use the Windhawk mod host.

## Porting strategy

The original source already contains the island renderer, interaction model, media-session handling, audio visualizer, weather, lyrics, hardware sampling, notifications, Bluetooth watcher, Shazam recognition, and Quick Lookup. Rather than rebuilding those behaviours from scratch or replacing the design with a simplified widget, standalone mode compiles that implementation directly and supplies native equivalents for the small Windhawk host API surface.

The standalone compatibility layer provides:
- Per-user settings in `%LOCALAPPDATA%\DynamicIsland\settings.ini`.
- Persistent interaction overrides in `%LOCALAPPDATA%\DynamicIsland\state.ini`.
- A mod-storage equivalent in `%LOCALAPPDATA%\DynamicIsland\Storage`.
- Debug logging through the Windows debugger output.
- A native `wWinMain` entry point that starts the existing render and feature threads and shuts them down when the island window closes.
- A settings-file command in the island's right-click menu, plus a reload command.

Default settings are generated from the original Windhawk settings metadata and retained in `platform/settings_defaults.h`. On first use, the settings command creates any missing default entries in `%LOCALAPPDATA%\DynamicIsland\settings.ini` without overwriting your changes, then opens the file in the default text editor. Save the file and choose **Reload settings** from the island's right-click menu to apply it. This first port exposes the original setting keys in an INI editor; a dedicated graphical settings window is still future work.

## Build without installing development tools locally

GitHub Actions builds the x64 executable on a Windows runner. After a successful run:

1. Open the repository Actions tab.
2. Select the workflow named Build standalone Windows app.
3. Open the latest successful run on the `security-audit` branch.
4. Download the `DynamicIsland-windows-x64` artifact and extract it.
5. Run `DynamicIsland.exe`.

The preview is an unsigned executable. Windows SmartScreen may show a warning. Review the source and build logs before running it.

## Local developer build

On a Windows development machine with Visual Studio C++ tools and CMake:

    cmake -S standalone -B build/standalone -A x64
    cmake --build build/standalone --config Release

## Selected feature scope

The standalone build keeps media, clock, weather, lyrics, visualizer, hardware telemetry, notifications, Bluetooth, Shazam, and manual Quick Lookup. Weather and Shazam remain opt-in. Weather requires a manually entered city, and microphone use for Shazam requires an explicit source selection.

Clipboard previews, File Tray, calendar dashboard, camera/microphone privacy indicators, Caps/NumLock alerts, focus timer, USB/progress alerts, volume/brightness flyouts, and game overlay remain excluded from the selected build.

## Important validation boundary

A successful Windows compile does not establish full runtime parity. Each feature and behaviour still needs runtime testing on Windows, including media controls, expanded/collapsed states, hover and click transitions, display positioning, audio capture lifecycle, notification permission, Bluetooth device events, network restrictions, and clean shutdown. The full feature implementation is being carried forward, but the standalone host is not a verified release yet.

The `main` branch remains untouched.
