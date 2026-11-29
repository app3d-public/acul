#include <acul/io/iostream.hpp>
#include <acul/condition_variable.hpp>
#include <acul/mutex.hpp>
#include <acul/shared_mutex.hpp>
#include <acul/thread.hpp>
#include <acul/time.hpp>
#include <cassert>
#include <iostream>

void test_shared_locking()
{
    acul::shared_mutex mutex;
    acul::atomic<int> shared_counter{0};

    auto shared_task = [&]() {
        mutex.lock_shared();
        ++shared_counter;
        acul::this_thread::sleep_for(acul::chrono::milliseconds(5));
        mutex.unlock_shared();
    };

    acul::thread t1(shared_task);
    acul::thread t2(shared_task);

    t1.join();
    t2.join();

    assert(shared_counter == 2);
    acul::cout << "Shared lock test passed.\n";
}

void test_exclusive_blocks_shared()
{
    acul::shared_mutex m;
    acul::atomic<bool> shared_entered{false};
    acul::atomic<bool> exclusive_locked{false};

    acul::condition_variable cv;
    acul::mutex cv_mutex;

    auto exclusive = [&]() {
        acul::exclusive_lock lock(m);
        {
            acul::lock_guard<acul::mutex> lock(cv_mutex);
            exclusive_locked = true;
        }
        cv.notify_one();
        acul::this_thread::sleep_for(acul::chrono::milliseconds(20));
    };

    auto shared = [&]() {
        acul::shared_lock lock(m);
        shared_entered = true;
    };

    acul::thread t1(exclusive);

    {
        acul::unique_lock<acul::mutex> lock(cv_mutex);
        cv.wait(lock, [&] { return exclusive_locked.load(); });
    }

    acul::thread t2(shared);

    acul::this_thread::sleep_for(acul::chrono::milliseconds(1));
    assert(!shared_entered);

    t1.join();
    t2.join();

    acul::cout << "Exclusive blocks shared test passed.\n";
}

void test_manual_lock()
{
    acul::shared_mutex m;
    acul::atomic<bool> shared_entered1{false};
    acul::atomic<bool> shared_entered2{false};
    acul::atomic<bool> shared_ready{false};

    acul::condition_variable cv;
    acul::mutex cv_m;

    acul::thread t1([&]() {
        acul::exclusive_lock lock(m);
        lock.unlock();

        {
            acul::unique_lock<acul::mutex> lk(cv_m);
            cv.wait(lk, [&] { return shared_ready.load(); });
        }

        lock.lock();
    });

    acul::thread t2([&]() {
        acul::shared_lock lock(m);
        lock.unlock();

        shared_ready = true;
        cv.notify_one();

        acul::this_thread::sleep_for(acul::chrono::milliseconds(1));
        lock.lock();
        shared_entered1 = true;
        lock.unlock();
    });

    acul::thread t3([&]() {
        acul::this_thread::sleep_for(acul::chrono::milliseconds(1));
        acul::shared_lock lock(m);
        shared_entered2 = true;
        lock.unlock();
    });

    t1.join();
    t2.join();
    t3.join();

    assert(shared_entered1);
    assert(shared_entered2);

    acul::cout << "Manual exclusive and shared lock/unlock test passed.\n";
}

void test_shared_mutex()
{
    test_shared_locking();
    test_exclusive_blocks_shared();
    test_manual_lock();
    acul::cout << "All shared_mutex tests passed.\n";
}
