// The window posts a description of its controls, never HTML or script.
// One View lives on the UI thread. Rendering can be repeated after a
// request without keeping callbacks into a snapshot or stack frame alive.
#pragma once

#include "core/json.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace anvil::manager::web {

class View {
public:
    // The UI thread first publishes a passive view after polling the host.
    // If a request still belongs to that revision, a second pass delivers
    // it to one matching control. Publish a fresh view after the action.
    void begin();
    bool publish();
    bool accept(std::string_view request);
    void finish_action();
    std::string message() const;
    std::int64_t revision() const { return revision_; }

    Json& add(std::string_view kind, std::string_view label = {}, std::string_view detail = {},
              std::string_view style = {}, std::string_view icon = {});
    // Only fields take a value. Buttons, toggles and links derive their
    // target and effect entirely from the C++ code that offered them.
    bool action(bool enabled = true, std::string* field = nullptr);
    void disable(bool when);
    void enable();
    bool disabled() const { return locks_ != 0; }
    void open(std::string_view id) { dialog_ = id; }
    bool showing(std::string_view id) const { return dialog_ == id; }
    bool modal() const { return !shown_dialog_.empty(); }
    bool enter_dialog(std::string_view id, std::string_view title, std::string_view caption);
    void leave_dialog();
    void dismiss() { dialog_.clear(); }

private:
    struct Control {
        std::string signature;
        bool enabled;
        bool field;
        std::string dialog;
    };
    struct Request {
        std::size_t index;
        std::string value;
    };
    Json nodes_;
    Json* last_ = nullptr;
    std::vector<bool> disabled_;
    int locks_ = 0;
    std::string dialog_, inside_, shown_dialog_;
    std::vector<Control> controls_, displayed_;
    std::string published_;
    std::optional<Request> request_;
    std::int64_t revision_ = 0;
};

}  // namespace anvil::manager::web
