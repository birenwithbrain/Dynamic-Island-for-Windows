"""Static guardrails for the reduced Windhawk source.

Run from the repository root:
    python -m unittest discover -s tests -v

These checks are source-contract tests. They are not a C++ build, runtime test,
malware scan, or substitute for Windows Sandbox validation.
"""
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
SOURCE_PATH = ROOT / "dynamic-island-for-windows.wh.cpp"
BUILD_SCRIPT_PATH = ROOT / "scripts" / "build-windhawk.ps1"
COMPOSITION_BACKDROP_PATH = ROOT / "standalone" / "platform" / "composition_backdrop.cpp"
STANDALONE_CMAKE_PATH = ROOT / "standalone" / "CMakeLists.txt"


class SourceContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE_PATH.read_text(encoding="utf-8")
        cls.lines = cls.source.splitlines()
        cls.build_script = BUILD_SCRIPT_PATH.read_text(encoding="utf-8")
        cls.composition_backdrop = COMPOSITION_BACKDROP_PATH.read_text(encoding="utf-8")
        cls.standalone_cmake = STANDALONE_CMAKE_PATH.read_text(encoding="utf-8")

    def test_weather_and_shazam_are_opt_in_by_default(self):
        self.assertRegex(self.source, r"(?m)^\s*- Weather:\s*false\s*$")
        self.assertRegex(self.source, r"(?m)^\s*- SongRecognition:\s*false\s*$")
        self.assertRegex(self.source, r"(?m)^\s*- SongRecognitionSource:\s*system\s*$")

    def test_weather_requires_an_explicit_city(self):
        self.assertIn("no city configured; skipping network request.", self.source)
        self.assertIn('HttpGetEx(L"wttr.in"', self.source)
        self.assertNotRegex(self.source, r"std::string\s+HttpGet\s*\(")

    def test_http_get_is_https_allowlisted_and_bounded(self):
        self.assertIn("if (!https || !IsAllowedHttpGetHost(host)", self.source)
        self.assertIn("WINHTTP_OPTION_REDIRECT_POLICY_NEVER", self.source)
        self.assertIn("kMaxHttpResponseBytes = 4u * 1024u * 1024u", self.source)
        self.assertIn("char buffer[16 * 1024]", self.source)
        self.assertIn("ReadHttpResponseBody(hRequest, result.body)", self.source)

    def test_shazam_post_is_allowlisted_and_bounded(self):
        self.assertIn("!IsAllowedHttpPostHost(host)", self.source)
        self.assertIn("body.size() > 1024u * 1024u", self.source)
        self.assertIn('L"amp.shazam.com"', self.source)

    def test_shazam_payload_does_not_claim_a_fake_location(self):
        self.assertIn('\\"timezone\\":\\"Etc/UTC\\"', self.source)
        self.assertIn('\\"geolocation\\":{}', self.source)
        self.assertNotIn('\\"latitude\\":45.0', self.source)
        self.assertNotIn('\\"longitude\\":2.0', self.source)
        self.assertNotIn('Europe/Paris', self.source)
        self.assertNotIn('ProgressPercent', self.source)

    def test_excluded_settings_are_forced_off(self):
        required = (
            "next.volume = false;",
            "next.brightness = false;",
            "next.clipboard = false;",
            "next.progress = false;",
            "next.capsLock = false;",
            "next.timerEnabled = false;",
            "next.fileTrayModule = false;",
            "next.gameOverlay = false;",
            "next.privacyDots = false;",
        )
        for setting in required:
            with self.subTest(setting=setting):
                self.assertIn(setting, self.source)

    def test_clipboard_preview_and_file_tray_entry_points_are_detached(self):
        forbidden = (
            "AddClipboardFormatListener(hwnd)",
            "RemoveClipboardFormatListener(hwnd)",
            "case WM_CLIPBOARDUPDATE:",
            "RegisterDragDrop(hwnd, dropTarget.Get())",
            "case WM_DROPFILES:",
            "    LoadFileTray();",
        )
        for marker in forbidden:
            with self.subTest(marker=marker):
                self.assertNotIn(marker, self.source)

    def test_removed_device_and_keyboard_hooks_are_not_registered(self):
        for marker in (
            "case WM_DEVICECHANGE:",
            "WH_KEYBOARD_LL",
            "LowLevelKeyboardProc",
            "KeyboardThreadProc",
            "UpdatePrivacyIndicators",
            "UpdateProgressSnapshot",
        ):
            with self.subTest(marker=marker):
                self.assertNotIn(marker, self.source)


    def test_quick_lookup_uses_groq_cloud_and_keeps_shazam_separate(self):
        self.assertIn('L"api.groq.com"', self.source)
        self.assertIn('L"/openai/v1/chat/completions"', self.source)
        self.assertIn('Authorization: Bearer ', self.source)
        self.assertIn('"openai/gpt-oss-120b"', self.source)
        self.assertIn('ExtractFirstArray(response.body, "choices"', self.source)
        self.assertIn('L"amp.shazam.com"', self.source)
        self.assertIn('L"generativelanguage.googleapis.com"', self.source)

    def test_quick_lookup_does_not_read_clipboard_on_open(self):
        start = self.source.index("void StartQuickLookup(HWND hwnd)")
        end = self.source.index("bool HandleLookupKeyDown(HWND hwnd", start)
        lookup_open = self.source[start:end]
        self.assertNotIn("ReadClipboardText", lookup_open)
        self.assertIn("g_lookupUi.open = true;", lookup_open)


    def test_notification_permission_is_started_on_ui_thread(self):
        request = self.source.index("case WM_APP_REQUEST_NOTIFICATION_ACCESS:")
        result = self.source.index("case WM_APP_NOTIFICATION_ACCESS_RESULT:", request)
        handler = self.source[request:result]
        self.assertIn("UserNotificationListener::Current()", handler)
        self.assertIn("listener.RequestAccessAsync()", handler)
        self.assertIn("operation.Completed(", handler)
        self.assertNotIn("RequestAccessAsync().get()", handler)

    def test_notification_worker_waits_for_ui_handoff_and_never_prompts(self):
        start = self.source.index("DWORD WINAPI NotificationThreadProc(void*)")
        end = self.source.index("#endif", start)
        worker = self.source[start:end]
        self.assertIn("PostMessageW(hwnd, WM_APP_REQUEST_NOTIFICATION_ACCESS", worker)
        self.assertIn("WaitForMultipleObjects(", worker)
        self.assertIn("listener.GetAccessStatus()", worker)
        self.assertNotIn("listener.RequestAccessAsync()", worker)
        self.assertNotIn("RequestAccessAsync().get()", worker)

    def test_notification_permission_is_rechecked_before_polling(self):
        start = self.source.index("DWORD WINAPI NotificationThreadProc(void*)")
        end = self.source.index("#endif", start)
        worker = self.source[start:end]
        access_check = worker.index("listener.GetAccessStatus() != UserNotificationListenerAccessStatus::Allowed")
        notification_poll = worker.index("listener.GetNotificationsAsync(")
        self.assertLess(access_check, notification_poll)

    def test_notification_handoff_event_lifecycle_is_balanced(self):
        self.assertIn("g_notificationAccessEvent = CreateEventW", self.source)
        self.assertIn("CloseHandle(g_notificationAccessEvent)", self.source)
        self.assertIn("RoInitialize(RO_INIT_SINGLETHREADED)", self.source)
        self.assertIn("RoUninitialize();", self.source)


    def test_windhawk_build_script_uses_the_installed_toolchain(self):
        for marker in (
            r"Compiler\bin\clang++.exe",
            "windhawk_api.h",
            r"Engine\<version>\64\windhawk.lib",
            "-std=c++23",
            "x86_64-w64-mingw32",
            "-DWH_MOD",
        ):
            with self.subTest(marker=marker):
                self.assertIn(marker, self.build_script)

    def test_windhawk_build_script_uses_manifest_link_options(self):
        self.assertIn("@compilerOptions", self.build_script)
        self.assertIn("compilerOptionsMatch.Groups[1].Value", self.build_script)
        self.assertIn("Get-FileHash", self.build_script)
        self.assertIn("build\\windhawk-check", self.build_script)

    def test_dwm_backdrop_resizes_before_applying_and_caches_region(self):
        region_start = self.source.index("bool UpdateRegion(Slot& s")
        region_end = self.source.index("void EnsureTopMost", region_start)
        region = self.source[region_start:region_end]
        self.assertIn("SetWindowRgn(s.hwnd, region, TRUE)", region)
        self.assertIn("if (!region)", region)
        self.assertIn("return false;", region)

        place_start = self.source.index("bool PlaceSlot(Slot& s")
        place_end = self.source.index("// Called after every presented frame", place_start)
        place = self.source[place_start:place_end]
        self.assertLess(place.index("SetWindowPos("), place.index("UpdateRegion("))
        self.assertIn("if (!SetWindowPos", place)
        self.assertIn("if (!UpdateRegion", place)
        self.assertIn("if (!wasVisible)", place)

    def test_dwm_accent_is_applied_after_final_backdrop_geometry(self):
        apply_start = self.source.index("bool ApplyAccent(Slot& s")
        apply_end = self.source.index("void ClearAccent", apply_start)
        apply = self.source[apply_start:apply_end]
        self.assertIn("policy.accentFlags = 0x10;", apply)
        self.assertIn("if (!g_setWca(s.hwnd, &data))", apply)

        place_start = self.source.index("bool PlaceSlot(Slot& s")
        place_end = self.source.index("// Called after every presented frame", place_start)
        place = self.source[place_start:place_end]
        self.assertLess(place.index("SetWindowPos("), place.index("UpdateRegion("))
        self.assertLess(place.index("UpdateRegion("), place.index("ApplyAccent("))
        self.assertLess(place.index("ApplyAccent("), place.index("ShowWindow("))
        self.assertIn("geometryChanged || !wasVisible", place)
        self.assertNotIn("moved || regionChanged || !wasVisible", place)

    def test_standalone_backdrop_uses_composition_blur_and_tint(self):
        self.assertIn("CreateDesktopWindowTarget", self.composition_backdrop)
        self.assertIn("CreateBackdropBrush", self.composition_backdrop)
        self.assertIn("CreateEffectFactory", self.composition_backdrop)
        self.assertIn("GaussianBlurEffect", self.composition_backdrop)
        self.assertIn("CreateColorBrush", self.composition_backdrop)
        self.assertIn("SetWindowRgn(s.hwnd, region, TRUE)", self.source)
        self.assertIn("CompositionBackdropSurface::ShutdownRuntime()", self.source)

        place_start = self.source.index("bool PlaceSlot(Slot& s")
        place_end = self.source.index("// Called after every presented frame", place_start)
        place = self.source[place_start:place_end]
        standalone_branch = place[place.index("#if defined(DYNAMIC_ISLAND_STANDALONE)"):
                                  place.index("#else", place.index("#if defined(DYNAMIC_ISLAND_STANDALONE)"))]
        self.assertIn("s.composition->Initialize(s.hwnd)", standalone_branch)
        self.assertIn("s.composition->UpdateMaterial", standalone_branch)
        self.assertNotIn("ApplyAccent(", standalone_branch)

    def test_standalone_cmake_links_composition_dependencies(self):
        self.assertIn("platform/composition_backdrop.cpp", self.standalone_cmake)
        self.assertIn("coremessaging", self.standalone_cmake)
        self.assertIn("uuid", self.standalone_cmake)

    def test_mouse_hook_is_gated_to_parked_unhide_behavior(self):
        self.assertIn("g_autoHiddenParked.load(std::memory_order_relaxed)", self.source)
        self.assertIn("return g_settings.unhideOnHover &&", self.source)
        self.assertNotIn("WH_KEYBOARD_LL", self.source)


if __name__ == "__main__":
    unittest.main()
