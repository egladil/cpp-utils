#pragma once

#include "sqwrap/basic_types.h"

#include <any>
#include <functional>
#include <optional>

#include "format_util.h"
#include "inline_string.h"
#include "null_terminated_string.h"

namespace sqwrap {
namespace detail {

template <typename T> using decay_pointer = std::decay<std::remove_pointer_t<std::decay_t<T>>>;
template <typename T> using decay_pointer_t = typename decay_pointer<T>::type;

template <typename T> struct OptionalOrBool {
    using type = std::optional<T>;
};

template <> struct OptionalOrBool<void> {
    using type = bool;
};

template <typename T> using OptionalOrBool_t = typename OptionalOrBool<T>::type;

template <typename T, typename = void> struct is_vm_arg_callable : std::false_type {};
template <typename T>
struct is_vm_arg_callable<T, std::void_t<decltype(std::invoke(std::declval<T>(), std::declval<HSQUIRRELVM>()))>>
    : std::true_type {};
template <typename T> constexpr bool is_vm_arg_callable_v = is_vm_arg_callable<T>::value;

template <typename T, typename = void> struct has_nullptr_compare : std::false_type {};
template <typename T>
struct has_nullptr_compare<T, std::void_t<decltype(std::declval<T>() == nullptr)>> : std::true_type {};
template <typename T> constexpr bool has_nullptr_compare_v = has_nullptr_compare<T>::value;

template <typename T, typename = void> struct has_boolean_not : std::false_type {};
template <typename T> struct has_boolean_not<T, std::void_t<decltype(!std::declval<T>())>> : std::true_type {};
template <typename T> constexpr bool has_boolean_not_v = has_boolean_not<T>::value;

template <size_t N> constexpr auto is_string_constant_helper(char const (&v)[N]) {
    return v;
}
template <typename T, typename = void> struct is_string_constant : std::false_type {};
template <typename T>
struct is_string_constant<T, std::void_t<decltype(is_string_constant_helper(std::declval<T>()))>> : std::true_type {};
template <typename T> constexpr bool is_string_constant_v = is_string_constant<T>::value;

template <typename T, typename = void> struct is_optional : std::false_type {};
template <template <typename> typename TContainer, typename T>
struct is_optional<TContainer<T>, std::enable_if_t<std::is_same_v<std::optional<T>, TContainer<T>>>> : std::true_type {
};
template <typename T> constexpr bool is_optional_v = is_optional<T>::value;

template <typename T, size_t Begin, size_t End> struct sub_tuple {
  private:
    template <size_t I> static constexpr auto helper() {
        if constexpr (I >= End) {
            return std::tuple<>();
        } else {
            return std::tuple_cat(std::tuple<std::tuple_element_t<I, T>>{}, helper<I + 1>());
        }
    }

  public:
    using type = decltype(helper<Begin>());
};

template <typename T, size_t Begin, size_t End> using sub_tuple_t = typename sub_tuple<T, Begin, End>::type;

template <size_t AfterOffset, typename T, size_t... Before, size_t... After>
constexpr auto tuple_without_helper(T&& tuple, std::index_sequence<Before...>, std::index_sequence<After...>) {
    return std::tuple(std::get<Before>(std::forward<T>(tuple))...,
                      std::get<AfterOffset + After>(std::forward<T>(tuple))...);
}

template <size_t I, typename T> constexpr auto tuple_without(T&& tuple) {
    return tuple_without_helper<I + 1>(std::forward<T>(tuple), std::make_index_sequence<I>(),
                                       std::make_index_sequence<std::tuple_size_v<std::decay_t<T>> - I - 1>());
}

template <template <typename> typename F, typename T, size_t... I>
constexpr auto tuple_transform_helper(T&& tuple, std::index_sequence<I...>) {
    using TTuple =
        std::tuple<decltype(std::invoke(F<std::tuple_element_t<I, T>>{}, std::get<I>(std::forward<T>(tuple))))...>;
    return TTuple(std::invoke(F<std::tuple_element_t<I, T>>{}, std::get<I>(std::forward<T>(tuple)))...);
}

template <template <typename> typename F, typename T> constexpr auto tuple_transform(T&& tuple) {
    return tuple_transform_helper<F>(std::forward<T>(tuple),
                                     std::make_index_sequence<std::tuple_size_v<std::decay_t<T>>>());
}

template <template <typename> typename F, typename TTarget, typename T, size_t... I>
constexpr auto tuple_transform_x_helper(T&& tuple, std::index_sequence<I...>) {
    static_assert(std::tuple_size_v<std::decay_t<TTarget>> == std::tuple_size_v<std::decay_t<T>>);
    using TTuple = std::tuple<decltype(std::invoke(F<std::tuple_element_t<I, TTarget>>{},
                                                   std::get<I>(std::forward<T>(tuple))))...>;
    return TTuple(std::invoke(F<std::tuple_element_t<I, TTarget>>{}, std::get<I>(std::forward<T>(tuple)))...);
}

template <template <typename> typename F, typename TTarget, typename T> constexpr auto tuple_transform_x(T&& tuple) {
    return tuple_transform_x_helper<F, TTarget>(std::forward<T>(tuple),
                                                std::make_index_sequence<std::tuple_size_v<std::decay_t<T>>>());
}

template <typename T, size_t... I> auto addressof_tuple_helper(T&& tuple, std::index_sequence<I...>) {
    return std::tuple(&std::get<I>(std::forward<T>(tuple))...);
}

template <typename T> auto addressof_tuple(T&& tuple) {
    return addressof_tuple_helper(std::forward<T>(tuple),
                                  std::make_index_sequence<std::tuple_size_v<std::decay_t<T>>>());
}

template <std::size_t N, typename Seq> struct offset_sequence;
template <std::size_t N, std::size_t... Ints> struct offset_sequence<N, std::index_sequence<Ints...>> {
    using type = std::index_sequence<Ints + N...>;
};
template <std::size_t N, typename Seq> using offset_sequence_t = typename offset_sequence<N, Seq>::type;

template <typename Seq1, typename Seq> struct cat_sequence;
template <std::size_t... Ints1, std::size_t... Ints2>
struct cat_sequence<std::index_sequence<Ints1...>, std::index_sequence<Ints2...>> {
    using type = std::index_sequence<Ints1..., Ints2...>;
};
template <typename Seq1, typename Seq2> using cat_sequence_t = typename cat_sequence<Seq1, Seq2>::type;

template <size_t N, size_t... Ints> constexpr size_t get_sequence(std::index_sequence<Ints...>) {
    static_assert(N < sizeof...(Ints));
    std::array<size_t, sizeof...(Ints)> temp = {Ints...};
    return temp[N];
}

template <size_t... Ints1, std::size_t... Ints2>
constexpr auto select_sequence(std::index_sequence<Ints1...> from, std::index_sequence<Ints2...> indices) {
    using TFrom = std::index_sequence<Ints1...>;
    return std::index_sequence<get_sequence<Ints2>(TFrom())...>();
}

template <std::size_t N, typename Seq> struct sequence_without;
template <std::size_t N, std::size_t... Ints> struct sequence_without<N, std::index_sequence<Ints...>> {
  private:
    using first = std::make_index_sequence<N>;
    using rest = offset_sequence_t<N + 1, std::make_index_sequence<sizeof...(Ints) - N - 1>>;

  public:
    using type = cat_sequence_t<decltype(select_sequence(std::index_sequence<Ints...>{}, first{})),
                                decltype(select_sequence(std::index_sequence<Ints...>{}, rest{}))>;
};
template <std::size_t N, typename Seq> using sequence_without_t = typename sequence_without<N, Seq>::type;

/*
    'n' integer or float,
    't' table,
    'a' array,
    'u' userdata,
    'c' closure and nativeclosure,
    'g' generator,
    'v' thread,
    'x' instance(class instance),
    'y' class,
    '|' can be used as 'or' to accept multiple types on the same parameter.
*/
template <typename T> struct TypeSignature {};
template <> struct TypeSignature<std::any> {
    static constexpr auto signature = OptimizedInlineString(".");
};
template <> struct TypeSignature<bool> {
    static constexpr auto signature = OptimizedInlineString("b");
};
template <> struct TypeSignature<float> {
    static constexpr auto signature = OptimizedInlineString("f");
};
template <> struct TypeSignature<int64_t> {
    static constexpr auto signature = OptimizedInlineString("i");
};
template <> struct TypeSignature<std::nullptr_t> {
    static constexpr auto signature = OptimizedInlineString("o");
};
template <> struct TypeSignature<std::string_view> {
    static constexpr auto signature = OptimizedInlineString("s");
};
template <> struct TypeSignature<str::NullTerminatedString> {
    static constexpr auto signature = OptimizedInlineString("s");
};
template <> struct TypeSignature<UserPointer> {
    static constexpr auto signature = OptimizedInlineString("p");
};

template <typename F, typename = void> struct function_traits;

template <typename TRet, typename... TArgs> struct function_traits<TRet (*)(TArgs...)> {
    static constexpr bool use_pointer = true;

    using type = TRet (*)(TArgs...);
    using signature = TRet(TArgs...);
    using return_type = TRet;
    using arg_tuple = std::tuple<std::decay_t<TArgs>...>;
    using storage_type = type;
};

template <typename TRet, typename... TArgs> struct function_traits<std::function<TRet(TArgs...)>> {
    static constexpr bool use_pointer = false;

    using type = std::function<TRet(TArgs...)>;
    using signature = TRet(TArgs...);
    using return_type = TRet;
    using arg_tuple = std::tuple<std::decay_t<TArgs>...>;
    using storage_type = std::function<signature>;
};

template <typename TClass, typename TRet, typename... TArgs> struct function_traits<TRet (TClass::*)(TArgs...)> {
    static constexpr bool use_pointer = false;

    using type = TRet (TClass::*)(TArgs...);
    using signature = TRet(TArgs...);
    using return_type = TRet;
    using arg_tuple = std::tuple<TClass*, std::decay_t<TArgs>...>;
    using storage_type = type;
};

template <typename TClass, typename TRet, typename... TArgs> struct function_traits<TRet (TClass::*)(TArgs...) const> {
    static constexpr bool use_pointer = false;

    using type = TRet (TClass::*)(TArgs...) const;
    using signature = TRet(TArgs...);
    using return_type = TRet;
    using arg_tuple = std::tuple<const TClass*, std::decay_t<TArgs>...>;
    using storage_type = type;
};

template <typename TRet, typename... TArgs> auto as_std_function_inner(std::function<TRet(TArgs...)>) {
    return function_traits<std::function<TRet(TArgs...)>>{};
}
template <typename F> auto as_std_function(F&& op) {
    return as_std_function_inner(std::function(std::forward<F>(op)));
}
template <typename T> using as_std_function_t = decltype(as_std_function(std::declval<T>()));
template <typename T> using as_function_pointer_t = typename decltype(as_std_function(std::declval<T>()))::signature*;

template <typename T> struct function_traits<T, std::void_t<decltype(std::function(std::declval<T>()))>> {
    static constexpr bool use_pointer = std::is_convertible_v<T, as_function_pointer_t<T>>;

    using type = T;
    using signature = typename as_std_function_t<T>::signature;
    using return_type = typename as_std_function_t<T>::return_type;
    using arg_tuple = typename as_std_function_t<T>::arg_tuple;
    using storage_type = std::conditional_t<use_pointer, signature*, T>;
};

} // namespace detail
} // namespace sqwrap
