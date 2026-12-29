#include "web_view.hpp"

#include <cassert>

namespace anvil::manager::web {

void View::begin() {
    nodes_ = Json::array();
    last_ = nullptr;
    disabled_.clear();
    locks_ = 0;
    inside_.clear();
    controls_.clear();
}

Json& View::add(std::string_view kind, std::string_view label, std::string_view detail,
                std::string_view style, std::string_view icon) {
    Json& node = nodes_.push(Json::object());
    node.set("kind", std::string(kind));
    if (!label.empty()) node.set("label", std::string(label));
    if (!detail.empty()) node.set("detail", std::string(detail));
    if (!style.empty()) node.set("style", std::string(style));
    if (!icon.empty()) node.set("icon", std::string(icon));
    last_ = &node;
    return node;
}

bool View::action(bool enabled, std::string* field) {
    assert(last_);
    const std::size_t index = controls_.size();
    enabled = enabled && !disabled();
    last_->set("action", index);
    if (!enabled) last_->set("disabled", true);
    controls_.push_back({write_json(*last_), enabled, field != nullptr, inside_});
    last_ = nullptr;
    if (!request_ || request_->index != index || !enabled) return false;
    const auto& offered = displayed_[index];
    if (offered.signature != controls_.back().signature || offered.field != (field != nullptr) ||
        inside_ != offered.dialog || inside_ != dialog_) return false;
    if (field) *field = std::move(request_->value);
    request_.reset();
    return true;
}

void View::disable(bool when) {
    disabled_.push_back(when);
    if (when) ++locks_;
}

void View::enable() {
    assert(!disabled_.empty());
    if (disabled_.back()) --locks_;
    disabled_.pop_back();
}

bool View::enter_dialog(std::string_view id, std::string_view title, std::string_view caption) {
    if (!showing(id)) return false;
    inside_ = id;
    add("dialog", title, caption).set("id", inside_);
    return true;
}

void View::leave_dialog() {
    add("end");
    inside_.clear();
}

bool View::publish() {
    assert(disabled_.empty() && inside_.empty());
    std::string body = write_json(nodes_);
    if (body == published_ && shown_dialog_ == dialog_) return false;
    published_ = std::move(body);
    shown_dialog_ = dialog_;
    displayed_ = std::move(controls_);
    ++revision_;
    return true;
}

std::string View::message() const {
    return "{\"rev\":" + std::to_string(revision_) + ",\"items\":" + published_ + "}";
}

bool View::accept(std::string_view request) {
    if (request_ || request.size() > 65536 || published_.empty()) return false;
    std::string error;
    const auto event = parse_json(request, error);
    if (!event || !event->is_object()) return false;
    const Json& rev = (*event)["rev"];
    const Json& id = (*event)["action"];
    const Json& value = (*event)["value"];
    if (!rev.is_integer() || rev.as_integer() != revision_ || !id.is_integer() || id.as_integer() < 0) return false;
    const auto index = static_cast<std::size_t>(id.as_integer());
    if (index >= displayed_.size()) return false;
    const Control& item = displayed_[index];
    if (!item.enabled || item.dialog != shown_dialog_ || item.field != value.is_string()) return false;
    if (!item.field && !value.is_null()) return false;
    if (value.as_string().find('\0') != std::string::npos) return false;
    request_ = Request{index, value.as_string()};
    return true;
}

void View::finish_action() {
    request_.reset();
    // Even a button which leaves the page unchanged is a one-shot action.
    published_.clear();
}

}  // namespace anvil::manager::web
