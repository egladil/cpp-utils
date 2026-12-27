#pragma once

#include "sqwrap/traits.h"
#include "sqwrap/vm.h"
#include "sqwrap/wrappers.h"

template <typename T> std::optional<T> sqwrap::Object::value() const {
    return detail::TypeHandler<T>::get(object);
}

inline std::string sqwrap::toString(const HSQOBJECT& v) {
    auto vm = ScopedVm::get();
    assert(vm != nullptr);
    if (vm == nullptr) {
        return {};
    }

    detail::StackRestore stackRestore;

    detail::push(v);

    if (SQ_FAILED(sq_tostring(vm, -1))) {
        return {};
    }

    auto str = detail::TypeHandler<std::string>::get(-1);
    if (!str.has_value()) {
        return {};
    }

    return std::move(*str);
}

inline std::optional<sqwrap::SlotObject> sqwrap::detail::TypeHandler<sqwrap::SlotObject>::get(int64_t index) {
    std::optional<HSQOBJECT> object = TypeHandler<HSQOBJECT>::get(index);
    if (!object.has_value()) {
        return {};
    }

    return get(*object);
}

inline std::optional<sqwrap::SlotObject> sqwrap::detail::TypeHandler<sqwrap::SlotObject>::get(const HSQOBJECT& object) {
    switch (sq_type(object)) {
    case OT_NULL:
    case OT_ARRAY:
    case OT_CLASS:
    case OT_INSTANCE:
    case OT_TABLE: break;
    default: return {};
    }

    HSQUIRRELVM vm = ScopedVm::get();
    return {Table(Vm::get(vm), object)};
}

inline void sqwrap::detail::TypeHandler<sqwrap::SlotObject>::push(const sqwrap::SlotObject& value) {
    TypeHandler<HSQOBJECT>::push(value.handle());
}

template <typename F> auto sqwrap::ScopedVm::invoke(Vm& vm, F&& op) {
    ScopedVm scopedVm = vm.useInScope();
    detail::DeadlockTimer deadlockTimer;

    if constexpr (detail::is_vm_arg_callable_v<F>) {
        return std::invoke(std::forward<F>(op), ScopedVm::get());
    } else {
        return std::invoke(std::forward<F>(op));
    }
}

template <typename F> auto sqwrap::ScopedVm::invoke(const std::shared_ptr<Vm>& vm, F&& op) {
    return invoke(*vm.get(), std::forward<F>(op));
}

template <typename F> auto sqwrap::ScopedVm::invoke(const std::weak_ptr<Vm>& vm, F&& op) {
    std::shared_ptr<Vm> ptr = vm.lock();
    if (ptr != nullptr) {
        return invoke(ptr, std::forward<F>(op));
    } else {
        if constexpr (detail::is_vm_arg_callable_v<F>) {
            using TRet = decltype(std::invoke(std::forward<F>(op), std::declval<HSQUIRRELVM>()));
            if constexpr (!std::is_void_v<TRet>) {
                return TRet{};
            }
        } else {
            using TRet = decltype(std::invoke(std::forward<F>(op)));
            if constexpr (!std::is_void_v<TRet>) {
                return TRet{};
            }
        }
    }
}
