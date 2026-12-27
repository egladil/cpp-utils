#pragma once

#include <string_view>

namespace sqwrap {

enum class LogLevel {
    Info,
    Warning,
    Error,
    Critical,
};

struct SourceLocation {
    const char* source = nullptr;
    int line = 0;
    const char* function = nullptr;
};

using LogCallback = void (*)(LogLevel level, const SourceLocation& source, std::string_view message);

} // namespace sqwrap
