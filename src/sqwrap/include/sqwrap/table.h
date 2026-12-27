#pragma once

#include "sqwrap/slot_object.h"

namespace sqwrap {

class Table final : public SlotObject {
  public:
    using SlotObject::SlotObject;

    explicit Table(const SlotObject& other) : SlotObject(other) {}
    explicit Table(SlotObject&& other) : SlotObject(std::move(other)) {}
};

class Array final : public SlotObject {
  public:
    using SlotObject::SlotObject;

    explicit Array(const SlotObject& other) : SlotObject(other) {}
    explicit Array(SlotObject&& other) : SlotObject(std::move(other)) {}
};

namespace detail {

template <typename T, SQObjectType ObjectType> struct TableOrArrayHandlerBase : TypeHandlerReferenceConvert<T> {
    using value_type = T;

    static std::optional<value_type> get(int64_t index) {
        if (conversion(ScopedVm::get(), index) == Conversion::Impossible) {
            return {};
        }

        return TypeHandler<SlotObject>::get(index).transform([](SlotObject&& value) { return T(std::move(value)); });
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) != ObjectType && sq_type(object) != OT_NULL) {
            return {};
        }

        return TypeHandler<SlotObject>::get(object).transform([](SlotObject&& value) { return T(std::move(value)); });
    }

    static void push(const value_type& value) { TypeHandler<SlotObject>::push(value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case ObjectType: return Conversion::SameType;
        case OT_NULL: return Conversion::Implicit;
        default: return Conversion::Impossible;
        }
    }
};

template <> struct TypeHandler<Table> : TableOrArrayHandlerBase<Table, OT_TABLE> {};
template <> struct TypeHandler<Array> : TableOrArrayHandlerBase<Array, OT_ARRAY> {};

} // namespace detail

} // namespace sqwrap
