#pragma once

#include <functional>
#include <type_traits>
#include <utility>

namespace util {

/**
 * @brief Whether an iteration goes on after a callback.
 */
enum class ForEachResult {
    /** @brief Stop the iteration. */
    Break,
    /** @brief Go on to the next element. */
    Continue,
};

/**
 * @brief Invokes a for-each callback and normalises its result to a ForEachResult.
 * @details A void callback gives Continue. A bool gives Continue for true and Break for false. Any other result type
 * must convert to ForEachResult and is passed through. The callback is invoked exactly once, as by std::invoke.
 * @param f The callback
 * @param args Arguments for the callback
 * @return whether the iteration should continue
 */
template <typename F, typename... Args> constexpr ForEachResult forEachInvoke(F&& f, Args&&... args);

template <typename F, typename... Args> constexpr ForEachResult forEachInvoke(F&& f, Args&&... args) {
    using Result = std::invoke_result_t<F, Args...>;
    if constexpr (std::is_void_v<Result>) {
        std::invoke(std::forward<F>(f), std::forward<Args>(args)...);
        return ForEachResult::Continue;
    } else if constexpr (std::is_same_v<std::remove_cvref_t<Result>, bool>) {
        return std::invoke(std::forward<F>(f), std::forward<Args>(args)...) ? ForEachResult::Continue
                                                                            : ForEachResult::Break;
    } else {
        return std::invoke(std::forward<F>(f), std::forward<Args>(args)...);
    }
}

} // namespace util
