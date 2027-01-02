#pragma once

#include <utility>

namespace util {

/**
 * @brief Assigns a variable a new value and restores the old one when destroyed.
 * @details The old value is moved out of the variable and moved back on destruction. If assigning the new value throws,
 * the constructor moves the old value back and rethrows. Neither copyable nor movable.
 * @attention The variable is moved from before the new value is assigned, so the new value must not refer to it.
 * @attention A throwing move assignment in the destructor terminates the program.
 */
template <typename T> class ScopedRestore {
  public:
    /**
     * @brief Saves the variable and assigns the new value.
     * @param variable The variable, which must outlive this object
     * @param value The value to assign
     */
    template <typename T2>
    [[nodiscard]] ScopedRestore(T& variable, T2&& value) : variable(variable), original(std::move(variable)) {
        try {
            variable = std::forward<T2>(value);
        } catch (...) {
            variable = std::move(original);
            throw;
        }
    }

    ScopedRestore(const ScopedRestore&) = delete;
    ScopedRestore& operator=(const ScopedRestore&) = delete;

    /**
     * @brief Restores the saved value.
     */
    ~ScopedRestore() { variable = std::move(original); }

  private:
    T& variable;
    T original;
};

} // namespace util
