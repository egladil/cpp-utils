#pragma once

#include <chrono>
#include <tuple>
#include <type_traits>

namespace util {

/**
 * @brief Measures time since construction and is reachable through get() while alive.
 * @details Each thread has one stack of timers per T. The newest timer is current; destroying it makes the previous one
 * current again. `data` holds a T for the code that finds the timer.
 * @attention Timers must be destroyed in reverse order of construction, on the thread that created them.
 */
template <typename T = void> class ScopedTimer final {
  public:
    using Clock = std::chrono::steady_clock;

    /** @brief Payload of the timer, value-initialised; an empty tuple if T is void. */
    std::conditional_t<std::is_void_v<T>, std::tuple<>, T> data = {};

    /**
     * @brief Starts timing and becomes the current timer of this thread.
     */
    [[nodiscard]] ScopedTimer() : start(Clock::now()), old(current) { current = this; }

    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

    /**
     * @brief Makes the previous timer current again.
     */
    ~ScopedTimer() { current = old; }

    /**
     * @brief The current timer of the calling thread.
     * @return the timer, or nullptr if there is none
     */
    static ScopedTimer* get() { return current; }

    /**
     * @brief When the timer was created.
     * @return the start time
     */
    const Clock::time_point& getStart() const { return start; }

    /**
     * @brief Time elapsed since construction.
     * @return the duration
     */
    Clock::duration getRunTime() const { return Clock::now() - start; }

  private:
    static inline thread_local ScopedTimer* current = nullptr;

    Clock::time_point start;
    ScopedTimer* old;
};

} // namespace util
