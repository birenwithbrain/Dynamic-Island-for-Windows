#include "windhawk_compat.h"
#include "settings_defaults.h"

#include <cstdarg>
#include <cwchar>
#include <mutex>
#include <iterator>
#include <limits>
#include <new>
#include <string>
#include <vector>

namespace
{
std::mutex g_iniMutex;

std::wstring GetAppDirectory()
{
    wchar_t localAppData[32768]{};
    const DWORD length = GetEnvironmentVariableW(
        L"LOCALAPPDATA", localAppData, static_cast<DWORD>(std::size(localAppData)));

    std::wstring base = (length > 0 && length < std::size(localAppData))
        ? std::wstring(localAppData, length)
        : L".";

    const std::wstring appDirectory = base + L"\\DynamicIsland";
    CreateDirectoryW(appDirectory.c_str(), nullptr);
    return appDirectory;
}

std::wstring GetSettingsPath()
{
    return GetAppDirectory() + L"\\settings.ini";
}

std::wstring GetStatePath()
{
    return GetAppDirectory() + L"\\state.ini";
}

std::wstring FindDefault(PCWSTR name)
{
    if (!name)
        return {};

    for (const auto& entry : kDynamicIslandSettingDefaults)
    {
        if (_wcsicmp(entry.key.data(), name) == 0)
            return std::wstring(entry.value);
    }
    return {};
}

bool SplitSettingName(PCWSTR name, std::wstring* section, std::wstring* key)
{
    if (!name || !section || !key)
        return false;

    const std::wstring fullName(name);
    const size_t dot = fullName.find(L'.');
    if (dot == std::wstring::npos || dot == 0 || dot + 1 >= fullName.size())
        return false;

    *section = fullName.substr(0, dot);
    *key = fullName.substr(dot + 1);
    return true;
}

std::wstring ReadStringSetting(PCWSTR name)
{
    std::wstring section;
    std::wstring key;
    if (!SplitSettingName(name, &section, &key))
        return {};

    const std::wstring fallback = FindDefault(name);
    std::vector<wchar_t> buffer(32768, L'\0');

    std::lock_guard<std::mutex> lock(g_iniMutex);
    GetPrivateProfileStringW(
        section.c_str(),
        key.c_str(),
        fallback.c_str(),
        buffer.data(),
        static_cast<DWORD>(buffer.size()),
        GetSettingsPath().c_str());

    return std::wstring(buffer.data());
}

int ParseInteger(const std::wstring& value, int fallback)
{
    if (_wcsicmp(value.c_str(), L"true") == 0)
        return 1;
    if (_wcsicmp(value.c_str(), L"false") == 0)
        return 0;

    wchar_t* end = nullptr;
    const long parsed = wcstol(value.c_str(), &end, 10);
    if (end == value.c_str() || (end && *end != L'\0'))
        return fallback;

    if (parsed > (std::numeric_limits<int>::max)())
        return (std::numeric_limits<int>::max)();
    if (parsed < (std::numeric_limits<int>::min)())
        return (std::numeric_limits<int>::min)();
    return static_cast<int>(parsed);
}
} // namespace

int Wh_GetIntSetting(PCWSTR name)
{
    const std::wstring fallback = FindDefault(name);
    const int defaultValue = ParseInteger(fallback, 0);
    return ParseInteger(ReadStringSetting(name), defaultValue);
}

PCWSTR Wh_GetStringSetting(PCWSTR name)
{
    const std::wstring value = ReadStringSetting(name);
    auto* copy = new (std::nothrow) wchar_t[value.size() + 1];
    if (!copy)
        return nullptr;

    wmemcpy(copy, value.c_str(), value.size() + 1);
    return copy;
}

void Wh_FreeStringSetting(PCWSTR value)
{
    delete[] value;
}

int Wh_GetIntValue(PCWSTR name, int defaultValue)
{
    if (!name || !*name)
        return defaultValue;

    const std::wstring path = GetStatePath();
    std::lock_guard<std::mutex> lock(g_iniMutex);
    return GetPrivateProfileIntW(L"Runtime", name, defaultValue, path.c_str());
}

void Wh_SetIntValue(PCWSTR name, int value)
{
    if (!name || !*name)
        return;

    wchar_t text[32]{};
    swprintf_s(text, L"%d", value);

    const std::wstring path = GetStatePath();
    std::lock_guard<std::mutex> lock(g_iniMutex);
    WritePrivateProfileStringW(L"Runtime", name, text, path.c_str());
}

BOOL Wh_GetModStoragePath(PWSTR buffer, size_t bufferCharacters)
{
    if (!buffer || bufferCharacters == 0)
        return FALSE;

    const std::wstring path = GetAppDirectory() + L"\\Storage";
    CreateDirectoryW(path.c_str(), nullptr);

    if (path.size() + 1 > bufferCharacters)
    {
        buffer[0] = L'\0';
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }

    wmemcpy(buffer, path.c_str(), path.size() + 1);
    return TRUE;
}

void Wh_Log(PCWSTR format, ...)
{
    if (!format)
        return;

    wchar_t buffer[2048]{};
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(buffer, _countof(buffer), _TRUNCATE, format, args);
    va_end(args);

    OutputDebugStringW(L"[Dynamic Island] ");
    OutputDebugStringW(buffer);
    OutputDebugStringW(L"\r\n");
}
