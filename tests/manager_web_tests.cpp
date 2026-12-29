#include "harness.hpp"
#include "../tools/manager/app/web_view.hpp"

namespace {

using anvil::manager::web::View;

TEST_CASE("Manager only accepts enabled controls on the current page", "[manager_web]") {
    View view;
    auto draw = [&](std::string_view label) {
        view.begin();
        view.disable(true);
        view.disable(false);
        view.add("button", "Disabled");
        CHECK_FALSE(view.action());
        view.enable();
        view.enable();
        view.add("button", label);
        return view.action();
    };
    CHECK_FALSE(draw("Select"));
    CHECK(view.publish());
    CHECK_FALSE(draw("Select"));
    CHECK_FALSE(view.publish());
    CHECK_FALSE(view.accept("[]"));
    CHECK_FALSE(view.accept(R"({"rev":1,"action":0})"));
    CHECK_FALSE(view.accept(R"({"rev":1,"action":-1})"));
    CHECK_FALSE(view.accept(R"({"rev":1,"action":2})"));
    CHECK_FALSE(view.accept(R"({"rev":1,"action":1,"value":"file.zip"})"));
    CHECK_FALSE(view.accept(R"({"rev":0,"action":1})"));
    CHECK(view.accept(R"({"rev":1,"action":1})"));
    CHECK_FALSE(draw("Different target"));
    view.finish_action();
    CHECK_FALSE(draw("Select"));
    CHECK(view.publish());
    CHECK_FALSE(view.accept(R"({"rev":1,"action":1})"));
    CHECK(view.accept(R"({"rev":2,"action":1})"));
    CHECK(draw("Select"));
    CHECK_FALSE(draw("Select"));
    view.finish_action();
}

TEST_CASE("Manager dialogs exclude background actions and keep text as data", "[manager_web]") {
    View view;
    std::string field;
    const std::string title = "A \"title\"\n</script><img src=x> 确认";
    auto draw = [&] {
        view.begin();
        view.add("button", "Background");
        CHECK_FALSE(view.action());
        REQUIRE(view.enter_dialog("question", title, ""));
        view.add("field", "Value");
        const bool edited = view.action(true, &field);
        view.leave_dialog();
        return edited;
    };
    view.open("question");
    CHECK_FALSE(draw());
    CHECK(view.publish());
    std::string error;
    const auto message = anvil::parse_json(view.message(), error);
    REQUIRE(message);
    CHECK((*message)["items"].items().at(1)["label"].as_string() == title);
    CHECK_FALSE(view.accept(R"({"rev":1,"action":0})"));
    CHECK_FALSE(view.accept(R"({"rev":1,"action":1})"));
    CHECK_FALSE(view.accept(R"({"rev":1,"action":1,"value":"bad\u0000path"})"));
    CHECK_FALSE(view.accept(std::string(65537, ' ')));
    CHECK(view.accept(R"({"rev":1,"action":1,"value":"中文"})"));
    CHECK(draw());
    CHECK(field == "中文");
    view.finish_action();
}

}  // namespace
