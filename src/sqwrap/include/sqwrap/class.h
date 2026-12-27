#pragma once

#include <optional>
#include <squirrel.h>

#include "sqwrap/basic_types.h"
#include "sqwrap/slot_object.h"

namespace sqwrap {

template <typename T> std::optional<T*> getClassInstance(const HSQOBJECT& object) {
    detail::StackRestore stackRestore;

    HSQUIRRELVM vm = ScopedVm::get();

    detail::push(object);

    SQUserPointer instance = nullptr;
    if (SQ_FAILED(sq_getinstanceup(vm, -1, &instance, nullptr, false))) {
        return {};
    }

    SQUserPointer typeTag = nullptr;
    if (SQ_FAILED(sq_gettypetag(vm, -1, &typeTag))) {
        return {};
    }

    const std::type_info& typeInfo = *static_cast<std::type_info*>(typeTag);

    if (typeInfo != typeid(T)) {
        return {};
    }

    return static_cast<T*>(instance);
}

template <typename T, typename TBase = void> class Class : public SlotObject {
  public:
    using TypeParam = T;
    using Type = std::remove_pointer_t<T>;
    using BaseClass = TBase;

  public:
    template <typename... TArgs> Class(TArgs&&... args) : SlotObject(std::forward<TArgs>(args)...) {
#ifndef NDEBUG
        ScopedVm::invoke(vm, [&](HSQUIRRELVM vm) {
            void* typeTag = nullptr;
            detail::push(handle());
            sq_gettypetag(vm, -1, &typeTag);
            detail::pop(1);
            assert(*static_cast<std::type_info*>(typeTag) == typeid(Type));
        });
#endif
    }

    template <typename... F, typename T2 = T>
        requires(!std::is_pointer_v<T2>)
    bool registerConstructor(F&&... op) {
        return ScopedVm::invoke(vm, [&]() { return detail::registerConstructor(object, std::forward<F>(op)...); });
    }

    template <typename T2 = T>
        requires(std::is_pointer_v<T2>)
    bool registerConstructor() {
        return ScopedVm::invoke(vm,
                                [&]() { return detail::registerConstructor(object, &Class::userPointerConstructor); });
    }

    static void userPointerConstructor(const HSQOBJECT& object, UserPointer userPointer) {
        detail::StackRestore stackRestore;

        detail::push(object);
        if (SQ_FAILED(sq_setinstanceup(ScopedVm::get(), -1, userPointer))) {
            sq_throwerror(ScopedVm::get(), "Failed to set userpointer");
        }
    }

    template <typename T2 = T>
        requires(std::is_pointer_v<T2>)
    static void defaultCloned([[maybe_unused]] T self, T original) {
        detail::StackRestore stackRestore;

        if (SQ_FAILED(sq_setinstanceup(ScopedVm::get(), 1, original))) {
            sq_throwerror(ScopedVm::get(), "Failed to set userpointer");
        }
    }

    template <typename T2 = T>
        requires(!std::is_pointer_v<T2> && std::is_copy_constructible_v<T2>)
    static void defaultCloned(T* self, const T& original) {
        new (self) T(original);

        detail::setupDestructor<T>(ScopedVm::get(), 1);
    }

    template <typename T2 = T>
        requires(std::is_pointer_v<T2> || std::is_copy_constructible_v<T2>)
    bool registerDefaultCloned() {
        return registerMemberFunction("_cloned", &defaultCloned<>);
    }
};

template <typename T, typename = void> struct is_registered_class : std::false_type {};
template <typename T> struct is_registered_class<T, std::void_t<typename T::SqwrapClass>> : std::true_type {};
template <typename T> static constexpr bool is_registered_class_v = is_registered_class<T>::value;

namespace detail {

template <typename T> struct ClassTypeHandler {
  public:
    using decayed_type = decay_pointer_t<T>;
    using value_type = decayed_type*;

  protected:
    static bool isSameTypeTag(HSQUIRRELVM vm, int64_t index) {
        SQUserPointer typeTag = nullptr;
        if (SQ_FAILED(sq_gettypetag(vm, index, &typeTag))) {
            return false;
        }

        const std::type_info& typeInfo = *static_cast<std::type_info*>(typeTag);
        if (typeInfo != typeid(decayed_type)) {
            return false;
        }

        return true;
    }

    static std::optional<SQUserPointer> getUserPointer(HSQUIRRELVM vm, int64_t index) {
        if (!isSameTypeTag(vm, index)) {
            return {};
        }

        SQUserPointer value = nullptr;
        if (SQ_FAILED(sq_getuserpointer(vm, index, &value))) {
            return {};
        }

        return {value};
    }

    static std::optional<SQUserPointer> getInstanceUserPointer(HSQUIRRELVM vm, int64_t index) {
        constexpr std::type_info* thisType = const_cast<std::type_info*>(&typeid(decayed_type));

        SQUserPointer value = nullptr;
        if (SQ_FAILED(sq_getinstanceup(vm, index, &value, thisType, false))) {
            return {};
        }

        return {value};
    }

  public:
    static std::optional<value_type> get(int64_t index) {
        HSQUIRRELVM vm = ScopedVm::get();
        std::optional<SQUserPointer> value;

        switch (sq_gettype(vm, index)) {
        case OT_NULL: value = nullptr; break;
        case OT_USERPOINTER: value = getUserPointer(vm, index); break;
        case OT_INSTANCE: value = getInstanceUserPointer(vm, index); break;
        default: return {};
        }

        return value.transform([](SQUserPointer value) { return static_cast<value_type>(value); });
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        StackRestore stackRestore;
        sq_pushobject(ScopedVm::get(), object);
        return get(-1);
    }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_NULL: return std::is_pointer_v<T> ? Conversion::Implicit : Conversion::Impossible;
        case OT_USERPOINTER: return isSameTypeTag(vm, idx) ? Conversion::SameType : Conversion::Impossible;
        case OT_INSTANCE: {
            if (isSameTypeTag(vm, idx)) {
                return Conversion::SameType;
            }

            return getInstanceUserPointer(vm, idx).has_value() ? Conversion::Implicit : Conversion::Impossible;
        }
        default: return Conversion::Impossible;
        }
    }
};

template <typename T>
    requires(is_registered_class_v<decay_pointer_t<T>> && std::is_pointer_v<T>)
struct TypeHandler<T> : ClassTypeHandler<T> {
    using value_type = typename ClassTypeHandler<T>::value_type;

    static constexpr value_type convert(value_type value) { return value; }
};

template <typename T>
    requires(is_registered_class_v<std::decay_t<T>> && !std::is_pointer_v<T>)
struct TypeHandler<T> : ClassTypeHandler<T> {
    using decayed_type = std::decay_t<T>;
    using value_type = typename ClassTypeHandler<T>::value_type;

    static constexpr decayed_type& convert(value_type value) { return *value; }
};

} // namespace detail
} // namespace sqwrap
