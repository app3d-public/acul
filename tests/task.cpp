#include <acul/future.hpp>
#include <acul/thread.hpp>
#include <acul/time.hpp>
#include <acul/utility.hpp>
#include <acul/task.hpp>
#include <cassert>

namespace
{
    bool wait_count(const acul::atomic<int> &count, int expected)
    {
        const auto deadline = acul::chrono::steady_clock::now() + acul::chrono::seconds(5);
        while (count.load() < expected && acul::chrono::steady_clock::now() < deadline)
            acul::this_thread::yield();
        return count.load() >= expected;
    }

    struct CountingService : acul::task::service_base
    {
        acul::atomic<int> &count;
        bool called = false;
        explicit CountingService(acul::atomic<int> &count) : count(count) {}
        acul::chrono::steady_clock::time_point dispatch() override
        {
            if (!called) { called = true; ++count; }
            return acul::chrono::steady_clock::time_point::max();
        }
        void await(bool = false) override {}
    };

    struct BlockingService : CountingService
    {
        acul::promise<void> &entered;
        acul::shared_future<void> resume;
        BlockingService(acul::atomic<int> &count, acul::promise<void> &entered, acul::shared_future<void> resume)
            : CountingService(count), entered(entered), resume(resume) {}
        acul::chrono::steady_clock::time_point dispatch() override
        {
            if (!called) { entered.set_value(); resume.wait(); }
            return CountingService::dispatch();
        }
    };

    struct NotifyingService : CountingService
    {
        using CountingService::CountingService;
        acul::chrono::steady_clock::time_point dispatch() override
        {
            if (++count == 1) notify();
            return acul::chrono::steady_clock::time_point::max();
        }
    };
}

void test_service_registration_during_dispatch()
{
    acul::atomic<int> count{0};
    acul::promise<void> entered, resume;
    acul::task::service_dispatch sd;
    sd.register_service(acul::alloc<BlockingService>(count, entered, resume.get_future().share()));
    sd.register_service(acul::alloc<CountingService>(count));
    sd.run();
    entered.get_future().wait();
    // Force registry reallocations while the worker is inside its first service.
    for (int i = 0; i < 128; ++i) sd.register_service(acul::alloc<CountingService>(count));
    resume.set_value();
    assert(wait_count(count, 130));
}

void test_service_notification_during_dispatch()
{
    acul::atomic<int> count{0};
    acul::task::service_dispatch sd;
    sd.register_service(acul::alloc<NotifyingService>(count));
    sd.run();
    assert(wait_count(count, 2));
}

void test_task_simple()
{
    using namespace acul::task;

    auto t = acul::make_shared<task<int>>([] { return 42; });
    t->run();
    t->await();
    assert(t->get() == 42);
}

void test_task_void()
{
    using namespace acul::task;

    bool flag = false;
    auto t = acul::make_shared<task<void>>([&flag] { flag = true; });
    t->run();
    t->await();
    assert(flag);
}

template <typename U, typename... Args>
static inline void construct(U *p, Args &&...args)
{
    ::new ((void *)p) U(acul::forward<Args>(args)...);
}

void test_thread_dispatch_simple()
{

    using namespace acul::task;

    thread_dispatch dispatcher;

    auto t1 = dispatcher.dispatch([] { return 123; });
    auto t2 = dispatcher.dispatch([] { return 456; });
    assert(t1->get() == 123);
    assert(t2->get() == 456);
    dispatcher.await(true);
}

void test_dispatch_releases_last_owner()
{
    acul::task::thread_dispatch dispatcher;
    acul::promise<void> resume;
    bool ran = false;
    auto handle = dispatcher.dispatch([gate = resume.get_future(), &ran] {
        gate.wait();
        ran = true;
    });
    acul::atomic_weak_ptr<acul::task::task<void>> observer(handle);
    handle.reset();
    assert(!observer.expired());
    resume.set_value();
    dispatcher.await();
    assert(ran && observer.expired());
}

void test_thread_dispatch_void()
{
    using namespace acul::task;

    thread_dispatch dispatcher;

    bool done = false;
    auto t = dispatcher.dispatch([&done] { done = true; });
    dispatcher.await(false);

    assert(done);
}

void test_shedule_service()
{
    using namespace acul::task;
    service_dispatch  sd;
    sd.run();
    shedule_service *scheduler = acul::alloc<shedule_service>();
    sd.register_service(scheduler);

    bool first = false;
    bool second = false;

    auto now = acul::chrono::steady_clock::now();
    scheduler->add_task([&] { first = true; }, now);
    scheduler->add_task([&] { second = true; }, now + acul::chrono::milliseconds(10));

    scheduler->await(false);

    assert(first);
    assert(second);
}

void test_shedule_service_order()
{
    using namespace acul::task;
    service_dispatch sd;
    sd.run();
    shedule_service *scheduler = acul::alloc<shedule_service>();
    sd.register_service(scheduler);

    acul::vector<int> result;

    auto now = acul::chrono::steady_clock::now();

    scheduler->add_task([&] { result.push_back(1); }, now + acul::chrono::milliseconds(10));
    scheduler->add_task([&] { result.push_back(2); }, now);

    scheduler->await(false);

    assert(result.size() == 2);
    assert(result[0] == 2);
    assert(result[1] == 1);
}

void test_task()
{
    test_service_registration_during_dispatch();
    test_service_notification_during_dispatch();
    test_task_simple();
    test_task_void();
    test_thread_dispatch_simple();
    test_dispatch_releases_last_owner();
    test_thread_dispatch_void();
    test_shedule_service();
    test_shedule_service_order();
}
