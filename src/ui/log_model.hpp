#pragma once

#include "core/log_line.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace anvil::ui {

// A line of the log and its level (an AnvilLogLevel, -1 for a line of another shape).
struct LogLine {
    std::string_view text;
    int level = -1;
};

// `text` in lines, each pointing into it: build again whenever `text` changes.
inline std::vector<LogLine> split_log(std::string_view text) {
    std::vector<LogLine> lines;
    while (!text.empty()) {
        const size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        const auto level = log_line_level(line);
        lines.push_back({line, level ? static_cast<int>(*level) : -1});
    }
    return lines;
}

// Which levels the lines are filtered to; none on shows every line.
struct LogFilter {
    bool warnings = false;
    bool errors = false;
    bool shows(int level) const {
        return (!warnings && !errors) || (warnings && level == ANVIL_LOG_WARNING) || (errors && level == ANVIL_LOG_ERROR);
    }
};

}  // namespace anvil::ui
