#pragma once

#include "../memory/alloc.hpp"

namespace acul
{
    template <typename T, typename Alloc = mem_allocator<T>>
    class string_view_pool;
}