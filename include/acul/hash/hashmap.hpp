#pragma once

#include <acul/cstddef.hpp>
#include "../functional/utils.hpp"
#include "../hash/utils.hpp"
#include "detail/map_traits.hpp"
#include "detail/raw_hash_table.hpp"

namespace acul
{
    template <typename K, typename V, typename Alloc = mem_allocator<byte>, typename H = hash<K>,
              typename Eq = equal_to<K>>
    using hashmap = detail::raw_hashtable<Alloc, detail::map_traits<K, V, H, Eq>>;
} // namespace acul