# Standalone Windows Application

This is the native Windows host for the original Dynamic Island implementation. It does not load into Windhawk and does not use the Windhawk mod host.

## Porting strategy

The original source contains the island renderer, interaction model, media-session handling, audio visualizer, weather, lyrics, hardware sampling, notifications, Bluetooth watcher, Shazam recognition, and Quick Lookup. Standalone mode compiles that implementation directly and supplies native equivalents for the small Windhawk host API surface.

The standalone compatibility layer provides:
- Per-user settings in `%LOCALAPPDATA%\DynamicIsland\settings.ini`.
- Persistent interaction overrides in `%LOCALAPPDATA%\DynamicIsland\state.ini`.
- A mod-storage equivalent in `%LOCALAPPDATA%\DynamicIsland\Storage`.
- Debug logging through the Windows debugger output.
- A native `wWinMain` entry point that starts the existing render and feature threads and shuts them down when the island window closes.
- A settings-file command in the island's right-click menu, plus a reload command.

Default settings are generated from the original Windhawk settings metadata and retained in `platform/settings_defaults.h`. On first use, the settings command creates any missing default entries in `%LOCALAPPDATA%\DynamicIsland\settings.ini` without overwriting your changes, then opens the file in the default text editor. Save the file and choose **Reload settings** from the island's right-click menu to apply it. This first port exposes the original setting keys in an INI editor; a dedicated graphical settings window is still future work.

## Gemini Quick Lookup setup

Quick Lookup now uses Gemini 3.8 Flash with optional Google Search grounding. It accepts natural-language questions up to 1,000 characters.

The API key is read locally at runtime from:

```text
<folder containing DynamicIsland.exe>\config\gemini_api_key.txt
```

To configure it:
1. Create a folder named `config` beside `DynamicIsland.exe`.
2. Create `gemini_api_key.txt` inside that folder.
3. Paste only your Gemini API key into the file and save it.
4. Restart Window Island and submit a Quick Lookup query.

The key is plain text by design for this personal-use build. Do not commit it, upload it, or share the folder. The repository ignores files named `config/gemini_api_key.txt`.

If the key file is missing or invalid, Quick Lookup cannot reach Gemini. The key is never written to application logs. Network requests use HTTPS, the existing strict host allowlist, disabled redirects, finite timeouts, and the existing 4 MiB response cap.

Google Search grounding is not available on every free-tier project. The app tries grounded generation first and automatically retries with ordinary Gemini generation if Google rejects the grounding tool. Current Google pricing lists Search grounding as unavailable on the free tier for Gemini 3.8 Flash; paid-tier projects include a monthly free search allowance before per-request charges. Check Google's current pricing and billing settings before enabling paid usage. <https://ai.google.dev/gemini-api/docs/pricing>

## Build without installing development tools locally

GitHub Actions builds the x64 executable on a Windows runner. After a successful run:
1. Open the repository Actions tab.
2. Select **Build standalone Windows app**.
3. Open the latest successful run on `feature/gemini-quick-lookup`.
4. Download the `DynamicIsland-windows-x64` artifact and extract it.
5. Create the `config\gemini_api_key.txt` file as described above, then run `DynamicIsland.exe`.

The preview is an unsigned executable. Windows may show a security warning. Review the source and build logs before running it.

## Local developer build

On a Windows development machine with Visual Studio C++ tools and CMake:

    cmake -S standalone -B build/standalone -A x64
    cmake --build build/standalone --config Release

## Selected feature scope

The standalone build keeps media, clock, weather, lyrics, visualizer, hardware telemetry, notifications, Bluetooth, Shazam, and manual Quick Lookup. Weather and Shazam remain opt-in. Weather requires a manually entered city, and microphone use for Shazam requires an explicit source selection.

Clipboard previews, File Tray, calendar dashboard, camera/microphone privacy indicators, Caps/NumLock alerts, focus timer, USB/progress alerts, volume/brightness flyouts, and game overlay remain excluded from the selected build.

## Important validation boundary

A successful Windows compile does not establish full runtime parity. Each feature and behaviour still needs runtime testing on Windows, including media controls, expanded/collapsed states, hover and click transitions, display positioning, audio capture lifecycle, notification permission, Bluetooth device events, network restrictions, Gemini responses, and clean shutdown.

The `main` branch and stable checkpoints remain untouched.
