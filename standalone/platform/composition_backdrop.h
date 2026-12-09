#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <d2d1.h>

#include <memory>

// GPU-composited backdrop surface hosted by a separate, click-through HWND.
// The owning HWND's SetWindowRgn region clips the entire Composition tree,
// including the blur and tint layers.
class CompositionBackdropSurface {
public:
    CompositionBackdropSurface();
    ~CompositionBackdropSurface();

    CompositionBackdropSurface(const CompositionBackdropSurface&) = delete;
    CompositionBackdropSurface& operator=(const CompositionBackdropSurface&) = delete;

    static bool InitializeRuntime();
    static void ShutdownRuntime();

    bool Initialize(HWND hwnd);
    bool UpdateMaterial(bool acrylic, const D2D1_COLOR_F& tint, float tintAlpha);
    void Reset();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
