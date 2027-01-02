#pragma once

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace str {

/**
 * @brief Keeps copies of strings alive until cleared, for handing out views to temporaries.
 * @details Short strings are packed into an internal buffer of StackStorage characters, then into pages of PageSize
 * characters. Strings that do not fit are kept one allocation each. Every returned view is followed by a null
 * character and stays valid until clear() or destruction, however many strings are stored later.
 * @attention Neither copyable nor movable, since the views point into the object.
 * @attention Not thread safe.
 */
template <std::size_t StackStorage = 512, std::size_t PageSize = 1024> class TempStringStore {
  public:
    static_assert(PageSize > sizeof(std::string), "PageSize must hold a short string and its terminator");

    /**
     * @brief Creates an empty store.
     */
    TempStringStore() : storageStart(stackStore.data()), storageEnd(stackStore.data() + stackStore.size()) {}

    TempStringStore(const TempStringStore&) = delete;
    TempStringStore& operator=(const TempStringStore&) = delete;

    /**
     * @brief Releases all stored strings.
     */
    ~TempStringStore() = default;

    /**
     * @brief Invalidates all views and frees the pages and the separately kept strings.
     */
    void clear() {
        storageStart = stackStore.data();
        storageEnd = stackStore.data() + stackStore.size();
        pages.clear();
        largeStore.clear();
    }

    /**
     * @brief Stores a copy of a string.
     * @param str The characters, which may contain nulls
     * @return a null-terminated view of the copy
     */
    std::string_view store(std::string_view str) {
        return packable(str.size()) ? pack(str) : std::string_view(largeStore.emplace_back(str));
    }

    /**
     * @brief Stores a null-terminated string.
     * @param str The string, not null
     * @return a null-terminated view of the copy
     */
    std::string_view store(const char* str) { return store(std::string_view(str)); }

    /**
     * @brief Stores a temporary string, taking over its buffer when it is too long to pack.
     * @param str The string to store
     * @return a null-terminated view of the stored characters
     */
    std::string_view store(std::string&& str) {
        return packable(str.size()) ? pack(str) : std::string_view(largeStore.emplace_back(std::move(str)));
    }

    /**
     * @brief Stores the view of a class that converts to both std::string_view and const char*.
     * @param str The object
     * @return a null-terminated view of the copy
     */
    template <typename T>
        requires std::is_class_v<std::remove_cvref_t<T>> && std::convertible_to<T&&, std::string_view> &&
                 std::convertible_to<T&&, const char*>
    std::string_view store(T&& str) {
        const std::string_view view = std::forward<T>(str);
        return store(view);
    }

  private:
    using PageArray = std::array<char, PageSize>;

    std::array<char, StackStorage> stackStore{};
    char* storageStart;
    char* storageEnd;
    std::vector<std::unique_ptr<PageArray>> pages;
    std::vector<std::string> largeStore;

    /**
     * @brief Checks whether a string is packed rather than kept in an allocation of its own.
     * @details True if it fits with its terminator in the current block, or is shorter than sizeof(std::string).
     * @param length Length without terminator
     * @return true if it is to be packed
     */
    bool packable(std::size_t length) const noexcept {
        const auto capacity = static_cast<std::size_t>(storageEnd - storageStart);
        return length < capacity || length < sizeof(std::string);
    }

    /**
     * @brief Copies a string and a terminator into the current block.
     * @details Starts a new page if they do not fit.
     * @param str The characters
     * @return a view of the copy
     * @attention Only for a str whose length is packable.
     */
    std::string_view pack(std::string_view str) {
        if (str.size() >= static_cast<std::size_t>(storageEnd - storageStart)) {
            PageArray& page = *pages.emplace_back(std::make_unique<PageArray>());
            storageStart = page.data();
            storageEnd = page.data() + page.size();
        }
        char* const target = storageStart;
        std::copy_n(str.data(), str.size(), target);
        target[str.size()] = '\0';
        storageStart += str.size() + 1;
        return {target, str.size()};
    }
};

} // namespace str
