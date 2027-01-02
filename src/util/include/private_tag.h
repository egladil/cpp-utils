#pragma once

namespace util {

/**
 * @brief A token that only T can create, for constructors that only T may call.
 * @details Lets a public constructor, as needed by std::make_shared, be callable by T alone.
 * @attention Anyone can copy a tag that T has handed out.
 */
template <typename T> struct PrivateTag {
  private:
    friend T;

    /**
     * @brief Creates the tag.
     */
    PrivateTag() = default;
};

} // namespace util
