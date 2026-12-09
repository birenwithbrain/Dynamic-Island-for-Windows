#include <windows.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite.h>
#include <dwmapi.h>
#include <windowsx.h>
#include <wrl/client.h>

#include <cwchar>
#include <iterator>

using Microsoft::WRL::ComPtr;

namespace
{
constexpr wchar_t kWindowClassName[] = L"DynamicIslandStandaloneWindow";
constexpr int kWindowWidth = 360;
constexpr int kWindowHeight = 76;
constexpr UINT_PTR kClockTimerId = 1;

ComPtr<ID2D1Factory> g_d2dFactory;
ComPtr<IDWriteFactory> g_dwriteFactory;
ComPtr<ID2D1HwndRenderTarget> g_renderTarget;
ComPtr<ID2D1SolidColorBrush> g_backgroundBrush;
ComPtr<ID2D1SolidColorBrush> g_accentBrush;
ComPtr<ID2D1SolidColorBrush> g_textBrush;
ComPtr<IDWriteTextFormat> g_textFormat;

void DiscardDeviceResources()
{
    g_textFormat.Reset();
    g_textBrush.Reset();
    g_accentBrush.Reset();
    g_backgroundBrush.Reset();
    g_renderTarget.Reset();
}

bool CreateDeviceResources(HWND hwnd)
{
    if (g_renderTarget)
        return true;

    RECT rc{};
    if (!GetClientRect(hwnd, &rc))
        return false;

    HRESULT hr = g_d2dFactory->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(
            hwnd,
            D2D1::SizeU(
                static_cast<UINT32>(rc.right - rc.left),
                static_cast<UINT32>(rc.bottom - rc.top))),
        &g_renderTarget);

    if (FAILED(hr))
        return false;

    hr = g_renderTarget->CreateSolidColorBrush(
        D2D1::ColorF(0.035f, 0.040f, 0.055f, 1.0f), &g_backgroundBrush);
    if (FAILED(hr))
    {
        DiscardDeviceResources();
        return false;
    }

    hr = g_renderTarget->CreateSolidColorBrush(
        D2D1::ColorF(0.30f, 0.86f, 0.66f, 1.0f), &g_accentBrush);
    if (FAILED(hr))
    {
        DiscardDeviceResources();
        return false;
    }

    hr = g_renderTarget->CreateSolidColorBrush(
        D2D1::ColorF(0.96f, 0.97f, 0.99f, 1.0f), &g_textBrush);
    if (FAILED(hr))
    {
        DiscardDeviceResources();
        return false;
    }

    hr = g_dwriteFactory->CreateTextFormat(
        L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
        18.0f, L"en-us", &g_textFormat);
    if (FAILED(hr))
    {
        DiscardDeviceResources();
        return false;
    }

    g_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    g_textFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    return true;
}

void DrawIsland(HWND hwnd)
{
    if (!CreateDeviceResources(hwnd))
        return;

    const D2D1_SIZE_F size = g_renderTarget->GetSize();
    SYSTEMTIME now{};
    GetLocalTime(&now);

    wchar_t clockText[16]{};
    swprintf_s(clockText, L"%02u:%02u", now.wHour, now.wMinute);

    g_renderTarget->BeginDraw();
    g_renderTarget->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));

    const float radius = size.height / 2.0f;
    g_renderTarget->FillRoundedRectangle(
        D2D1::RoundedRect(
            D2D1::RectF(0.0f, 0.0f, size.width, size.height),
            radius, radius),
        g_backgroundBrush.Get());

    g_renderTarget->FillEllipse(
        D2D1::Ellipse(D2D1::Point2F(29.0f, size.height / 2.0f), 5.0f, 5.0f),
        g_accentBrush.Get());

    constexpr wchar_t title[] = L"Dynamic Island";
    const D2D1_RECT_F titleRect = D2D1::RectF(
        48.0f, 0.0f, size.width - 132.0f, size.height);
    g_renderTarget->DrawTextW(
        title, static_cast<UINT32>(std::size(title) - 1),
        g_textFormat.Get(), titleRect, g_textBrush.Get());

    const D2D1_RECT_F clockRect = D2D1::RectF(
        size.width - 112.0f, 0.0f, size.width - 28.0f, size.height);
    g_renderTarget->DrawTextW(
        clockText, static_cast<UINT32>(std::wcslen(clockText)),
        g_textFormat.Get(), clockRect, g_textBrush.Get());

    if (g_renderTarget->EndDraw() == D2DERR_RECREATE_TARGET)
        DiscardDeviceResources();
}

void ShowExitMenu(HWND hwnd, int screenX, int screenY)
{
    POINT cursor{ screenX, screenY };
    if (screenX == -1 && screenY == -1)
        GetCursorPos(&cursor);

    HMENU menu = CreatePopupMenu();
    if (!menu)
        return;

    AppendMenuW(menu, MF_STRING, 1, L"Exit Dynamic Island");
    const UINT selected = TrackPopupMenu(
        menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
        cursor.x, cursor.y, 0, hwnd, nullptr);
    DestroyMenu(menu);

    if (selected == 1)
        DestroyWindow(hwnd);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        SetTimer(hwnd, kClockTimerId, 1000, nullptr);
        return 0;

    case WM_TIMER:
        if (wParam == kClockTimerId)
            InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd, &ps);
        DrawIsland(hwnd);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_SIZE:
        DiscardDeviceResources();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;

    case WM_RBUTTONUP:
    {
        POINT cursor{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ClientToScreen(hwnd, &cursor);
        ShowExitMenu(hwnd, cursor.x, cursor.y);
        return 0;
    }

    case WM_CONTEXTMENU:
        ShowExitMenu(hwnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, kClockTimerId);
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, g_d2dFactory.GetAddressOf());
    if (FAILED(hr))
    {
        MessageBoxW(nullptr, L"Could not initialize Direct2D.", L"Dynamic Island", MB_ICONERROR);
        return 1;
    }

    hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(g_dwriteFactory.GetAddressOf()));
    if (FAILED(hr))
    {
        MessageBoxW(nullptr, L"Could not initialize DirectWrite.", L"Dynamic Island", MB_ICONERROR);
        return 1;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpfnWndProc = WindowProc;
    wc.lpszClassName = kWindowClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);

    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        MessageBoxW(nullptr, L"Could not register the application window.", L"Dynamic Island", MB_ICONERROR);
        return 1;
    }

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        kWindowClassName, L"Dynamic Island", WS_POPUP,
        0, 0, kWindowWidth, kWindowHeight,
        nullptr, nullptr, instance, nullptr);

    if (!hwnd)
    {
        MessageBoxW(nullptr, L"Could not create the application window.", L"Dynamic Island", MB_ICONERROR);
        return 1;
    }

    const int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    SetWindowPos(
        hwnd, HWND_TOPMOST, (screenWidth - kWindowWidth) / 2, 18,
        kWindowWidth, kWindowHeight, SWP_NOACTIVATE | SWP_SHOWWINDOW);

    const DWM_WINDOW_CORNER_PREFERENCE corners = DWMWCP_ROUND;
    DwmSetWindowAttribute(
        hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof(corners));

    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DiscardDeviceResources();
    return static_cast<int>(msg.wParam);
}
