#pragma once

#include "../cstddef.hpp"
#include "../functional/utils.hpp"
#include "../hash/utils.hpp"
#include "detail/raw_hl_hashtable.hpp"
#include "detail/set_traits.hpp"

namespace acul
{
    template <typename K, typename H = hash<K>, typename Eq = equal_to<K>>
    using hl_hashset = detail::raw_hl_hashtable<mem_allocator<byte>, detail::set_traits<K, H, Eq>>;
} // namespace acul