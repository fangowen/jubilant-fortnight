# C++ Thread Pool

A thread pool implementation from scratch in C++17 using standard library
primitives. Built to understand concurrency fundamentals and measure real
performance characteristics under different workloads.

## How it works

A fixed number of worker threads are created at startup and sit idle waiting
for work. Tasks are submitted to a shared queue. Worker threads compete to
grab tasks, execute them, and return results via `std::future`. When the pool
is destroyed it drains remaining tasks before joining all threads.

```
Submit task → Task Queue → Worker Thread → std::future result
                ↑
         mutex + condition_variable
         protect queue access
```

## Architecture

```
include/
  thread_pool.h     — class declaration + submit template
src/
  thread_pool.cpp   — constructor, destructor, worker loop
  main.cpp          — benchmark driver
Makefile
```

## Key implementation details

**Worker loop** — each thread blocks on a condition variable until either
a task is available or the pool is stopping. Uses a lambda predicate to
handle spurious wakeups:
```cpp
condition_.wait(lock, [this] {
    return stop_ || !tasks_.empty();
});
```

**Task submission** — `submit()` is a variadic template that accepts any
callable with any arguments. Wraps it in a `std::packaged_task` and returns
a `std::future` so callers can retrieve results:
```cpp
std::future<int> result = pool.submit(add, 1, 2);
int value = result.get(); // blocks until complete
```

**Graceful shutdown** — destructor sets `stop_` flag, calls `notify_all()`
to wake sleeping threads, then joins each thread. Workers drain remaining
tasks before exiting.

## Build

```bash
make
./thread-pool
```

Requires C++17 and pthreads. Tested on macOS (Apple Clang 17).

## Benchmark results

Workload: 1000 tasks, each performing 1,000,000 iterations of compute work.
Measured on Apple M-series (12 cores).

| Configuration     | Time  | Throughput      | Speedup |
|-------------------|-------|-----------------|---------|
| Single threaded   | 73ms  | 13,513 tasks/s  | 1x      |
| 2 worker threads  | 28ms  | 34,482 tasks/s  | 2.6x    |
| 4 worker threads  | 13ms  | 71,428 tasks/s  | 5.3x    |
| 8 worker threads  | 7ms   | 125,000 tasks/s | 9.2x    |

**Key finding:** with fine-grained tasks (10,000 iterations), 8 threads
underperformed 4 threads due to lock contention on the task queue. Mutex
overhead dominates when tasks are too short. With heavier tasks (1,000,000
iterations), 8 threads achieved the best throughput as work time eclipses
synchronization cost.

Optimal thread count is not simply "number of cores" — it depends on the
ratio of task work time to synchronization overhead.

## Concepts demonstrated

- `std::mutex` and `std::unique_lock` for queue protection
- `std::condition_variable` for efficient thread sleeping and waking
- `std::future` and `std::packaged_task` for returning results
- Variadic templates for accepting any callable
- RAII resource management via constructor/destructor
- Producer-consumer pattern
- Lock contention analysis and performance benchmarking

## What I would add next

- Work stealing queue to reduce contention between threads
- Dynamic thread count scaling based on queue depth
- Task priorities via `std::priority_queue`
- Maximum queue size with backpressure on `submit`
- Per-thread performance counters
