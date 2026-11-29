#include <acul/thread.hpp>
#include <acul/time.hpp>
#include <acul/task.hpp>

namespace acul::task
{
    void service_dispatch::worker_thread()
    {
        vector<service_base *> services;
        acul::unique_lock<acul::mutex> lock(_mutex);
        while (true)
        {
            // Registration may reallocate the registry while a service is dispatching.
            services = _services;
            _notified = false;
            lock.unlock();
            auto next_time = acul::chrono::steady_clock::time_point::max();
            for (auto service : services)
            {
                auto st = service->dispatch();
                if (st < next_time) next_time = st;
            }

            lock.lock();
            if (!_running) break;
            // Keep notifications received during dispatch until the next iteration.
            _cv.wait_until(lock, next_time, [this] { return !_running || _notified; });
        }
    }

    acul::chrono::steady_clock::time_point shedule_service::dispatch()
    {
        auto now = acul::chrono::steady_clock::now();
        timed_task task_entry;

        while (!_tasks.empty())
        {
            _busy = true;
            if (!_tasks.try_pop(task_entry))
            {
                _busy = false;
                break;
            }
            if (task_entry.time <= now)
            {
                task_entry.task->run();
                _busy = false;
            }
            else
            {
                _tasks.push(task_entry);
                _busy = false;
                return task_entry.time;
            }
        }
        return acul::chrono::steady_clock::time_point::max();
    }
} // namespace acul::task