#pragma once

#include <fmt/format.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

namespace str {

inline fmt::memory_buffer formatVPrintF(const char* format, va_list args) {
    fmt::memory_buffer buf;
    buf.resize(buf.capacity());

    while (true) {
        va_list copy;
        va_copy(copy, args);
        int32_t size = vsnprintf(buf.data(), buf.size(), format, copy);
        va_end(copy);

        if (size < 0) {
            buf.resize(0);
            return buf;
        } else if (size < buf.size()) {
            buf.resize(size);
            return buf;
        }

        buf.resize(size + 1);
    }
}

inline fmt::memory_buffer formatPrintF(const char* format, ...) {
    va_list args;
    va_start(args, format);
    auto result = formatVPrintF(format, args);
    va_end(args);
    return result;
}

} // namespace str
