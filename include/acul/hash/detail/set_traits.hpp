#pragma once

#include <acul/compile_attributes.h>
#include "../../scalars.hpp"
#include "../../type_traits.hpp"


namespace acul::detail
{
    template <class K, class H, class Eq>
    struct set_traits
    {
        using size_type = u32;
        using value_type = K;
        using key_type = K;
        using hasher = H;
        using key_equal = Eq;
        using mapped_type = false_type;

        static ACUL_FORCEINLINE const key_type &get_key(const value_type &v) noexcept { return v; }
    };
} // namespace acul::detail