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

## Groq Cloud Quick Lookup setup

Quick Lookup uses Groq Cloud's OpenAI-compatible Chat Completions API with the `openai/gpt-oss-120b` model. It sends only the question entered in the Quick Lookup panel. It does not use web search or claim live verification.

The API key is read locally at runtime. The preferred path is:

```text
<folder containing DynamicIsland.exe>\\groq_api_key.txt
```

For compatibility with existing personal installations, the app also accepts the former `gemini_api_key.txt` filename, either beside the executable or inside its `config` folder. The new `groq_api_key.txt` filename takes priority.

To configure it:
1. Create `groq_api_key.txt` beside `DynamicIsland.exe` (or use your existing `gemini_api_key.txt` file).
2. Paste only your Groq API key into the file and save it.
3. Restart Window Island and submit a Quick Lookup query.

The key is plain text by design for this personal-use build. Do not commit it, upload it, or share the folder. The repository ignores both provider-specific key filenames. The key is never written to application logs. Network requests use HTTPS, the strict host allowlist, disabled redirects, finite timeouts, and the existing 4 MiB response cap.

Groq free-tier limits are account/model dependent and can change. Check the current limits in the [Groq console](https://console.groq.com/settings/limits) before relying on a daily request allowance. Free cloud inference is not unlimited.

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
