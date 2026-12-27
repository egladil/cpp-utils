#pragma once

#include <fmt/format.h>

#include "sqwrap/class.h"
#include "sqwrap/table.h"
#include "sqwrap/vm.h"

inline sqwrap::Table sqwrap::Vm::newTable() {
    HSQOBJECT object;
    sq_resetobject(&object);

    sq_newtable(vm);
    sq_getstackobj(vm, -1, &object);

    Table table(self.lock(), std::move(object));

    sq_pop(vm, 1);

    return table;
}

inline sqwrap::Array sqwrap::Vm::newArray(int64_t size) {
    HSQOBJECT object;
    sq_resetobject(&object);

    sq_newarray(vm, size);
    sq_getstackobj(vm, -1, &object);

    Array array(self.lock(), std::move(object));

    sq_pop(vm, 1);

    return array;
}

inline sqwrap::Object sqwrap::Vm::newString(const std::string_view& str) {
    HSQOBJECT object;
    sq_resetobject(&object);

    sq_pushstring(vm, str.data(), str.size());
    sq_getstackobj(vm, -1, &object);

    Object result = object;

    sq_pop(vm, 1);

    return result;
}

template <typename T>
    requires(std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_enum_v<T> || std::is_same_v<T, bool>)
HSQOBJECT sqwrap::Vm::newValue(T value) {
    HSQOBJECT result;

    if constexpr (std::is_integral_v<T> || std::is_enum_v<T>) {
        result._type = OT_INTEGER;
        result._unVal.nInteger = static_cast<int64_t>(value);
    } else if constexpr (std::is_floating_point_v<T>) {
        result._type = OT_FLOAT;
        result._unVal.fFloat = static_cast<float>(value);
    } else if constexpr (std::is_same_v<T, bool>) {
        result._type = OT_BOOL;
        result._unVal.nInteger = value;
    } else {
        result = NullObject;
    }

    return result;
}

template <typename T, typename TBase> std::optional<sqwrap::Class<T, TBase>> sqwrap::Vm::getClass() {
    return ScopedVm::invoke(*this, [&]() -> std::optional<sqwrap::Class<T, TBase>> {
        detail::StackRestore stackRestore;

        const std::type_info& typeInfo = typeid(std::remove_pointer_t<T>);
        fmt::memory_buffer keyBuf = str::formatPrintF("%llx-", typeInfo.hash_code());
        keyBuf.append(std::string_view(typeInfo.name()));
        keyBuf.append(std::string_view("-class"));
        std::string_view key(keyBuf.data(), keyBuf.size());

        HSQOBJECT object;
        sq_resetobject(&object);

        sq_pushregistrytable(vm);
        detail::push(key);

        if (SQ_SUCCEEDED(sq_get(vm, -2))) {
            sq_getstackobj(vm, -1, &object);
            return sqwrap::Class<T, TBase>(self.lock(), std::move(object));
        }

        return {};
    });
}

template <typename T, typename TBase>
std::optional<sqwrap::Class<T, TBase>> sqwrap::Vm::getOrCreateClass(const std::string_view& name) {
    return ScopedVm::invoke(*this, [&]() -> std::optional<sqwrap::Class<T, TBase>> {
        detail::StackRestore stackRestore;

        const std::type_info& typeInfo = typeid(std::remove_pointer_t<T>);
        fmt::memory_buffer keyBuf = str::formatPrintF("%llx-", typeInfo.hash_code());
        keyBuf.append(std::string_view(typeInfo.name()));
        keyBuf.append(std::string_view("-class"));
        std::string_view key(keyBuf.data(), keyBuf.size());

        HSQOBJECT object;
        sq_resetobject(&object);

        sq_pushregistrytable(vm);
        detail::push(key);

        if (SQ_SUCCEEDED(sq_get(vm, -2))) {
            sq_getstackobj(vm, -1, &object);
            return sqwrap::Class<T, TBase>(self.lock(), std::move(object));
        }

        detail::push(key);

        constexpr bool hasBase = !std::is_void_v<TBase>;
        if constexpr (hasBase) {
            std::optional<TBase> baseClazz = getClass<typename TBase::TypeParam, typename TBase::BaseClass>();
            if (!baseClazz.has_value()) {
                return {};
            }

            detail::push(baseClazz->handle());
        }

        sq_newclass(vm, hasBase);
        sq_settypetag(vm, -1, const_cast<void*>(static_cast<const void*>(&typeInfo)));

        if constexpr (!std::is_pointer_v<T>) {
            sq_setclassudsize(vm, -1, sizeof(T));
        }

        sq_getstackobj(vm, -1, &object);

        sq_newslot(vm, -3, false);

        rootTable->set(name, object);

        return sqwrap::Class<T, TBase>(self.lock(), std::move(object));
    });
}
