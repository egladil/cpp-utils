#pragma once

#include <chrono>
#include <tuple>
#include <type_traits>

namespace sqwrap {
namespace detail {

template <typename T = void> class ScopedTimer final {
  public:
    using Clock = std::chrono::steady_clock;

  private:
    static inline thread_local ScopedTimer* current = nullptr;

    Clock::time_point start;
    ScopedTimer* old;

  public:
    std::conditional_t<std::is_void_v<T>, std::tuple<>, T> data = {};

  public:
    ScopedTimer() : start(Clock::now()), old(current) { current = this; }
    ~ScopedTimer() { current = old; }

    static ScopedTimer* get() { return current; }

    const Clock::time_point& getStart() const { return start; }
    Clock::duration getRunTime() const { return Clock::now() - start; }
};

} // namespace detail
} // namespace sqwrap
