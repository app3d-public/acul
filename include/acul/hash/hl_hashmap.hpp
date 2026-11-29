#pragma once

#include "../cstddef.hpp"
#include "../functional/utils.hpp"
#include "../hash/utils.hpp"
#include "detail/map_traits.hpp"
#include "detail/raw_hl_hashtable.hpp"

namespace acul
{
    template <typename K, typename V, typename H = hash<K>, typename Eq = equal_to<K>>
    using hl_hashmap = detail::raw_hl_hashtable<mem_allocator<byte>, detail::map_traits<K, V, H, Eq>>;
} // namespace acul