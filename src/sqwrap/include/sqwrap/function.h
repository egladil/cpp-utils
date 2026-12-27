#pragma once

#include <squirrel.h>

#include "sqwrap/basic_types.h"
#include "sqwrap/traits.h"
#include "sqwrap/wrappers.h"

namespace sqwrap {

namespace detail {

enum class MemberFunction {
    No,
    Yes,
    Constructor,
};

template <typename T> struct TupleTag {};

constexpr std::optional<std::tuple<>> getTuple([[maybe_unused]] int64_t index, TupleTag<std::tuple<>>) {
    return std::tuple<>();
}

#ifndef __clang__
template <typename T> std::optional<std::tuple<T>> getTuple(int64_t index, TupleTag<std::tuple<T>>) {
    std::optional<T> value = TypeHandler<T>::get(index);
    if (!value.has_value()) {
        return {};
    }

    return std::make_tuple(*value);
}
#endif

template <typename T, typename... TArgs>
std::optional<std::tuple<T, TArgs...>> getTuple(int64_t index, TupleTag<std::tuple<T, TArgs...>>) {
    constexpr int64_t extraArgsCount = sizeof...(TArgs);

    std::optional<T> value = TypeHandler<T>::get(index);
    if (!value.has_value()) {
        return {};
    }

    auto args = getTuple(index + 1, TupleTag<std::tuple<TArgs...>>());
    if (!args.has_value()) {
        return {};
    }

    return std::tuple_cat(std::make_tuple(*value), *args);
}

template <typename... T> void typeNames(fmt::memory_buffer& buf, sqwrap::detail::TupleTag<std::tuple<T...>>) {
    bool first = true;
    (
        [&]() {
            if (!first) {
                buf.append(std::string_view(", "));
            }
            first = false;

            std::string_view typeName = getTypeName(typeid(T));
            buf.append(typeName);
        }(),
        ...);
}

template <typename... TArgStorage, typename... TArgFunction>
decltype(auto) convertArguments(std::tuple<TArgStorage...>&& Storage, TupleTag<std::tuple<TArgFunction...>>);
template <typename... TArgStorage, typename... TArgFunction>
decltype(auto) convertArguments(std::tuple<TArgStorage...>& Storage, TupleTag<std::tuple<TArgFunction...>>);
template <typename... TArgStorage, typename... TArgFunction>
decltype(auto) convertArguments(const std::tuple<TArgStorage...>& Storage, TupleTag<std::tuple<TArgFunction...>>);

template <typename Traits, MemberFunction memberFunction> struct arg_tuple;
template <typename Traits> struct arg_tuple<Traits, MemberFunction::No> {
    using type = typename Traits::arg_tuple;
};
template <typename Traits> struct arg_tuple<Traits, MemberFunction::Yes> {
    using type = sub_tuple_t<typename Traits::arg_tuple, 1, std::tuple_size_v<typename Traits::arg_tuple>>;
};
template <typename Traits> struct arg_tuple<Traits, MemberFunction::Constructor> {
    using type = typename arg_tuple<Traits, MemberFunction::Yes>::type;
};
template <typename Traits, MemberFunction memberFunction>
using arg_tuple_t = typename arg_tuple<Traits, memberFunction>::type;

template <typename Traits> SQInteger rawFunctionWrapperPointer(HSQUIRRELVM vm);
template <typename Traits> SQInteger rawFunctionWrapperData(HSQUIRRELVM vm);
template <typename Traits, typename F, typename TArgTuple> SQInteger functionWrapperInvoke(F&& op, TArgTuple&& args);
template <typename T, typename Traits, typename F, typename TArgTuple>
SQInteger memberFunctionWrapperInvokeCustomThis(HSQUIRRELVM vm, F&& function, TArgTuple&& args);
template <typename Traits, typename F, typename TArgTuple>
SQInteger memberFunctionWrapperInvoke(HSQUIRRELVM vm, F&& function, TArgTuple&& args);
template <typename Traits, typename F, typename TArgTuple>
SQInteger constructorWrapperInvoke(HSQUIRRELVM vm, F&& function, TArgTuple&& args);

template <typename Traits, MemberFunction memberFunction, typename F, typename TArgTuple>
SQInteger functionWrapperSelectInvoke(HSQUIRRELVM vm, F&& function, TArgTuple&& args);

template <typename Traits, MemberFunction memberFunction, typename F>
SQInteger functionWrapperGetArguments(HSQUIRRELVM vm, F&& function, int64_t argumentCount = -1);

template <typename Traits, MemberFunction memberFunction> SQInteger functionWrapperPointer(HSQUIRRELVM vm);
template <typename Traits, MemberFunction memberFunction> SQInteger functionWrapperData(HSQUIRRELVM vm);

template <size_t OverloadIterator, sqwrap::detail::MemberFunction memberFunction, typename... FOps>
void noMatchingOverloadError(HSQUIRRELVM vm, int64_t argumentCount, fmt::memory_buffer& buf);

template <sqwrap::detail::MemberFunction memberFunction, typename... FOps>
SQInteger noMatchingOverload(HSQUIRRELVM vm, int64_t argumentCount);

template <MemberFunction memberFunction, typename... FOps> class FunctionWrapperOverload {
  private:
    std::tuple<typename function_traits<FOps>::storage_type...> overloads;

    template <size_t OverloadIndex>
    void invokeBestOverload(HSQUIRRELVM vm, size_t argumentCount, size_t bestOverload, SQInteger& result);

    template <size_t OverloadIndex, size_t ArgumentIndex = 0>
    int32_t evaluateArgumentsForOverload(HSQUIRRELVM vm, size_t argumentCount, size_t argumentIndex);

    template <size_t OverloadIndex>
    void findBestOverload(HSQUIRRELVM vm, size_t argumentCount, size_t& bestOverload, int32_t& bestScore,
                          bool& ambiguous);

    template <size_t... OverloadIndices>
    SQInteger resolve(HSQUIRRELVM vm, size_t argumentCount, std::index_sequence<OverloadIndices...>);

  public:
    FunctionWrapperOverload(FOps... ops) : overloads(std::forward<FOps>(ops)...) {}

    SQInteger operator()(HSQUIRRELVM vm) {
        SQInteger argumentCount = sq_gettop(vm) - 1;

        SQUserPointer dataPointer = nullptr;
        if (SQ_SUCCEEDED(sq_getuserdata(vm, -1, &dataPointer, nullptr))) {
            if (dataPointer == this) {
                --argumentCount;
            }
        }

        return resolve(vm, static_cast<size_t>(argumentCount), std::make_index_sequence<sizeof...(FOps)>());
    }
};

template <typename F> bool pushRawFunction(F&& op);
template <MemberFunction memberFunction, typename... F> bool pushFunction(F&&... ops);

template <typename F> bool pushNamedRawFunction(const std::string_view& name, F&& op);
template <MemberFunction memberFunction, typename... F>
bool pushNamedFunction(const std::string_view& name, F&&... ops);

template <typename F>
bool registerRawFunction(const HSQOBJECT& owner, const std::string_view& name, F&& op,
                         StaticMember staticMember = StaticMember::No);
template <typename... F> bool registerFunction(const HSQOBJECT& owner, const std::string_view& name, F&&... ops);
template <typename... F> bool registerMemberFunction(const HSQOBJECT& owner, const std::string_view& name, F&&... ops);
template <typename... F> bool registerConstructor(const HSQOBJECT& owner, F&&... ops);
} // namespace detail

} // namespace sqwrap
