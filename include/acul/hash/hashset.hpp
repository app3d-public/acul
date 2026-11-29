#pragma once

#include <acul/cstddef.hpp>
#include "../functional/utils.hpp"
#include "../hash/utils.hpp"
#include "detail/raw_hash_table.hpp"
#include "detail/set_traits.hpp"

namespace acul
{
    template <typename K, typename Alloc = mem_allocator<byte>, typename H = hash<K>, typename Eq = equal_to<K>>
    using hashset = detail::raw_hashtable<Alloc, detail::set_traits<K, H, Eq>>;
}