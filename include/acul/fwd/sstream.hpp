#pragma once

#include "../memory/alloc.hpp"

namespace acul
{

    template <typename T, typename Alloc = mem_allocator<T>>
    class basic_stringstream;
    
    using stringstream = basic_stringstream<char>;
}