#pragma once

#include <iterator>
#include <memory>
#include <optional>
#include <string_view>

#include <squirrel.h>

#include "sqwrap/basic_types.h"
#include "sqwrap/config.h"
#include "sqwrap/function.h"
#include "sqwrap/traits.h"
#include "sqwrap/wrappers.h"

namespace sqwrap {

namespace detail {

class SlotObjectIterator {
  public:
    using value_type = std::pair<Object, Object>;
    using difference_type = ptrdiff_t;

  private:
    std::shared_ptr<Vm> vm;
    Object object;
    Object iterator;
    std::pair<Object, Object> pair;

  public:
    SlotObjectIterator(const std::shared_ptr<Vm>& vm, const HSQOBJECT& object);
    ~SlotObjectIterator();

    const value_type& operator*() const { return pair; }
    const value_type* operator->() const { return &pair; }

    template <typename = void> SlotObjectIterator& operator++() {
        advance();
        return *this;
    }

    template <typename = void> SlotObjectIterator operator++(int) {
        SlotObjectIterator old = *this;
        ++*this;
        return old;
    }

    friend bool operator==(const SlotObjectIterator& lhs, const SlotObjectIterator& rhs) {
        if (lhs.iterator == NullObject && rhs.iterator == NullObject) {
            return true;
        }

        return lhs.vm == rhs.vm && lhs.object == rhs.object && lhs.iterator == rhs.iterator;
    }

  private:
    template <typename = void> void advance() {
        ScopedVm::invoke(vm, [&](HSQUIRRELVM vm) {
            sqwrap::detail::StackRestore stackRestore;

            detail::push(object, iterator);

            if (SQ_FAILED(sq_next(vm, -2))) {
                this->iterator = Object();
                this->pair = {};
                return;
            }

            auto value = detail::TypeHandler<HSQOBJECT>::get(-1);
            auto key = detail::TypeHandler<HSQOBJECT>::get(-2);
            auto iterator = detail::TypeHandler<HSQOBJECT>::get(-3);

            if (!value.has_value() || !key.has_value() || !iterator.has_value()) {
                this->iterator = Object();
                this->pair = {};
                return;
            }

            this->iterator = *iterator;
            this->pair = {*key, *value};
        });
    }
};

static_assert(std::input_or_output_iterator<SlotObjectIterator>);

} // namespace detail

class SlotObject {
  public:
    using iterator = detail::SlotObjectIterator;

  protected:
    std::weak_ptr<Vm> vm;
    HSQOBJECT object;

  private:
    void init(Vm& vm);

  public:
    explicit SlotObject(const std::shared_ptr<Vm>& vm) : SlotObject(vm, NullObject) {}
    SlotObject(const std::shared_ptr<Vm>& vm, const HSQOBJECT& object);
    SlotObject(const std::shared_ptr<Vm>& vm, HSQOBJECT&& object);
    SlotObject(const SlotObject& other);
    SlotObject(SlotObject&& other);
    ~SlotObject();

    SlotObject& operator=(const SlotObject& other);
    SlotObject& operator=(SlotObject&& other);

    const HSQOBJECT& handle() const { return object; }
    bool isNull() const { return sq_type(object) == OT_NULL; }
    bool isTable() const { return sq_type(object) == OT_TABLE; }
    bool isArray() const { return sq_type(object) == OT_ARRAY; }
    bool isClassType() const { return sq_type(object) == OT_CLASS; }
    bool isClassInstance() const { return sq_type(object) == OT_INSTANCE; }

    template <typename = void> int64_t size() {
        return ScopedVm::invoke(vm, [&]() {
            detail::push(object);
            SQInteger size = sq_getsize(ScopedVm::get(), -1);
            detail::pop(1);

            return size;
        });
    }

    template <typename = void> detail::SlotObjectIterator begin() { return {vm.lock(), object}; }
    template <typename = void> detail::SlotObjectIterator end() { return {nullptr, NullObject}; }

    operator Object() const { return object; }

    template <typename T, typename TIndex> std::optional<T> get(TIndex&& index) {
        return ScopedVm::invoke(vm, [&]() {
            detail::push(object);
            detail::push(std::forward<TIndex>(index));

            if (SQ_FAILED(sq_get(ScopedVm::get(), -2))) {
                detail::pop(1);
                return std::optional<T>{};
            }

            std::optional<T> value = detail::TypeHandler<T>::get(-1);

            detail::pop(2);

            return value;
        });
    }

    template <typename T, typename TIndex> bool set(TIndex&& index, T&& value) {
        return ScopedVm::invoke(vm, [&]() {
            detail::push(object);
            detail::push(std::forward<TIndex>(index));
            detail::push(std::forward<T>(value));

            SQInteger result = isArray() ? sq_set(ScopedVm::get(), -3) : sq_newslot(ScopedVm::get(), -3, SQFalse);

            detail::pop(1);

            return SQ_SUCCEEDED(result);
        });
    }

    template <typename TIndex> bool erase(TIndex&& index) {
        return ScopedVm::invoke(vm, [&]() {
            detail::push(object);
            detail::push(std::forward<TIndex>(index));

            SQInteger result = sq_deleteslot(ScopedVm::get(), -2, SQFalse);

            detail::pop(1);

            return SQ_SUCCEEDED(result);
        });
    }

    template <typename R, typename... T, typename TIndex>
    detail::OptionalOrBool_t<R> invoke(TIndex&& index, T&&... args) {
        SQWRAP_ZONE_SCOPED;

        return ScopedVm::invoke(vm, [&]() {
            detail::StackRestore stackRestore;

            detail::push(object);
            detail::push(std::forward<TIndex>(index));

            if (SQ_FAILED(sq_get(ScopedVm::get(), -2))) {
                return detail::OptionalOrBool_t<R>{};
            }

            detail::remove(-2);

            int64_t pushedArgs = detail::push(object, std::forward<T>(args)...);

            if (SQ_FAILED(sq_call(ScopedVm::get(), pushedArgs, !std::is_void_v<R>, true))) {
                return detail::OptionalOrBool_t<R>{};
            }

            if constexpr (std::is_void_v<R>) {
                return true;
            } else {
                return detail::TypeHandler<R>::get(-1);
            }
        });
    }

    template <typename F>
    bool registerRawFunction(const std::string_view& name, F&& ops, StaticMember staticMember = StaticMember::No) {
        return ScopedVm::invoke(
            vm, [&]() { return detail::registerRawFunction(object, name, std::forward<F>(ops), staticMember); });
    }

    template <typename... F> bool registerFunction(const std::string_view& name, F&&... ops) {
        return ScopedVm::invoke(vm, [&]() { return detail::registerFunction(object, name, std::forward<F>(ops)...); });
    }

    template <typename... F> bool registerMemberFunction(const std::string_view& name, F&&... ops) {
        return ScopedVm::invoke(
            vm, [&]() { return detail::registerMemberFunction(object, name, std::forward<F>(ops)...); });
    }
};

} // namespace sqwrap
