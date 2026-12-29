#include "web_host.hpp"

#include "core/log.hpp"
#include "zip/zip.hpp"

#include <shlobj.h>
#include <shlwapi.h>
#include <wrl.h>

#include <algorithm>
#include <charconv>
#include <string_view>

namespace anvil::manager::web {
namespace {

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

#define CHECK_HR(call) do { const HRESULT hr_ = (call); if (FAILED(hr_)) return hr_; } while (false)

struct WebString {
    LPWSTR data = nullptr;
    ~WebString() { CoTaskMemFree(data); }
    std::wstring_view get() const { return data ? std::wstring_view(data) : std::wstring_view{}; }
};

std::wstring document() {
    HRSRC resource = FindResourceW(nullptr, L"ANVIL_UI", RT_RCDATA);
    if (!resource) return {};
    const auto* data = static_cast<const uint8_t*>(LockResource(LoadResource(nullptr, resource)));
    if (!data) return {};
    std::string error;
    const auto archive = zip::ZipArchive::open({data, data + SizeofResource(nullptr, resource)}, error);
    if (!archive) return {};
    const auto* entry = archive->find("manager.html");
    if (!entry || entry->size > 2000000) return {};
    const auto source = archive->read(*entry, error);
    if (!source) return {};
    std::wstring html = widen(*source);
    // Only the embedded script and style may run. No plugin data is
    // interpolated into this document: it travels as JSON after startup.
    GUID id{};
    wchar_t value[40]{};
    if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, value, static_cast<int>(std::size(value)))) return {};
    const std::wstring nonce(value + 1, 36);
    constexpr std::wstring_view token = L"__ANVIL_NONCE__";
    if (!html.contains(token)) return {};
    for (auto at = html.find(token); at != std::wstring::npos; at = html.find(token, at + nonce.size())) {
        html.replace(at, token.size(), nonce);
    }
    return html;
}

// Only a real file supplied by the browser in a drop event is accepted.
// The page cannot submit a path string or request arbitrary file access.
std::optional<std::filesystem::path> dropped_file(ICoreWebView2WebMessageReceivedEventArgs* args) {
    ComPtr<ICoreWebView2WebMessageReceivedEventArgs2> event;
    ComPtr<ICoreWebView2ObjectCollectionView> objects;
    ComPtr<IUnknown> first;
    ComPtr<ICoreWebView2File> file;
    UINT32 count = 0;
    WebString path;
    if (FAILED(args->QueryInterface(IID_PPV_ARGS(&event))) || FAILED(event->get_AdditionalObjects(&objects)) ||
        !objects || FAILED(objects->get_Count(&count)) || !count || FAILED(objects->GetValueAtIndex(0, &first)) ||
        !first || FAILED(first.As(&file)) || FAILED(file->get_Path(&path.data)) || !path.data) return std::nullopt;
    std::filesystem::path source(path.data);
    if (!source.is_absolute()) return std::nullopt;
    return source;
}

}  // namespace

bool check_document() {
    return !document().empty();
}

Host::~Host() {
    if (controller_) controller_->Close();
}

void Host::start(HWND window, double screenshot_scale, COLORREF background) {
    window_ = window;
    screenshot_scale_ = screenshot_scale;
    background_ = background;
    WebString local;
    result = SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local.data);
    if (FAILED(result)) return;
    const auto folder = std::filesystem::path(local.data) / L"Anvil" / L"WebView2";
    result = CreateCoreWebView2EnvironmentWithOptions(nullptr, folder.c_str(), nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [weak = weak_from_this()](HRESULT status, ICoreWebView2Environment* environment) -> HRESULT {
                if (const auto self = weak.lock()) {
                    self->result = FAILED(status) ? status : environment ? self->create(environment) : E_FAIL;
                }
                return S_OK;
            }).Get());
}

HRESULT Host::create(ICoreWebView2Environment* environment) {
    ComPtr<ICoreWebView2Environment10> runtime;
    ComPtr<ICoreWebView2ControllerOptions> options;
    CHECK_HR(environment->QueryInterface(IID_PPV_ARGS(&runtime)));
    CHECK_HR(runtime->CreateCoreWebView2ControllerOptions(&options));
    CHECK_HR(options->put_IsInPrivateModeEnabled(TRUE));
    return runtime->CreateCoreWebView2ControllerWithOptions(window_, options.Get(),
        Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
            [weak = weak_from_this()](HRESULT status, ICoreWebView2Controller* controller) -> HRESULT {
                if (const auto self = weak.lock()) {
                    self->result = FAILED(status) ? status : controller ? self->initialize(controller) : E_FAIL;
                }
                return S_OK;
            }).Get());
}

HRESULT Host::initialize(ICoreWebView2Controller* controller) {
    controller_ = controller;
    CHECK_HR(controller->get_CoreWebView2(&browser_));
    ComPtr<ICoreWebView2Controller3> display;
    CHECK_HR(controller_.As(&display));
    const COREWEBVIEW2_COLOR color{255, GetRValue(background_), GetGValue(background_), GetBValue(background_)};
    CHECK_HR(display->put_DefaultBackgroundColor(color));
    if (screenshot_scale_ > 0) {
        CHECK_HR(display->put_ShouldDetectMonitorScaleChanges(FALSE));
        CHECK_HR(display->put_RasterizationScale(screenshot_scale_));
    }
    resize();
    CHECK_HR(controller->put_IsVisible(TRUE));

    ComPtr<ICoreWebView2Settings> settings;
    CHECK_HR(browser_->get_Settings(&settings));
    CHECK_HR(settings->put_AreHostObjectsAllowed(FALSE));
    CHECK_HR(settings->put_AreDevToolsEnabled(FALSE));
    CHECK_HR(settings->put_AreDefaultContextMenusEnabled(FALSE));
    CHECK_HR(settings->put_AreDefaultScriptDialogsEnabled(FALSE));
    CHECK_HR(settings->put_IsStatusBarEnabled(FALSE));
    CHECK_HR(settings->put_IsZoomControlEnabled(FALSE));
    CHECK_HR(settings->put_IsBuiltInErrorPageEnabled(FALSE));
    ComPtr<ICoreWebView2Settings6> more;
    CHECK_HR(settings.As(&more));
    CHECK_HR(more->put_AreBrowserAcceleratorKeysEnabled(FALSE));
    CHECK_HR(more->put_IsPasswordAutosaveEnabled(FALSE));
    CHECK_HR(more->put_IsGeneralAutofillEnabled(FALSE));
    CHECK_HR(more->put_IsSwipeNavigationEnabled(FALSE));
    CHECK_HR(more->put_IsPinchZoomEnabled(FALSE));

    // NavigateToString starts as a data:text/html navigation and commits
    // with an about:blank source. Permit this first document only. All
    // external links go through the checked open_url path in C++.
    EventRegistrationToken token{};
    CHECK_HR(browser_->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
        [weak = weak_from_this()](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT {
            WebString uri;
            const auto self = weak.lock();
            if (!self || self->navigated_) return args->put_Cancel(TRUE);
            if (FAILED(args->get_Uri(&uri.data)) ||
                (uri.get() != L"about:blank" && !uri.get().starts_with(L"data:text/html"))) {
                self->result = E_ACCESSDENIED;
                self->diagnostic = "Unexpected initial navigation";
                return args->put_Cancel(TRUE);
            }
            self->navigated_ = true;
            return S_OK;
        }).Get(), &token));
    CHECK_HR(browser_->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
        [weak = weak_from_this()](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
            BOOL success = FALSE;
            if (const auto self = weak.lock(); self && !self->ready && (FAILED(args->get_IsSuccess(&success)) || !success)) {
                self->diagnostic = "Initial navigation failed";
                self->result = E_FAIL;
            }
            return S_OK;
        }).Get(), &token));
    CHECK_HR(browser_->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
        [](ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs* args) -> HRESULT {
            return args->put_Handled(TRUE);
        }).Get(), &token));
    CHECK_HR(browser_->add_PermissionRequested(Callback<ICoreWebView2PermissionRequestedEventHandler>(
        [](ICoreWebView2*, ICoreWebView2PermissionRequestedEventArgs* args) -> HRESULT {
            return args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
        }).Get(), &token));
    ComPtr<ICoreWebView2_4> downloads;
    CHECK_HR(browser_.As(&downloads));
    CHECK_HR(downloads->add_DownloadStarting(Callback<ICoreWebView2DownloadStartingEventHandler>(
        [](ICoreWebView2*, ICoreWebView2DownloadStartingEventArgs* args) -> HRESULT {
            return args->put_Cancel(TRUE);
        }).Get(), &token));
    CHECK_HR(browser_->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
        [weak = weak_from_this()](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
            if (const auto self = weak.lock()) self->receive(args);
            return S_OK;
        }).Get(), &token));
    CHECK_HR(browser_->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>(
        [weak = weak_from_this()](ICoreWebView2*, ICoreWebView2ProcessFailedEventArgs* args) -> HRESULT {
            COREWEBVIEW2_PROCESS_FAILED_KIND kind{};
            if (SUCCEEDED(args->get_ProcessFailedKind(&kind)) &&
                (kind == COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED ||
                 kind == COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED)) {
                if (const auto self = weak.lock()) self->result = E_FAIL;
            }
            return S_OK;
        }).Get(), &token));
    const auto html = document();
    if (html.empty()) return E_FAIL;
    return browser_->NavigateToString(html.c_str());
}

void Host::receive(ICoreWebView2WebMessageReceivedEventArgs* args) {
    WebString source;
    if (!navigated_ || FAILED(args->get_Source(&source.data)) || source.get() != L"about:blank") return;
    WebString text;
    if (SUCCEEDED(args->TryGetWebMessageAsString(&text.data))) {
        const auto data = text.get();
        if (data == L"ready") {
            ready = true;
            if (GetFocus() == window_) focus();
        } else if (data == L"drop" && ready && !screenshot_scale_) {
            dropped = dropped_file(args);
        } else if (data.starts_with(L"painted:") && data.size() < 40 && screenshot_scale_) {
            const std::string number = narrow(std::wstring(data.substr(8)));
            std::int64_t revision = 0;
            if (std::from_chars(number.data(), number.data() + number.size(), revision).ec == std::errc{}) painted = revision;
        } else if (data.starts_with(L"error:")) {
            diagnostic = narrow(std::wstring(data.substr(0, 512)));
            result = E_FAIL;
        }
        return;
    }
    WebString json;
    if (!screenshot_scale_ && ready && !request && SUCCEEDED(args->get_WebMessageAsJson(&json.data))) {
        // An oversize edit is rejected in the same way as a stale event.
        // Return the current view so the page can accept another action.
        request = json.get().size() <= 65536 ? narrow(std::wstring(json.get())) : std::string{};
    }
}

void Host::resize() {
    RECT area{};
    if (controller_ && GetClientRect(window_, &area)) {
        controller_->put_Bounds(area);
        controller_->put_IsVisible(!IsIconic(window_));
    }
}

void Host::focus() {
    if (controller_ && !screenshot_scale_) controller_->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
}

void Host::moved() {
    if (controller_) controller_->NotifyParentWindowPositionChanged();
}

void Host::send(const std::string& message) {
    result = browser_->PostWebMessageAsJson(widen(message).c_str());
}

void Host::capture(const std::filesystem::path& file) {
    ComPtr<IStream> stream;
    result = SHCreateStreamOnFileEx(file.c_str(), STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE,
                                    FILE_ATTRIBUTE_NORMAL, TRUE, nullptr, &stream);
    if (FAILED(result)) return;
    capturing = true;
    result = browser_->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, stream.Get(),
        Callback<ICoreWebView2CapturePreviewCompletedHandler>(
            [weak = weak_from_this(), stream](HRESULT status) -> HRESULT {
                if (const auto self = weak.lock()) {
                    self->capturing = false;
                    self->result = FAILED(status) ? status : stream->Commit(STGC_DEFAULT);
                }
                return S_OK;
            }).Get());
}

#undef CHECK_HR

}  // namespace anvil::manager::web
