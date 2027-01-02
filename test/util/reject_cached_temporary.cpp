#include "cached_lookup.h"

#include <string>

/** @brief The pointer that the lookup returns by reference. */
const char* text = "text";

/**
 * @brief Must not compile: the cached reference would refer to a temporary made from the pointer.
 * @return the cached string
 */
const std::string& rejected() {
    static auto lookup = util::cachedLookup<const std::string&>([]() -> const char*& { return text; });
    return lookup.get();
}
