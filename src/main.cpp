#include "thread_pool.h"
#include <iostream>
#include <chrono>
#include <atomic>
#include <vector>

std::atomic<int> completed_tasks(0);

int compute(int n) {
    int result = 0;
    for (int i = 0; i < n; i++) {
        result += i;
    }
    completed_tasks++;
    return result;
}

void benchmark_single_threaded(int num_tasks) {
    completed_tasks = 0;
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < num_tasks; i++) {
        compute(100000);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "[Single threaded]" << std::endl;
    std::cout << "  Tasks:      " << completed_tasks << std::endl;
    std::cout << "  Time:       " << duration.count() << "ms" << std::endl;
    std::cout << "  Throughput: " << (num_tasks * 1000) / (duration.count() + 1) << " tasks/sec" << std::endl;
}

void benchmark_thread_pool(int num_tasks, int num_threads) {
    completed_tasks = 0;
    ThreadPool pool(num_threads);

    auto start = std::chrono::high_resolution_clock::now();

    std::vector<std::future<int>> futures;
    for (int i = 0; i < num_tasks; i++) {
        futures.push_back(pool.submit(compute, 100000));
    }
    for (auto& f : futures) {
        f.get();
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "[Thread pool - " << num_threads << " threads]" << std::endl;
    std::cout << "  Tasks:      " << completed_tasks << std::endl;
    std::cout << "  Time:       " << duration.count() << "ms" << std::endl;
    std::cout << "  Throughput: " << (num_tasks * 1000) / (duration.count() + 1) << " tasks/sec" << std::endl;
}

int main() {
    const int NUM_TASKS = 1000;

    std::cout << "=== Thread Pool Benchmark ===" << std::endl;
    std::cout << "Tasks: " << NUM_TASKS << " (each doing 10000 iterations)" << std::endl;
    std::cout << std::endl;

    benchmark_single_threaded(NUM_TASKS);
    std::cout << std::endl;
    benchmark_thread_pool(NUM_TASKS, 2);
    std::cout << std::endl;
    benchmark_thread_pool(NUM_TASKS, 4);
    std::cout << std::endl;
    benchmark_thread_pool(NUM_TASKS, 8);
    std::cout << std::endl;

    return 0;
}