#pragma once

#include <cstddef>
#include <stddef.h>
#include <type_traits>

typedef struct SQVM* HSQUIRRELVM;

namespace sqwrap {

class Vm;
class SlotObject;
class Table;
template <typename T, typename TBase> class Class;

enum class StaticMember {
    No,
    Yes,
};

class UserPointer final {
  public:
    using value_type = void*;

  private:
    value_type ptr = nullptr;

  public:
    constexpr UserPointer() = default;
    explicit constexpr UserPointer(value_type ptr) : ptr(ptr) {}

    constexpr value_type& value() & { return ptr; }
    constexpr const value_type& value() const& { return ptr; }
    constexpr value_type&& value() && { return std::move(ptr); }
    constexpr const value_type&& value() const&& { return std::move(ptr); }

    constexpr operator value_type() const { return ptr; }

    friend bool operator==(const UserPointer& lhs, std::nullptr_t) { return lhs.ptr == nullptr; };
    friend bool operator!=(const UserPointer& lhs, std::nullptr_t) { return lhs.ptr != nullptr; };
    friend bool operator==(std::nullptr_t, const UserPointer& rhs) { return nullptr != rhs.ptr; };
    friend bool operator!=(std::nullptr_t, const UserPointer& rhs) { return nullptr != rhs.ptr; };
};

} // namespace sqwrap
