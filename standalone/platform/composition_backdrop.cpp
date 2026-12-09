#include "composition_backdrop.h"

#include <DispatcherQueue.h>
#include <d2d1effects.h>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Effects.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Composition.Desktop.h>
#include <winrt/base.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cwchar>

// Keep the interop declarations local to this translation unit. The Windows
// SDK's projected declarations vary between SDK revisions; these ABI contracts
// match the documented WinRT effect and desktop-target interface IIDs.
namespace ABI {
namespace Windows {
namespace Graphics {
namespace Effects {

typedef interface IGraphicsEffectSource IGraphicsEffectSource;

enum GRAPHICS_EFFECT_PROPERTY_MAPPING {
    GRAPHICS_EFFECT_PROPERTY_MAPPING_UNKNOWN,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORX,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORY,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORZ,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORW,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RECT_TO_VECTOR4,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RADIANS_TO_DEGREES,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLORMATRIX_ALPHA_MODE,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR3,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR4
};

#undef INTERFACE
#define INTERFACE IGraphicsEffectD2D1Interop
DECLARE_INTERFACE_IID_(IGraphicsEffectD2D1Interop, IUnknown,
                       "2FC57384-A068-44D7-A331-30982FCF7177")
{
    STDMETHOD(GetEffectId)(GUID* id) PURE;
    STDMETHOD(GetNamedPropertyMapping)(LPCWSTR name, UINT* index,
                                       GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) PURE;
    STDMETHOD(GetPropertyCount)(UINT* count) PURE;
    STDMETHOD(GetProperty)(
        UINT index,
        winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) PURE;
    STDMETHOD(GetSource)(UINT index, IGraphicsEffectSource** source) PURE;
    STDMETHOD(GetSourceCount)(UINT* count) PURE;
};
#undef INTERFACE

}  // namespace Effects
}  // namespace Graphics
}  // namespace Windows
}  // namespace ABI

template <>
inline constexpr winrt::guid winrt::impl::guid_v<ABI::Windows::Graphics::Effects::IGraphicsEffectD2D1Interop>{
    0x2FC57384, 0xA068, 0x44D7, {0xA3, 0x31, 0x30, 0x98, 0x2F, 0xCF, 0x71, 0x77}};

namespace ABI {
namespace Windows {
namespace UI {
namespace Composition {

#undef INTERFACE
#define INTERFACE ICompositorDesktopInterop
DECLARE_INTERFACE_IID_(ICompositorDesktopInterop, IUnknown,
                       "29E691FA-4567-4DCA-B319-D0F207EB6807")
{
    STDMETHOD(CreateDesktopWindowTarget)(HWND hwndTarget, BOOL isTopmost, void** result) PURE;
    STDMETHOD(EnsureOnThread)(DWORD threadId) PURE;
};
#undef INTERFACE

}  // namespace Composition
}  // namespace UI
}  // namespace Windows
}  // namespace ABI

template <>
inline constexpr winrt::guid winrt::impl::guid_v<ABI::Windows::UI::Composition::ICompositorDesktopInterop>{
    0x29E691FA, 0x4567, 0x4DCA, {0xB3, 0x19, 0xD0, 0xF2, 0x07, 0xEB, 0x68, 0x07}};

namespace {

namespace wge = winrt::Windows::Graphics::Effects;
namespace wuc = winrt::Windows::UI::Composition;
namespace wucd = winrt::Windows::UI::Composition::Desktop;
namespace awge = ABI::Windows::Graphics::Effects;
namespace awuc = ABI::Windows::UI::Composition;

using PropertyAbi = winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>;

winrt::Windows::System::DispatcherQueueController g_dispatcherController{nullptr};
wuc::Compositor g_compositor{nullptr};
bool g_runtimeUnavailable = false;

void LogCompositionFailure(const wchar_t* operation, HRESULT hr) noexcept {
    wchar_t message[192]{};
    swprintf_s(message, L"[Dynamic Island] Composition backdrop %s failed (0x%08X).\r\n",
               operation, static_cast<unsigned>(hr));
    OutputDebugStringW(message);
}

BYTE ToByte(float value) noexcept {
    const float clamped = std::clamp(value, 0.0f, 1.0f);
    return static_cast<BYTE>(std::clamp(static_cast<int>(std::lround(clamped * 255.0f)), 0, 255));
}

// Minimal Win2D-style effect descriptor. The Composition effect pipeline
// consumes IGraphicsEffectD2D1Interop metadata and runs the Gaussian blur in
// the compositor; no CPU pixel processing or per-frame bitmap copies occur.
struct GaussianBlurEffect
    : winrt::implements<GaussianBlurEffect, wge::IGraphicsEffect, wge::IGraphicsEffectSource,
                        awge::IGraphicsEffectD2D1Interop> {
    wge::IGraphicsEffectSource Source{nullptr};
    float BlurAmount = 16.0f;
    uint32_t Optimization = 1;  // D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED
    uint32_t BorderMode = D2D1_BORDER_MODE_HARD;

    winrt::hstring Name() { return name_; }
    void Name(winrt::hstring name) { name_ = std::move(name); }

    HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override {
        if (!id) return E_INVALIDARG;
        // D2D1 Gaussian Blur effect CLSID. Keep this TU self-contained instead
        // of depending on a GUID definition supplied by a Windows SDK library.
        static constexpr GUID kGaussianBlurClsid{
            0x1feb6d69, 0x2fe6, 0x4ac9, {0x8c, 0x58, 0x1d, 0x7f, 0x93, 0xe7, 0xa6, 0xa5}};
        *id = kGaussianBlurClsid;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(
        LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override {
        if (!name || !index || !mapping) return E_INVALIDARG;

        if (wcscmp(name, L"BlurAmount") == 0) {
            *index = D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION;
        } else if (wcscmp(name, L"Optimization") == 0) {
            *index = D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION;
        } else if (wcscmp(name, L"BorderMode") == 0) {
            *index = D2D1_GAUSSIANBLUR_PROP_BORDER_MODE;
        } else {
            return E_INVALIDARG;
        }

        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override {
        if (!count) return E_INVALIDARG;
        *count = 3;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetProperty(UINT index, PropertyAbi** value) noexcept override try {
        if (!value) return E_INVALIDARG;
        *value = nullptr;

        using winrt::Windows::Foundation::PropertyValue;
        switch (index) {
            case D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION: {
                auto property = PropertyValue::CreateSingle(BlurAmount);
                *value = reinterpret_cast<PropertyAbi*>(winrt::detach_abi(property));
                break;
            }
            case D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION: {
                auto property = PropertyValue::CreateUInt32(Optimization);
                *value = reinterpret_cast<PropertyAbi*>(winrt::detach_abi(property));
                break;
            }
            case D2D1_GAUSSIANBLUR_PROP_BORDER_MODE: {
                auto property = PropertyValue::CreateUInt32(BorderMode);
                *value = reinterpret_cast<PropertyAbi*>(winrt::detach_abi(property));
                break;
            }
            default:
                return E_BOUNDS;
        }
        return S_OK;
    } catch (...) {
        return winrt::to_hresult();
    }

    HRESULT STDMETHODCALLTYPE GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept override {
        if (!source) return E_INVALIDARG;
        *source = nullptr;
        if (index != 0 || !Source) return E_BOUNDS;
        winrt::copy_to_abi(Source, *reinterpret_cast<void**>(source));
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override {
        if (!count) return E_INVALIDARG;
        *count = 1;
        return S_OK;
    }

private:
    winrt::hstring name_{L"DynamicIslandGaussianBlur"};
};

void PumpMessagesOnce() noexcept {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

void ShutdownDispatcherQueue() noexcept {
    g_compositor = nullptr;
    if (!g_dispatcherController) return;

    try {
        auto action = g_dispatcherController.ShutdownQueueAsync();
        const ULONGLONG deadline = GetTickCount64() + 2000;
        while (action.Status() == winrt::Windows::Foundation::AsyncStatus::Started &&
               GetTickCount64() < deadline) {
            PumpMessagesOnce();
            Sleep(5);
        }
    } catch (...) {
    }

    g_dispatcherController = nullptr;
}

}  // namespace

struct CompositionBackdropSurface::Impl {
    wucd::DesktopWindowTarget target{nullptr};
    wuc::ContainerVisual root{nullptr};
    wuc::SpriteVisual blurVisual{nullptr};
    wuc::SpriteVisual tintVisual{nullptr};
    wuc::CompositionColorBrush tintBrush{nullptr};
    float currentBlur = -1.0f;
    bool currentAcrylic = false;
    bool hasMaterial = false;
    bool hasTint = false;
    D2D1_COLOR_F lastTint{};
    float lastTintAlpha = -1.0f;
};

CompositionBackdropSurface::CompositionBackdropSurface()
    : impl_(std::make_unique<Impl>()) {
}

CompositionBackdropSurface::~CompositionBackdropSurface() {
    Reset();
}

bool CompositionBackdropSurface::InitializeRuntime() {
    if (g_compositor) return true;
    if (g_runtimeUnavailable) return false;

    try {
        // RenderThreadProc already owns a single-threaded WinRT apartment and
        // pumps the Win32 message queue. Attach a DispatcherQueue to that thread
        // before constructing the Compositor, as required by desktop Composition.
        DispatcherQueueOptions options{
            sizeof(DispatcherQueueOptions),
            DQTYPE_THREAD_CURRENT,
            DQTAT_COM_NONE
        };

        const HRESULT queueHr = CreateDispatcherQueueController(
            options,
            reinterpret_cast<PDISPATCHERQUEUECONTROLLER*>(winrt::put_abi(g_dispatcherController)));
        if (FAILED(queueHr)) {
            LogCompositionFailure(L"dispatcher queue creation", queueHr);
            g_runtimeUnavailable = true;
            return false;
        }

        g_compositor = wuc::Compositor();
        return static_cast<bool>(g_compositor);
    } catch (const winrt::hresult_error& error) {
        LogCompositionFailure(L"runtime initialization", error.code());
        ShutdownDispatcherQueue();
    } catch (...) {
        OutputDebugStringW(L"[Dynamic Island] Composition backdrop runtime initialization failed.\r\n");
        ShutdownDispatcherQueue();
    }

    g_runtimeUnavailable = true;
    return false;
}

void CompositionBackdropSurface::ShutdownRuntime() {
    ShutdownDispatcherQueue();
    g_runtimeUnavailable = false;
}

bool CompositionBackdropSurface::Initialize(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd) || !InitializeRuntime()) return false;
    if (impl_->target) return true;

    try {
        auto interop = g_compositor.as<awuc::ICompositorDesktopInterop>();
        const HRESULT hr = interop->CreateDesktopWindowTarget(hwnd, FALSE, winrt::put_abi(impl_->target));
        if (FAILED(hr)) {
            LogCompositionFailure(L"desktop target creation", hr);
            return false;
        }

        impl_->root = g_compositor.CreateContainerVisual();
        impl_->root.RelativeSizeAdjustment({1.0f, 1.0f});

        impl_->blurVisual = g_compositor.CreateSpriteVisual();
        impl_->blurVisual.RelativeSizeAdjustment({1.0f, 1.0f});

        impl_->tintVisual = g_compositor.CreateSpriteVisual();
        impl_->tintVisual.RelativeSizeAdjustment({1.0f, 1.0f});

        impl_->root.Children().InsertAtTop(impl_->blurVisual);
        impl_->root.Children().InsertAtTop(impl_->tintVisual);
        impl_->target.Root(impl_->root);
        return true;
    } catch (const winrt::hresult_error& error) {
        LogCompositionFailure(L"visual tree initialization", error.code());
    } catch (...) {
        OutputDebugStringW(L"[Dynamic Island] Composition backdrop visual tree initialization failed.\r\n");
    }

    Reset();
    return false;
}

bool CompositionBackdropSurface::UpdateMaterial(
    bool acrylic, const D2D1_COLOR_F& tint, float tintAlpha) {
    if (!impl_->target || !g_compositor) return false;

    try {
        // Blur uses a softer desktop sample; Acrylic uses a stronger blur and
        // richer tint. Both are retained-mode Composition effects on the GPU.
        const float blurAmount = acrylic ? 26.0f : 15.0f;
        if (!impl_->hasMaterial || impl_->currentBlur != blurAmount) {
            auto backdrop = g_compositor.CreateBackdropBrush();
            wge::IGraphicsEffectSource top = wuc::CompositionEffectSourceParameter(L"backdrop");

            auto blur = winrt::make_self<GaussianBlurEffect>();
            blur->Source = top;
            blur->BlurAmount = blurAmount;
            top = *blur;

            auto factory = g_compositor.CreateEffectFactory(top.as<wge::IGraphicsEffect>());
            auto brush = factory.CreateBrush();
            brush.SetSourceParameter(L"backdrop", backdrop);
            impl_->blurVisual.Brush(brush);

            impl_->currentBlur = blurAmount;
            impl_->currentAcrylic = acrylic;
            impl_->hasMaterial = true;
        }

        const float tintStrength = std::clamp(tintAlpha * (acrylic ? 1.0f : 0.22f), 0.0f, 1.0f);
        const bool tintChanged =
            !impl_->hasTint || impl_->lastTint.r != tint.r || impl_->lastTint.g != tint.g ||
            impl_->lastTint.b != tint.b || impl_->lastTintAlpha != tintStrength;

        if (tintChanged) {
            const winrt::Windows::UI::Color color{
                ToByte(tintStrength), ToByte(tint.r), ToByte(tint.g), ToByte(tint.b)
            };
            if (!impl_->tintBrush) {
                impl_->tintBrush = g_compositor.CreateColorBrush(color);
                impl_->tintVisual.Brush(impl_->tintBrush);
            } else {
                impl_->tintBrush.Color(color);
            }
            impl_->lastTint = tint;
            impl_->lastTintAlpha = tintStrength;
            impl_->hasTint = true;
        }

        impl_->currentAcrylic = acrylic;
        return true;
    } catch (const winrt::hresult_error& error) {
        LogCompositionFailure(L"material update", error.code());
    } catch (...) {
        OutputDebugStringW(L"[Dynamic Island] Composition backdrop material update failed.\r\n");
    }

    return false;
}

void CompositionBackdropSurface::Reset() {
    if (!impl_) return;

    try {
        if (impl_->blurVisual) impl_->blurVisual.Brush(nullptr);
        if (impl_->tintVisual) impl_->tintVisual.Brush(nullptr);
        if (impl_->target) impl_->target.Root(nullptr);
    } catch (...) {
    }

    impl_->blurVisual = nullptr;
    impl_->tintVisual = nullptr;
    impl_->tintBrush = nullptr;
    impl_->root = nullptr;
    impl_->target = nullptr;
    impl_->currentBlur = -1.0f;
    impl_->hasMaterial = false;
    impl_->hasTint = false;
    impl_->lastTintAlpha = -1.0f;
}
