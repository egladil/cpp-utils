#pragma once

#include <fmt/format.h>
#include <string_view>

namespace str {

class NullTerminatedString {
  private:
    std::string_view view;
    fmt::memory_buffer buf;

  private:
    void init() {
        const char* end = view.data() + view.size();
        if (*end == '\0') {
            return;
        }

        copy();
    }

    void copy() {
        constexpr const char term = '\0';
        const size_t oldSize = view.size();

        buf.reserve(oldSize + sizeof(term));
        buf.append(view);
        buf.append(&term, &term + sizeof(term));

        view = std::string_view(buf.data(), oldSize);
    }

  public:
    constexpr NullTerminatedString() : view("") {}

    NullTerminatedString(const NullTerminatedString& o) : view(o.view) {
        if (o.view.data() == o.buf.data()) {
            copy();
        }
    }

    NullTerminatedString(NullTerminatedString&& o) {
        if (o.view.data() == o.buf.data()) {
            buf = std::move(o.buf);
            view = std::string_view(buf.data(), o.view.size());
        } else {
            view = std::move(o.view);
        }

        o.view = {};
    }

    explicit NullTerminatedString(const std::string_view& view) : view(view) { init(); }
    explicit NullTerminatedString(std::string_view&& view) : view(std::move(view)) { init(); }

    const std::string_view& get() const { return view; }
    const char* c_str() const { return view.data(); }
    const size_t size() const { return view.size(); }
};

} // namespace str
