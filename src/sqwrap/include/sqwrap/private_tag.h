#pragma once

namespace sqwrap {
namespace detail {

template <typename T> struct PrivateTag {
  private:
    friend T;
    PrivateTag() = default;
};

} // namespace detail
} // namespace sqwrap
