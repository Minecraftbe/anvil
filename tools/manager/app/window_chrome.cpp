#include "window_chrome.hpp"

#include "core/log.hpp"
#include "ui/imgui_colors.hpp"

#include <dwmapi.h>
#include <objbase.h>
#include <shobjidl.h>

#include <algorithm>
#include <cmath>

namespace anvil::manager::ui {
namespace {

// DWMWINDOWATTRIBUTE values, named here so the build does not need a newer SDK.
constexpr DWORD kDarkMode = 20, kCorners = 33, kBorderColor = 34, kCaptionColor = 35, kTextColor = 36;

bool light_caption = false;

// The taskbar's interface, made on first use and kept for the process.
ITaskbarList3* taskbar() {
    static ITaskbarList3* list = [] {
        ITaskbarList3* made = nullptr;
        if (FAILED(CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&made)))) return made;
        if (FAILED(made->HrInit())) {
            made->Release();
            made = nullptr;
        }
        return made;
    }();
    return list;
}

}  // namespace

bool system_light_theme() {
    DWORD value = 0, bytes = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, LR"(Software\Microsoft\Windows\CurrentVersion\Themes\Personalize)",
                        L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &bytes) == ERROR_SUCCESS && value != 0;
}

void style_caption(HWND window, bool light) {
    light_caption = light;
    const BOOL dark = light ? FALSE : TRUE;
    DwmSetWindowAttribute(window, kDarkMode, &dark, sizeof(dark));
    const int round = 2;  // DWMWCP_ROUND
    DwmSetWindowAttribute(window, kCorners, &round, sizeof(round));
    const auto& background = ::anvil::ui::kBackground;
    const COLORREF surface = RGB(std::lround(background.x * 255), std::lround(background.y * 255),
                                 std::lround(background.z * 255));
    DwmSetWindowAttribute(window, kCaptionColor, &surface, sizeof(surface));
    caption_activity(window, GetActiveWindow() == window);
}

void caption_activity(HWND window, bool active) {
    const COLORREF border = light_caption ? (active ? RGB(180, 189, 198) : RGB(221, 227, 232))
                                          : (active ? RGB(112, 107, 121) : RGB(73, 69, 79));
    const COLORREF text = light_caption ? (active ? RGB(28, 27, 32) : RGB(83, 94, 105))
                                        : (active ? RGB(230, 224, 233) : RGB(187, 181, 194));
    DwmSetWindowAttribute(window, kBorderColor, &border, sizeof(border));
    DwmSetWindowAttribute(window, kTextColor, &text, sizeof(text));
}

std::wstring window_title(std::wstring_view work) {
    constexpr std::wstring_view kName = L"Anvil Manager";
    if (work.empty()) return std::wstring(kName);
    return std::wstring(work) + L" - " + std::wstring(kName);
}

void set_window_work(HWND window, std::string_view work_utf8) {
    static std::string shown = "\x01";  // never a real work, so the first call sets the title
    if (work_utf8 == shown) return;
    shown = std::string(work_utf8);
    SetWindowTextW(window, window_title(::anvil::widen(shown)).c_str());
}

void set_taskbar_progress(HWND window, TaskbarState state, double done) {
    // Thousandths are as fine as a taskbar button shows.
    const ULONGLONG completed = static_cast<ULONGLONG>(std::lround(std::clamp(done, 0.0, 1.0) * 1000.0));
    static TaskbarState last_state = TaskbarState::None;
    static ULONGLONG last_completed = 0;
    if (state == last_state && (state == TaskbarState::None || completed == last_completed)) return;
    ITaskbarList3* list = taskbar();
    if (list == nullptr) return;
    // Kept only once the shell took it, so a failed call (no button yet, Explorer restarting) is tried again.
    HRESULT result = S_OK;
    switch (state) {
        case TaskbarState::None: result = list->SetProgressState(window, TBPF_NOPROGRESS); break;
        case TaskbarState::Normal: result = list->SetProgressState(window, TBPF_NORMAL); break;
        case TaskbarState::Error: result = list->SetProgressState(window, TBPF_ERROR); break;
    }
    if (SUCCEEDED(result) && state != TaskbarState::None) result = list->SetProgressValue(window, completed, 1000);
    if (FAILED(result)) return;
    last_state = state;
    last_completed = completed;
}

}  // namespace anvil::manager::ui
