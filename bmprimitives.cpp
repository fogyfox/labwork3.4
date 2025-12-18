#include <benchmark/benchmark.h>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <semaphore>
#include <barrier>
#include <thread>

// Mutex
std::mutex mtx;

static void BM_Mutex(benchmark::State& state)
{
    for (auto _ : state)
    {
        std::lock_guard<std::mutex> lock(mtx);
        benchmark::DoNotOptimize(1);
    }
}

BENCHMARK(BM_Mutex)->Threads(8);

// Semaphone
std::counting_semaphore<1> sem(1);

static void BM_Semaphore(benchmark::State& state)
{
    for (auto _ : state)
    {
        sem.acquire();
        benchmark::DoNotOptimize(1);
        sem.release();
    }
}

BENCHMARK(BM_Semaphore)->Threads(8);

// Spinlock
std::atomic_flag spinlock = ATOMIC_FLAG_INIT;

inline void spin_lock()
{
    while (spinlock.test_and_set(std::memory_order_acquire));
}

inline void spin_unlock()
{
    spinlock.clear(std::memory_order_release);
}

static void BM_SpinLock(benchmark::State& state)
{
    for (auto _ : state)
    {
        spin_lock();
        benchmark::DoNotOptimize(1);
        spin_unlock();
    }
}

BENCHMARK(BM_SpinLock)->Threads(8);

// Spinwait
std::atomic<bool> busy(false);

static void BM_SpinWait(benchmark::State& state)
{
    for (auto _ : state)
    {
        while (busy.exchange(true));
        benchmark::DoNotOptimize(1);
        busy.store(false);
    }
}

BENCHMARK(BM_SpinWait)->Threads(8);

// Monitor
std::mutex mon_mtx;
std::condition_variable cv;
bool available = true;

static void BM_Monitor(benchmark::State& state)
{
    for (auto _ : state)
    {
        std::unique_lock<std::mutex> lock(mon_mtx);
        cv.wait(lock, [] { return available; });

        available = false;
        benchmark::DoNotOptimize(1);
        available = true;

        lock.unlock();
        cv.notify_one();
    }
}

BENCHMARK(BM_Monitor)->Threads(8);

//Barrier
constexpr int THREADS = 8;
std::barrier sync_point(THREADS);

static void BM_Barrier(benchmark::State& state)
{
    for (auto _ : state)
    {
        sync_point.arrive_and_wait();
        benchmark::DoNotOptimize(1);
    }
}

BENCHMARK(BM_Barrier)->Threads(THREADS);


BENCHMARK_MAIN();