#pragma once

#include <type_traits>
#include "fwd/functional.hpp"

namespace acul
{
    using std::is_aggregate_v;
    using std::is_floating_point;
    using std::is_signed_v;
    using std::is_enum;
    using std::is_nothrow_move_constructible_v;
    using std::is_standard_layout;
    using std::is_standard_layout_v;
    using std::is_copy_constructible_v;
    using std::is_trivially_copy_constructible_v;
    using std::make_signed_t;
    using std::bool_constant;
    using std::conditional_t;
    using std::decay_t;
    using std::enable_if;
    using std::enable_if_t;
    using std::false_type;
    using std::integral_constant;
    using std::invoke_result_t;
    using std::is_arithmetic;
    using std::is_arithmetic_v;
    using std::is_array;
    using std::is_array_v;
    using std::is_base_of;
    using std::is_base_of_v;
    using std::is_convertible;
    using std::is_convertible_v;
    using std::is_floating_point_v;
    using std::is_function;
    using std::is_function_v;
    using std::is_integral;
    using std::is_integral_v;
    using std::is_invocable;
    using std::is_lvalue_reference;
    using std::is_lvalue_reference_v;
    using std::is_pointer;
    using std::is_pointer_v;
    using std::is_polymorphic;
    using std::is_polymorphic_v;
    using std::is_rvalue_reference;
    using std::is_rvalue_reference_v;
    using std::is_same;
    using std::is_same_v;
    using std::is_trivially_constructible;
    using std::is_trivially_constructible_v;
    using std::is_trivially_copyable;
    using std::is_trivially_copyable_v;
    using std::is_trivially_destructible;
    using std::is_trivially_destructible_v;
    using std::is_trivially_move_assignable;
    using std::is_trivially_move_assignable_v;
    using std::is_trivially_move_constructible;
    using std::is_trivially_move_constructible_v;
    using std::is_constructible;
    using std::is_void;
    using std::is_void_v;
    using std::make_unsigned;
    using std::make_unsigned_t;
    using std::remove_const;
    using std::remove_const_t;
    using std::remove_cv_t;
    using std::remove_extent;
    using std::remove_extent_t;
    using std::remove_pointer;
    using std::remove_pointer_t;
    using std::remove_reference;
    using std::remove_reference_t;
    using std::true_type;
    using std::underlying_type;
    using std::underlying_type_t;
    using std::void_t;

    template <typename T>
    struct lambda_arg_traits;

    template <typename R, typename Arg>
    struct lambda_arg_traits<R(Arg)>
    {
        using argument_type = Arg;
    };

    // function
    template <typename R, typename Arg, size_t S, template <class> class Alloc>
    struct lambda_arg_traits<unique_function<R(Arg), S, Alloc>>
    {
        using argument_type = Arg;
    };

    template <typename R, typename Arg, size_t S, template <class> class Alloc>
    struct lambda_arg_traits<function<R(Arg), S, Alloc>>
    {
        using argument_type = Arg;
    };

    // Lambdas and other callers
    template <typename T>
    struct lambda_arg_traits : lambda_arg_traits<decltype(&T::operator())>
    {
    };

    // Pointers to members
    template <typename ClassType, typename ReturnType, typename Arg>
    struct lambda_arg_traits<ReturnType (ClassType::*)(Arg) const>
    {
        using argument_type = Arg;
    };

    template <typename T, typename U>
    using is_same_base = integral_constant<bool, is_base_of_v<U, T> || is_base_of_v<T, U>>;

    template <typename... Args>
    inline constexpr bool has_args()
    {
        return sizeof...(Args) > 0;
    }

    template <typename T>
    struct is_char : bool_constant<is_same_v<T, char> || is_same_v<T, wchar_t> ||
#if defined(__cpp_char8_t) && __cpp_char8_t >= 201811
                                   is_same_v<T, char8_t> ||
#endif
                                   is_same_v<T, char16_t> || is_same_v<T, char32_t>>
    {
    };

    template <typename T>
    inline constexpr bool is_char_v = is_char<T>::value;

    template <typename T>
    using is_nonchar_integer = integral_constant<bool, is_integral_v<T> && !is_char<T>::value>;
} // namespace acul
