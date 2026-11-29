#pragma once

#include <acul/functional/utils.hpp>
#include <oneapi/tbb/scalable_allocator.h>
#include <set>

namespace acul
{
    template <typename T>
    using set = std::set<T, acul::less<T>, oneapi::tbb::scalable_allocator<T>>;
}