#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <functional>
#include <future>


class ThreadPool{
    public:
        ThreadPool(size_t numThreads);
        ~ThreadPool();

         template<typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))>;

    private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex queueMutex;

    std::condition_variable condition_;
    bool stop_;

    void worker_loop();
};

template<typename F, typename... Args>
auto ThreadPool::submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
    using return_type = decltype(f(args...));

    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> future = task->get_future();

    {
        std::unique_lock<std::mutex> lock(queueMutex);
        if (stop_) {
            throw std::runtime_error("submit on stopped thread pool");
        }
        tasks.emplace([task]() { (*task)(); });
    }

    condition_.notify_one();
    return future;
};