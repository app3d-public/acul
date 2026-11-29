#pragma once

#include <cstring>
#include "../type_traits.hpp"

namespace acul
{
    template <typename T>
    constexpr static inline size_t null_terminated_length(const T *s) noexcept
    {
        const T *p = s;
        while (*p) ++p;
        return p - s;
    }

    constexpr inline size_t null_terminated_length(const char *s) noexcept { return (size_t)__builtin_strlen(s); }

#ifndef __has_builtin
    #define __has_builtin(x) 0
#endif

#if __has_builtin(__builtin_wcslen)
    constexpr inline size_t null_terminated_length(const wchar_t *s) noexcept { return (size_t)__builtin_wcslen(s); }
#endif

    template <typename T, typename U, typename = void>
    struct is_string_like : false_type
    {
    };

    template <typename T, typename U>
    struct is_string_like<T, U, void_t<decltype(declval<const U &>().data()), decltype(declval<const U &>().size())>>
        : bool_constant<is_convertible_v<decltype(declval<const U &>().data()), const T *> &&
                        is_convertible_v<decltype(declval<const U &>().size()), size_t>>
    {
    };

    template <typename T, typename U>
    constexpr bool is_string_like_v = is_string_like<T, U>::value;

    template <typename T>
    constexpr int compare_string(T *lhs, size_t lhs_size, T *rhs, size_t rhs_size) noexcept
    {
        size_t min_size = lhs_size < rhs_size ? lhs_size : rhs_size;
#if defined(__GNUC__) || defined(__clang__)
        const int result = __builtin_memcmp(lhs, rhs, min_size);
#else
        const int result = memcmp(lhs, rhs, min_size);
#endif
        if (result != 0) return result;
        if (lhs_size < rhs_size) return -1;
        if (lhs_size > rhs_size) return 1;
        return 0;
    }

    inline size_t find_last_of(const char *str, size_t len, char ch) noexcept
    {
#if defined(__linux__)
        const char *pos = static_cast<const char *>(memrchr(str, ch, len));
#else
        const char *pos = strrchr(str, ch);
#endif
        return pos ? static_cast<size_t>(pos - str) : SIZE_MAX;
    }
} // namespace acul
