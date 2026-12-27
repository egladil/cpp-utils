#pragma once

#include "sqwrap/wrappers.h"

namespace sqwrap {

class Closure : public Object {
  public:
    using Object::Object;
    explicit Closure(const Object& object) : Object(object) {}
    explicit Closure(Object&& object) : Object(std::move(object)) {}

    bool isNull() const { return sq_type(handle()) == OT_NULL; }
    bool isClassType() const { return sq_type(handle()) == OT_CLASS; }
    bool isClosure() const { return sq_type(handle()) == OT_CLOSURE; }
    bool isNativeClosure() const { return sq_type(handle()) == OT_NATIVECLOSURE; }
    bool isAnyCallable() const { return isClassType() || isClosure() || isNativeClosure(); }

    template <typename R, typename... T> detail::OptionalOrBool_t<R> invoke(T&&... args) const {
        detail::StackRestore stackRestore;

        detail::push(handle());
        int64_t pushedArgs = detail::push(handle(), std::forward<T>(args)...);

        if (SQ_FAILED(sq_call(ScopedVm::get(), pushedArgs, !std::is_void_v<R>, true))) {
            return detail::OptionalOrBool_t<R>{};
        }

        if constexpr (std::is_void_v<R>) {
            return true;
        } else {
            return detail::TypeHandler<R>::get(-1);
        }
    }
};

namespace detail {

template <> struct TypeHandler<Closure> : public TypeHandlerReferenceConvert<Closure> {
    using value_type = Closure;

    static std::optional<value_type> get(int64_t index) {
        return TypeHandler<Object>::get(index).transform([](Object&& value) { return value_type(std::move(value)); });
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        return TypeHandler<Object>::get(object).transform([](Object&& value) { return value_type(std::move(value)); });
    }

    static void push(const value_type& value) { TypeHandler<Object>::push(value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_NULL:
        case OT_CLASS: return Conversion::Implicit;
        case OT_CLOSURE:
        case OT_NATIVECLOSURE: return Conversion::SameType;
        default: return Conversion::Impossible;
        }
    }
};

} // namespace detail

} // namespace sqwrap
