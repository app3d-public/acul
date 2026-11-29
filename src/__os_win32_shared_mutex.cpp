#include <acul/thread.hpp>
#include <acul/shared_mutex.hpp>
#include <windows.h>
#include "shared_mutex_hint.cpp_"

namespace acul
{
    void shared_mutex::lock_shared()
    {
        int cur_rw_lock;
        while (true)
        {
            cur_rw_lock = _el[get_thread_idx()].wr_lock.load(acul::memory_order_acquire);
            if (cur_rw_lock & entry_lock::W_MASK)
            {
                WaitOnAddress(&_el[get_thread_idx()].wr_lock, &cur_rw_lock, sizeof(cur_rw_lock), INFINITE);
                continue;
            }
            if (_el[get_thread_idx()].wr_lock.compare_exchange_weak(cur_rw_lock, cur_rw_lock + 1,
                                                                    acul::memory_order_acq_rel))
                break;
        }
    }

    void shared_mutex::unlock_shared()
    {
        int cur_rw_lock;
        while (true)
        {
            cur_rw_lock = _el[get_thread_idx()].wr_lock.load(acul::memory_order_acquire);
            if (_el[get_thread_idx()].wr_lock.compare_exchange_weak(cur_rw_lock, cur_rw_lock - 1,
                                                                    acul::memory_order_acq_rel))
            {
                WakeByAddressAll(&_el[get_thread_idx()].wr_lock);
                break;
            }
        }
    }

    void shared_mutex::lock()
    {
        for (size_t i = 0; i < _el.size(); ++i)
        {
            int cur_rw_lock;
            while (true)
            {
                cur_rw_lock = _el[i].wr_lock.load(acul::memory_order_acquire);
                if (cur_rw_lock != 0)
                {
                    SwitchToThread();
                    continue;
                }
                if (_el[i].wr_lock.compare_exchange_weak(cur_rw_lock, entry_lock::W_MASK, acul::memory_order_acq_rel))
                    break;
            }
        }
    }

    void shared_mutex::unlock()
    {
        for (size_t i = 0; i < _el.size(); ++i)
        {
            int cur_rw_lock;
            while (true)
            {
                cur_rw_lock = _el[i].wr_lock.load(acul::memory_order_acquire);
                if (_el[i].wr_lock.compare_exchange_weak(cur_rw_lock, 0, acul::memory_order_acq_rel))
                {
                    WakeByAddressAll(&_el[i].wr_lock);
                    break;
                }
            }
        }
    }
} // namespace acul