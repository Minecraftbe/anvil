// AnvilManager.exe (design §15, issue #59): the player's installer and
// management tool. One exe with the Anvil package of its own version in its
// resources; the UI runs in a private WebView2 controller.
//
//   AnvilManager.exe [--game <EU4 folder>] [--updated-from <version> [--retry-elevated]]   (the last two: from the Manager it replaced)
//   AnvilManager.exe --check-package          exit code 0 when the package and the catalog it carries are sound
//   AnvilManager.exe --remove-after-exit <exe> <pid>   (internal: the uninstall's last step)
//   AnvilManager.exe --elevated-step <folder> <sha256>   (internal: one step as administrator, elevation.hpp)
//   AnvilManager.exe --screenshot <dir> --game <folder> [--lang <code>] [--scale <percent>]
//                    [--tab <name>] [--select <plugin>|#mods] [--build <id>]
//                    [--dialog install|uninstall|approve|zip:<file>|download:<id>|list-on|list-off|list-offer|list-approved|list-failed|denied|denied-approve|elevating|not-now:<why>|try-again|go-back]
//                    [--origin <case>] [--list fetched|failed|unsigned] [--team-list <file>]... [--ask-releases]
//                    [--update ready|blocked|running|done|newer|later|pin-ready|pin-running|pin-cancelled|
//                              pin-failed-<offline|damaged|denied|disk|list>|pin-done|pin-newer|rolled|kept]
//                    [--updates ask|off|notify|auto]
//                    [--width <px>] [--height <px>] [--theme <id>] [--accent <id>]
//                    [--font <family>] [--font-size <px>] [--weight <value>]
//       ADR 0013, point 13: draws each tab (or only <name>) in a hidden window,
//       writes <dir>/<tab>.png and exits; it reads the folder and writes nothing
//       else. --build takes a fixture's eu4.exe for that game build; --origin gives the
//       selected plugin and the prompts a sample case of the origin card (manager_app.hpp),
//       --list the From mods line a sample copy of the team's list (unsigned: the list and the
//       Catalog tab's catalog failed the signature check), --team-list hands a
//       copy of the team's list over as a fetch would (its warnings), --ask-releases the
//       Overview page the question of how Anvil updates, --update Overview's update card in that state,
//       --updates the value of Updates it shows.
#include "core/log.hpp"
#include "core/playset.hpp"
#include "core/trusted_list.hpp"
#include "elevation.hpp"
#include "i18n/message.hpp"
#include "i18n/translate.hpp"
#include "manager_app.hpp"
#include "net/https.hpp"
#include "platform.hpp"
#include "ui.hpp"
#include "web_host.hpp"
#include "window_chrome.hpp"

#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <windowsx.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <sstream>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace anvil::manager;
namespace fs = std::filesystem;

ManagerApp* g_app = nullptr;
web::Host* g_host = nullptr;
float g_scale = 1.0f;
bool g_preview = false;

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    // Preserve posted pointer input for UI tests (#106). Real input goes
    // straight to the embedded child. Never post outside this window tree.
    if (!g_preview && g_host && g_host->ready &&
        (message == WM_MOUSEMOVE || (message >= WM_LBUTTONDOWN && message <= WM_MBUTTONDBLCLK))) {
        POINT p{GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        HWND target = window;
        while (const HWND child = ChildWindowFromPointEx(target, p, CWP_SKIPINVISIBLE | CWP_SKIPDISABLED | CWP_SKIPTRANSPARENT)) {
            if (child == target) break;
            MapWindowPoints(target, child, &p, 1);
            target = child;
        }
        if (target != window) PostMessageW(target, message, wparam, MAKELPARAM(p.x, p.y));
        return 0;
    }
    switch (message) {
    case WM_SIZE:
        if (g_host) g_host->resize();
        return 0;
    case WM_MOVE:
        if (g_host) g_host->moved();
        break;
    case WM_SETFOCUS:
        if (g_host) g_host->focus();
        return 0;
    case WM_SETTINGCHANGE:
    case WM_THEMECHANGED:
        if (g_app) g_app->refresh_theme();
        break;
    case WM_DPICHANGED: {
        if (g_preview) return 0;
        g_scale = HIWORD(wparam) / 96.0f;
        const RECT* suggested = reinterpret_cast<const RECT*>(lparam);
        SetWindowPos(window, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                     suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_NCACTIVATE:
        // The border and the caption's text follow the window's activity (Forge 2, §6.1).
        anvil::manager::ui::caption_activity(window, wparam != FALSE);
        break;
    case WM_GETMINMAXINFO: {
        auto* info = reinterpret_cast<MINMAXINFO*>(lparam);
        info->ptMinTrackSize = {static_cast<LONG>(720 * g_scale), static_cast<LONG>(480 * g_scale)};
        return 0;
    }
    case WM_DROPFILES: {
        const HDROP drop = reinterpret_cast<HDROP>(wparam);
        wchar_t path[MAX_PATH * 4] = {};
        if (DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0) > 0 && DragQueryFileW(drop, 0, path, static_cast<UINT>(std::size(path))) > 0 &&
            !g_preview && g_app != nullptr && !ui::document.modal()) {
            g_app->dropped(path);
        }
        DragFinish(drop);
        return 0;
    }
    case WM_SYSCOMMAND:
        if ((wparam & 0xfff0) == SC_KEYMENU) return 0;  // no menu on Alt
        break;
    case WM_CLOSE:
        // An Anvil update writes the game folder: the window stays until it is done (its card says so).
        if (g_app != nullptr && g_app->updating()) {
            MessageBeep(MB_ICONWARNING);
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

// --check-package: the package is in the resources, reads back and carries
// this Manager's version.dll, and the plugin catalog validates (the CI and
// release check).
int check_package() {
    std::string error;
    if (!web::check_document()) return 1;
    if (!load_embedded_catalog(error)) return 1;
    const auto package = load_embedded_package(error);
    if (!package) return 1;
    const ZipEntry* dll = package->zip.find("version.dll");
    if (dll == nullptr) return 1;
    wchar_t temp[MAX_PATH + 1] = {};
    GetTempPathW(MAX_PATH + 1, temp);
    const fs::path copy = fs::path(temp) / (L"anvil-manager-check-" + std::to_wstring(GetCurrentProcessId()) + L".dll");
    const auto bytes = package->zip.read(*dll, error);
    bool ok = bytes.has_value();
    if (ok) {
        HANDLE file = CreateFileW(copy.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD written = 0;
        ok = file != INVALID_HANDLE_VALUE && WriteFile(file, bytes->data(), static_cast<DWORD>(bytes->size()), &written, nullptr) &&
             written == bytes->size();
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    }
    const auto product = ok ? read_dll_product(copy) : std::nullopt;
    DeleteFileW(copy.c_str());
    return product && product->name == "Anvil" && product->version == ANVIL_VERSION ? 0 : 1;
}

// The screenshot mode's options (the top of this file).
struct ShotOptions {
    fs::path out;
    std::string tab;     // English name; "" for every tab
    std::string select;  // plugin id
    std::string build;
    std::string dialog;  // "install", "uninstall", "approve", "zip:<file>", "download:<id>": the shot shows that dialog over the page
    std::string origin;  // ManagerApp::Screenshot::origin
    std::string list;    // ManagerApp::Screenshot::list
    bool ask_releases = false;
    std::string update;   // ManagerApp::Screenshot::update
    std::string updates;  // ManagerApp::Screenshot::updates
    std::vector<fs::path> team_lists;  // copies of the team's list, offered in order as if fetched (--team-list)
    std::string theme, accent, font;
    int font_size = 19, weight = 400;
    int scale = 100;
    int width = 1280;  // the window's width at 100 % (docs/ui-forge-2.md §4): a narrower one shows the sidebar's rail
    int height = 840;  // its height at 100 %: a taller one shows a long list whole
};

// The tabs in their order, by the English names their ids use.
constexpr const char* kShotTabs[] = {"Overview", "Catalog", "Plugins", "Benchmark", "Crashes", "Log", "Appearance", "About"};

std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    // Never load DLLs from the game folder (it holds Anvil's own version.dll) or the current one.
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetDllDirectoryW(L"");

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> args(argv, argv + argc);
    LocalFree(argv);
    fs::path game;
    ManagerApp::Relaunched relaunched;
    std::optional<ShotOptions> shot;
    const auto shot_options = [&]() -> ShotOptions& {
        if (!shot) shot.emplace();
        return *shot;
    };
    for (size_t i = 1; i < args.size(); ++i) {
        if (args[i] == L"--check-package") return check_package();
        if (args[i] == L"--remove-after-exit" && i + 2 < args.size()) {
            return run_remove_after_exit(args[i + 1], static_cast<DWORD>(std::wcstoul(args[i + 2].c_str(), nullptr, 10)));
        }
        // No window: the step, its result, the exit.
        if (args[i] == L"--elevated-step" && i + 2 < args.size()) return run_elevated_step_command(args[i + 1], args[i + 2]);
        if (args[i] == L"--game" && i + 1 < args.size()) game = absolute_folder(args[++i]);
        if (args[i] == L"--screenshot" && i + 1 < args.size()) shot_options().out = args[++i];
        if (args[i] == L"--tab" && i + 1 < args.size()) shot_options().tab = anvil::narrow(args[++i]);
        if (args[i] == L"--select" && i + 1 < args.size()) shot_options().select = anvil::narrow(args[++i]);
        if (args[i] == L"--build" && i + 1 < args.size()) shot_options().build = anvil::narrow(args[++i]);
        if (args[i] == L"--dialog" && i + 1 < args.size()) shot_options().dialog = anvil::narrow(args[++i]);
        if (args[i] == L"--origin" && i + 1 < args.size()) shot_options().origin = anvil::narrow(args[++i]);
        if (args[i] == L"--list" && i + 1 < args.size()) shot_options().list = anvil::narrow(args[++i]);
        if (args[i] == L"--ask-releases") shot_options().ask_releases = true;
        if (args[i] == L"--update" && i + 1 < args.size()) shot_options().update = anvil::narrow(args[++i]);
        if (args[i] == L"--updates" && i + 1 < args.size()) shot_options().updates = anvil::narrow(args[++i]);
        // Started by the Manager it replaces (self_update.hpp, ADR 0026 point 14).
        if (args[i] == L"--updated-from" && i + 1 < args.size()) relaunched.updated_from = anvil::narrow(args[++i]);
        if (args[i] == L"--retry-elevated") relaunched.retry_elevated = true;
        if (args[i] == L"--staged" && i + 1 < args.size()) relaunched.staged = anvil::narrow(args[++i]);
        if (args[i] == L"--team-list" && i + 1 < args.size()) shot_options().team_lists.push_back(args[++i]);
        if (args[i] == L"--scale" && i + 1 < args.size()) shot_options().scale = std::max(50, _wtoi(args[++i].c_str()));
        if (args[i] == L"--theme" && i + 1 < args.size()) shot_options().theme = anvil::narrow(args[++i]);
        if (args[i] == L"--accent" && i + 1 < args.size()) shot_options().accent = anvil::narrow(args[++i]);
        if (args[i] == L"--font" && i + 1 < args.size()) shot_options().font = anvil::narrow(args[++i]);
        if (args[i] == L"--font-size" && i + 1 < args.size()) shot_options().font_size = _wtoi(args[++i].c_str());
        if (args[i] == L"--weight" && i + 1 < args.size()) shot_options().weight = _wtoi(args[++i].c_str());
        if (args[i] == L"--width" && i + 1 < args.size()) shot_options().width = std::max(720, _wtoi(args[++i].c_str()));
        if (args[i] == L"--height" && i + 1 < args.size()) shot_options().height = std::max(480, _wtoi(args[++i].c_str()));
        // The Manager's own language, which every later choice of it honours. Not
        // through ANVIL_LANGUAGE: the game the Manager starts would inherit it.
        if (args[i] == L"--lang" && i + 1 < args.size()) {
            anvil::i18n::force_process_language(anvil::i18n::language_named(anvil::narrow(args[++i])));
        }
    }
    if (shot && shot->out.empty()) return 2;
    // The screenshot mode's team's list: each file as a fetch under the release
    // check would hand it over (it shows and warns); one with a newer `schema`
    // is refused as a fetch is, and the copy in hand stays.
    if (shot) {
        for (const fs::path& file : shot->team_lists) {
            std::ifstream in(file, std::ios::binary);
            std::stringstream text;
            text << in.rdbuf();
            if (!in) return 3;
            const anvil::trusted::ParseResult r =
                anvil::trusted::run_copies().offer_fetched(text.str(), anvil::trusted::Copies::Consent::ReleaseCheck);
            if (!r.list && !r.newer_schema) return 3;
        }
    }
    if (!shot) remove_stale_copies();
    // The language of EU4's settings, then Steam's or Windows' CJK (#158, lab#93);
    // ManagerApp follows the chosen game folder later.
    anvil::i18n::set_language(anvil::i18n::choose_manager_language(anvil::eu4_user_dir(game)).language);

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    std::string package_error;
    std::optional<Package> package = load_embedded_package(package_error);

    WNDCLASSEXW window_class{sizeof(window_class)};
    window_class.style = CS_CLASSDC;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    // No white flash before the first frame and while resizing.
    window_class.hbrBackground = CreateSolidBrush(RGB(0x14, 0x12, 0x18));
    // The icon of the title bar, the taskbar and Alt+Tab.
    window_class.hIcon = static_cast<HICON>(LoadImageW(instance, L"ANVIL_ICON", IMAGE_ICON, 0, 0, LR_DEFAULTSIZE));
    window_class.hIconSm = static_cast<HICON>(LoadImageW(instance, L"ANVIL_ICON", IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                                         GetSystemMetrics(SM_CYSMICON), 0));
    window_class.lpszClassName = L"AnvilManager";
    RegisterClassExW(&window_class);

    const HMONITOR monitor = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    UINT dpi_x = 96, dpi_y = 96;
    using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
    if (const HMODULE shcore = LoadLibraryExW(L"shcore.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        if (const auto get_dpi = reinterpret_cast<GetDpiForMonitorFn>(GetProcAddress(shcore, "GetDpiForMonitor"))) {
            get_dpi(monitor, 0, &dpi_x, &dpi_y);
        }
    }
    g_preview = shot.has_value();
    g_scale = shot ? shot->scale / 100.0f : dpi_x / 96.0f;
    // The screenshot mode's window is a hidden popup: its client area is the whole window.
    const HWND window = CreateWindowExW(0, window_class.lpszClassName, L"Anvil Manager", shot ? WS_POPUP : WS_OVERLAPPEDWINDOW,
                                        shot ? 0 : CW_USEDEFAULT, shot ? 0 : CW_USEDEFAULT, static_cast<int>((shot ? shot->width : 1280) * g_scale),
                                        static_cast<int>((shot ? shot->height : 840) * g_scale), nullptr, nullptr, instance, nullptr);
    if (window == nullptr) return 1;
    if (!shot) g_scale = GetDpiForWindow(window) / 96.0f;

    std::optional<ManagerApp::Screenshot> screenshot;
    if (shot) screenshot = ManagerApp::Screenshot{shot->build, shot->origin, shot->list, shot->ask_releases, shot->update,
                                                         shot->updates};
    auto app = std::make_unique<ManagerApp>(window, std::move(package), package_error, game, screenshot,
                                            shot ? ManagerApp::Relaunched{} : relaunched);
    g_app = app.get();
    if (shot) app->preview_appearance(shot->theme, shot->accent, shot->font, shot->font_size, shot->weight);
    app->apply_accent();
    auto host = std::make_shared<web::Host>();
    g_host = host.get();
    host->start(window, shot ? g_scale : 0.0, ui::caption_surface(app->light_theme()));
    if (!shot) {
        DragAcceptFiles(window, TRUE);
        ShowWindow(window, show);
        UpdateWindow(window);
    }

    // The screenshot mode: the tabs to draw, each given frames to settle after
    // the folder is read; 60 s at most for the whole.
    std::vector<std::string> shot_tabs;
    if (shot) {
        std::error_code ec;
        fs::create_directories(shot->out, ec);
        if (!shot->tab.empty()) {
            shot_tabs.push_back(shot->tab);
        } else {
            shot_tabs.assign(std::begin(kShotTabs), std::end(kShotTabs));
        }
        app->show_tab(shot_tabs.front());
        if (!shot->select.empty()) app->select_plugin(shot->select);
        if (!shot->dialog.empty()) app->open_dialog(shot->dialog);
    }
    const auto shot_started = std::chrono::steady_clock::now();
    size_t shot_index = 0;
    bool capturing = false;
    int exit_code = 0;
    bool done = false;
    auto next_poll = shot_started;
    auto painted_at = shot_started;
    std::int64_t last_paint = 0;
    while (!done) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                done = true;
                break;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (done) break;
        const auto now = std::chrono::steady_clock::now();
        if (FAILED(host->result) || ((!host->ready || shot) && now - shot_started > std::chrono::seconds(60))) {
            exit_code = 1;
            if (shot) {
                std::fprintf(stderr, "WebView2 0x%08lx (ready=%d, painted=%lld): %s\n",
                             static_cast<unsigned long>(host->result), host->ready ? 1 : 0, host->painted, host->diagnostic.c_str());
            } else {
                const std::wstring error = anvil::widen(anvil::i18n::tr(
                    "Anvil Manager could not open the window. Install or repair Microsoft Edge WebView2 Runtime, then try again."));
                MessageBoxW(window, error.c_str(), L"Anvil Manager", MB_ICONERROR);
            }
            break;
        }
        if (capturing && !host->capturing) {
            if (++shot_index == shot_tabs.size()) break;
            capturing = false;
            app->show_tab(shot_tabs[shot_index]);
            next_poll = now;
        }
        if (host->ready && !capturing && (host->request || host->dropped || now >= next_poll)) {
            app->tick();
            app->apply_accent();
            if (host->dropped) {
                if (!ui::document.modal()) app->dropped(*host->dropped);
                host->dropped.reset();
            }
            app->draw();
            bool changed = ui::document.publish();
            if (host->request) {
                if (!changed && ui::document.accept(*host->request)) {
                    app->draw();
                    ui::document.finish_action();
                    app->apply_accent();
                    app->draw();
                    ui::document.publish();
                }
                host->request.reset();
                changed = true;
            }
            if (changed) host->send(ui::document.message());
            if (app->should_close()) {
                DestroyWindow(window);
                continue;
            }
            next_poll = now + std::chrono::milliseconds(shot ? 40 : app->updating() ? 80 : 250);
        }
        if (shot && !capturing && app->settled() && host->painted > 0 && host->painted == ui::document.revision()) {
            if (last_paint != host->painted) {
                last_paint = host->painted;
                painted_at = now;
            } else if (now - painted_at >= std::chrono::milliseconds(100)) {
                const std::string suffix = shot->dialog.empty() ? "" : "-" + lower(shot->dialog.substr(0, shot->dialog.find(':')));
                host->capture(shot->out / anvil::widen(lower(shot_tabs[shot_index]) + suffix + ".png"));
                capturing = true;
            }
        }
        MsgWaitForMultipleObjectsEx(0, nullptr, shot ? 16 : 60, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }

    g_host = nullptr;
    host.reset();
    g_app = nullptr;
    // A catalog or release check, a plugin download or a report upload may still
    // run on a worker thread, and the app's futures wait for it: end them, so the
    // process does not stay on without a window until a slow transfer is done.
    anvil::net::cancel_all();
    app.reset();
    if (IsWindow(window)) DestroyWindow(window);
    UnregisterClassW(window_class.lpszClassName, instance);
    DeleteObject(window_class.hbrBackground);
    CoUninitialize();
    return exit_code;
}
