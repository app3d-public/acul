#pragma once

#include <atomic>

namespace acul
{
    using std::atomic;
    using std::atomic_bool;
    using std::memory_order_acq_rel;
    using std::memory_order_acquire;
    using std::memory_order_relaxed;
    using std::memory_order_release;
} // namespace acul