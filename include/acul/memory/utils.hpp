#pragma once

#include <new>
#include "../type_traits.hpp"

namespace acul
{
    namespace detail
    {
        template <typename Iter>
        struct construction_range
        {
            Iter first;
            Iter current;

            ~construction_range()
            {
                using value_type = remove_reference_t<decltype(*first)>;
                if constexpr (!is_trivially_destructible_v<value_type>)
                    for (; first != current; ++first) (*first).~value_type();
            }

            void *address()
            {
                return const_cast<void *>(static_cast<const volatile void *>(__builtin_addressof(*current)));
            }

            Iter finish()
            {
                first = current;
                return current;
            }
        };
    } // namespace detail

    template <typename InputIt, typename ForwardIt>
    ForwardIt uninitialized_copy(InputIt first, InputIt last, ForwardIt dest)
    {
        using value_type = remove_reference_t<decltype(*dest)>;
        detail::construction_range<ForwardIt> range{dest, dest};
        for (; first != last; ++range.current, ++first) ::new (range.address()) value_type(*first);
        return range.finish();
    }

    template <typename InputIt, typename Size, typename ForwardIt>
    ForwardIt uninitialized_copy_n(InputIt first, Size count, ForwardIt dest)
    {
        using value_type = remove_reference_t<decltype(*dest)>;
        detail::construction_range<ForwardIt> range{dest, dest};
        while (count > 0)
        {
            ::new (range.address()) value_type(*first);
            ++range.current;
            if (--count > 0) ++first;
        }
        return range.finish();
    }

    template <typename ForwardIt, typename Size, typename T>
    ForwardIt uninitialized_fill_n(ForwardIt dest, Size count, const T &value)
    {
        using value_type = remove_reference_t<decltype(*dest)>;
        detail::construction_range<ForwardIt> range{dest, dest};
        for (; count > 0; ++range.current, --count) ::new (range.address()) value_type(value);
        return range.finish();
    }
} // namespace acul
