#pragma once

#include <windows.h>
#include <ole2.h>
#include <wrl/client.h>
#include <WebView2.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace anvil::manager::web {

// Resource and decompression check only, with no browser or window.
bool check_document();

// Owns the single embedded document and its private WebView2 controller.
// Callbacks only queue input. Native pickers and game actions run later,
// outside the WebView2 callbacks, on the window's STA thread.
class Host : public std::enable_shared_from_this<Host> {
public:
    ~Host();
    void start(HWND window, double screenshot_scale, COLORREF background);
    void resize();
    void focus();
    void moved();
    void send(const std::string& message);
    void capture(const std::filesystem::path& file);

    HRESULT result = S_OK;
    std::string diagnostic;
    bool ready = false;
    bool capturing = false;
    std::int64_t painted = 0;
    std::optional<std::string> request;
    std::optional<std::filesystem::path> dropped;

private:
    HWND window_ = nullptr;
    double screenshot_scale_ = 0;
    COLORREF background_ = 0;
    bool navigated_ = false;
    Microsoft::WRL::ComPtr<ICoreWebView2Controller> controller_;
    Microsoft::WRL::ComPtr<ICoreWebView2> browser_;
    HRESULT create(ICoreWebView2Environment* environment);
    HRESULT initialize(ICoreWebView2Controller* controller);
    void receive(ICoreWebView2WebMessageReceivedEventArgs* args);
};

}  // namespace anvil::manager::web
