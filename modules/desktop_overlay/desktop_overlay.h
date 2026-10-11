#pragma once
#include <windows.h>
#include <array>
#include <vector>

#include "desktop_overlay/widget_types.h"

struct Config;

namespace desktop_overlay {

constexpr int kAudioBands = 96;

struct Context {
    HINSTANCE hInstance = nullptr;
    HWND hwnd = nullptr;
    HWND helper_hwnd = nullptr;
    HWINEVENTHOOK hook = nullptr;
    ULONG_PTR gdiplus_token = 0;
    bool enabled = false;
    bool show_desktop = false;
    int last_minute = -1;
    int last_day = -1;
    std::vector<WidgetItem> layers;
    bool has_audio_spectrum = false;
    std::array<float, kAudioBands> audio_bands{};
    bool audio_bands_updated = false;
    HBITMAP dib = nullptr;          // 复用的图层 DIB（尺寸 = 图层包围盒）
    void* dib_bits = nullptr;
    int dib_w = 0;
    int dib_h = 0;
};

bool Init(Context& ctx, const Config& cfg, HINSTANCE hInstance);
void Tick(Context& ctx);
void Shutdown(Context& ctx);

void OnExplorerRestarted(Context& ctx);
void OnDisplayChanged(Context& ctx, int width, int height);
void OnPowerResume(Context& ctx);

}
