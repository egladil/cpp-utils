#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

namespace util {

/**
 * @brief Calls a lookup function on first use and remembers the result.
 * @details With a reference type T the address of the referred object is cached and the lookup must return an lvalue
 * reference. Otherwise the value is stored in this object. A lookup that throws caches nothing and is retried.
 * The lookup of a non-reference T may also return std::optional<T>; for an empty one get() throws
 * std::bad_optional_access and the next call looks up again.
 * @attention Not thread safe.
 * @attention With a reference type T, nothing keeps the referred object alive.
 */
template <typename T, typename F> class CachedLookup {
  public:
    using LookupFunction = std::decay_t<F>;

    /**
     * @brief Stores the lookup function without calling it.
     * @param lookup Called without arguments
     */
    CachedLookup(F lookup) : lookup(std::forward<F>(lookup)) {}

    /**
     * @brief Returns the value, looking it up on the first call.
     * @return the cached value
     */
    std::remove_reference_t<T>& get() {
        if (!value) {
            if constexpr (std::is_reference_v<T>) {
                static_assert(std::is_lvalue_reference_v<std::invoke_result_t<LookupFunction&>>,
                              "The lookup of a reference type must return an lvalue reference");
                static_assert(
                    std::is_convertible_v<
                        std::add_pointer_t<std::remove_reference_t<std::invoke_result_t<LookupFunction&>>>, ValueStore>,
                    "The lookup result cannot be referred to as the reference type without a temporary");
                value = std::addressof(std::invoke(lookup));
            } else if constexpr (std::is_assignable_v<ValueStore&, std::invoke_result_t<LookupFunction&>>) {
                value = std::invoke(lookup);
            } else {
                value.emplace(std::invoke(lookup));
            }
        }
        if constexpr (std::is_reference_v<T>) {
            return *value;
        } else {
            return value.value();
        }
    }

    /**
     * @brief Same as get().
     * @return the cached value
     */
    operator std::remove_reference_t<T>&() { return get(); }

    /**
     * @brief Accesses members of the value, looking it up if needed.
     * @return pointer to the cached value
     */
    std::remove_reference_t<T>* operator->() { return std::addressof(get()); }

  private:
    /** @brief A pointer for a reference type T, otherwise an optional value. */
    using ValueStore =
        std::conditional_t<std::is_reference_v<T>, std::add_pointer_t<std::remove_reference_t<T>>, std::optional<T>>;

    LookupFunction lookup;
    ValueStore value = {};
};

/**
 * @brief Creates a CachedLookup, deducing the function type.
 * @param lookup Called without arguments on first use
 * @return the cached lookup
 */
template <typename T, typename F> auto cachedLookup(F lookup) -> CachedLookup<T, F>;

template <typename T, typename F> auto cachedLookup(F lookup) -> CachedLookup<T, F> {
    return CachedLookup<T, F>(std::forward<F>(lookup));
}

} // namespace util
