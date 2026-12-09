#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstddef>

// Standalone equivalents for the small Windhawk host API surface used by the
// existing Dynamic Island implementation. These are backed by per-user files.
#define WH_MOD_ID L"dynamic-island-for-windows"
#define WH_MOD_VERSION L"1.4.0"

int Wh_GetIntSetting(PCWSTR name);
PCWSTR Wh_GetStringSetting(PCWSTR name);
void Wh_FreeStringSetting(PCWSTR value);

int Wh_GetIntValue(PCWSTR name, int defaultValue = 0);
void Wh_SetIntValue(PCWSTR name, int value);

BOOL Wh_GetModStoragePath(PWSTR buffer, size_t bufferCharacters);
void Wh_Log(PCWSTR format, ...);
void Wh_OpenSettings();
