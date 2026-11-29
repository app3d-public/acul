#pragma once

#include <oneapi/tbb/concurrent_priority_queue.h>
#include <oneapi/tbb/task.h>
#include <oneapi/tbb/task_arena.h>
#include <oneapi/tbb/task_group.h>
#include "condition_variable.hpp"
#include "functional/unique_function.hpp"
#include "future.hpp"
#include "memory/shared_ptr.hpp"
#include "mutex.hpp"
#include "thread.hpp"
#include "time.hpp"
#include "utility.hpp"
#include "vector.hpp"

#ifdef _WIN32
    #include <processthreadsapi.h>
#else
    #include <sys/syscall.h>
    #include <unistd.h>
#endif

namespace acul::task
{
    class task_base
    {
    public:
        virtual ~task_base() = default;

        virtual void run() = 0;

        virtual void await() = 0;
    };

    /**
     * @brief Class representing an asynchronous task.
     *
     * This class allows chaining of tasks and provides mechanisms to run and await the completion of tasks.
     *
     * @tparam T The return type of the task.
     */
    template <typename T>
    class task final : public task_base
    {
    public:
        /**
         * @brief Constructs a Task with a callback.
         *
         * @tparam T The return type of the task.
         * @param handler The function to be executed by the task.
         * @param ctx The task group context.
         */
        explicit task(unique_function<T()> handler, oneapi::tbb::task_group_context *ctx = nullptr)
            : _ctx{ctx}, _handler(acul::move(handler)), _future(_promise.get_future())
        {
        }

        /**
         * Executes the task and recursively runs the next task in the chain.
         *
         * If the task return type is void, the handler function is called and the promise is set to a value.
         * Otherwise, the handler function is called and its return value is set as the value of the promise.
         *
         * @throws None
         */
        virtual void run() override
        {
            if constexpr (is_void<T>::value)
            {
                _handler();
                _promise.set_value();
            }
            else _promise.set_value(_handler());
        }

        /**
         * @brief Awaits the completion of the task.
         *
         * Waits for the promise to be set.
         */
        virtual void await() override { _future.wait(); }

        /**
         * @brief Gets the result of the task.
         *
         * @tparam R The type of the result (default is T).
         * @return The result of the task.
         */
        template <typename R = T, typename = enable_if_t<!acul::is_void_v<R>, R>>
        R get()
        {
            if (_ctx && _ctx->is_group_execution_cancelled()) return R();
            return _future.get();
        }

    private:
        oneapi::tbb::task_group_context *_ctx;
        unique_function<T()> _handler;
        promise<T> _promise;
        shared_future<T> _future;
    };

    template <typename F>
    auto add_task(F &&task)
    {
        if constexpr (acul::is_invocable<F>::value)
        {
            using R = acul::invoke_result_t<F>;
            auto ptr = make_atomic_shared<acul::task::task<R>>(acul::forward<F>(task));
            return ptr;
        }
        else
        {
            atomic_shared_ptr<typename acul::decay_t<F>::element_type> ptr = acul::forward<F>(task);
            return ptr;
        }
    }

    /**
     * @brief Class for managing and running tasks.
     *
     * This class provides mechanisms to add tasks and await their completion.
     */
    class thread_dispatch
    {
    public:
        thread_dispatch() : _ctx(oneapi::tbb::task_group_context::isolated), _group(_ctx) {}

        /// \brief Awaits the completion of all tasks in the task group.
        // \param force If true, all tasks in the group will be cancelled.
        void await(bool force = false)
        {
            if (force) _ctx.cancel_group_execution();
            _group.wait();
        }

        /**
         * @brief Adds a new task to the task group.
         *
         * @tparam F The type of the task function.
         * @param task The task function to be added.
         * @return A shared pointer to the added task.
         */
        template <typename F>
        inline auto dispatch(F &&task)
        {
            auto ptr = add_task(acul::forward<F>(task));
            _group.run([ptr]() { ptr->run(); });
            return ptr;
        }

    private:
        oneapi::tbb::task_group_context _ctx;
        oneapi::tbb::task_group _group;
    };

    class service_dispatch;

    class service_base
    {
        friend class service_dispatch;

    public:
        virtual ~service_base() = default;

        virtual chrono::steady_clock::time_point dispatch() = 0;

        virtual void await(bool force = false) = 0;

        void notify();

    protected:
        service_dispatch *_sd{nullptr};
    };

    class service_dispatch
    {
    public:
        void run()
        {
            lock_guard<mutex> lock(_mutex);
            _running = true;
            _thread = thread(&service_dispatch::worker_thread, this);
        }

        ~service_dispatch()
        {
            {
                unique_lock<mutex> lock(_mutex);
                _running = false;
                _cv.notify_all();
            }
            if (_thread.joinable()) _thread.join();
            for (auto service : _services) release(service);
        }

        void register_service(service_base *service)
        {
            lock_guard<mutex> lock(_mutex);
            service->_sd = this;
            _services.push_back(service);
            _notified = true;
            _cv.notify_one();
        }

    public:
        bool _running{false};
        thread _thread;
        mutex _mutex;
        condition_variable _cv;
        vector<service_base *> _services;
        bool _notified{false};

        ACUL_EXPORT void worker_thread();

        friend class service_base;
    };

    inline void service_base::notify()
    {
        lock_guard<mutex> lock(_sd->_mutex);
        _sd->_notified = true;
        _sd->_cv.notify_one();
    }

    class ACUL_CLASS_EXPORT shedule_service final : public service_base
    {
    public:
        ACUL_EXPORT virtual chrono::steady_clock::time_point dispatch() override;

        template <typename F>
        void add_task(F &&task, chrono::steady_clock::time_point time)
        {
            _tasks.push({acul::task::add_task(acul::forward<F>(task)), time});
            notify();
        }

        virtual void await(bool force = false) override
        {
            if (force) _tasks.clear();
            while (!_tasks.empty() || _busy.load(memory_order_acquire)) this_thread::yield();
        }

    private:
        struct timed_task
        {
            atomic_shared_ptr<task_base> task;
            chrono::steady_clock::time_point time;

            bool operator<(const timed_task &other) const { return time > other.time; }
        };

        oneapi::tbb::concurrent_priority_queue<timed_task> _tasks;
        atomic<bool> _busy{false};
    };

    inline int get_thread_id()
    {
#ifdef _WIN32
        return GetCurrentThreadId();
#else
        return syscall(SYS_gettid);
#endif
    }
} // namespace acul::task
