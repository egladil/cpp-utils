#pragma once

namespace util {

/**
 * @brief Calls clear() on a container when destroyed.
 * @details The container is left as it is until then. Neither copyable nor movable.
 */
template <typename T> class ScopedClear {
  public:
    /**
     * @brief Remembers the container to clear.
     * @param container The container, which must outlive this object
     */
    [[nodiscard]] explicit ScopedClear(T& container) noexcept : container(container) {}

    ScopedClear(const ScopedClear&) = delete;
    ScopedClear& operator=(const ScopedClear&) = delete;

    /**
     * @brief Clears the container.
     * @attention A throwing clear() terminates the program.
     */
    ~ScopedClear() { container.clear(); }

  private:
    T& container;
};

} // namespace util
