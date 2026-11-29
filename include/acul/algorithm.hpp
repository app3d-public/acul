#pragma once

#include <algorithm>
#include <numeric>
#include "limits.hpp"

namespace acul
{
    using std::shuffle;
    using std::replace;
    using std::all_of;
    using std::any_of;
    using std::binary_search;
    using std::clamp;
    using std::copy;
    using std::copy_n;
    using std::count_if;
    using std::equal;
    using std::fill;
    using std::fill_n;
    using std::find;
    using std::find_if;
    using std::iota;
    using std::lower_bound;
    using std::max;
    using std::min;
    using std::move;
    using std::move_backward;
    using std::none_of;
    using std::nth_element;
    using std::remove;
    using std::remove_if;
    using std::reverse;
    using std::sort;
    using std::unique;
    using std::upper_bound;

    template <typename T>
    struct range
    {
        T begin;
        T end;
    };

    template <typename T>
    struct minmax
    {
        T min = numeric_limits<T>::max();
        T max = numeric_limits<T>::min();
    };
} // namespace acul
