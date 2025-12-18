#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <random>
#include <chrono>
#include <semaphore>
#include <barrier>

using namespace std;

// Значения
constexpr int THREAD_COUNT = 8;
constexpr int ITERATIONS   = 1'000'000;

// Stopwatch
using Clock = chrono::high_resolution_clock;

#define STOPWATCH(name, code)                                    \
    do{                                                               \
        auto start = Clock::now();                                  \
        code;                                                        \
        auto end = Clock::now();                                    \
        cout << name << " time: "                                   \
             << chrono::duration_cast<chrono::milliseconds>(end - start).count() \
             << " ms\n";                                            \
    }while(0)

// Munex (Блокировка доступа к крит. секции)
mutex mtx;
int shared_counter = 0;

void mutex_worker()
{
    for (int i = 0; i < ITERATIONS; ++i)
    {
        lock_guard<mutex> lock(mtx); // Захватывает мьютекс
        ++shared_counter; // Критическая секция
        // lock_guard автоматически освобождает мьютекс при выходе из области видимости
    }
}

// Semaphone (Счётчик разрешений)
counting_semaphore<1> sem(1);

void semaphore_worker()
{
    for (int i = 0; i < ITERATIONS; ++i)
    {
        sem.acquire();// Ждет, пока семафор не станет доступным (-)
        ++shared_counter;
        sem.release(); // Освобождает семафор (+)
    }
}

// Barrier
barrier sync_point(THREAD_COUNT);

void barrier_worker()
{
    for (int i = 0; i < ITERATIONS; ++i)
    {
        sync_point.arrive_and_wait(); // Ждет, пока все потоки не дойдут до этой точки
        ++shared_counter;
    }
}

// Spinlock (Постоянно опрашивает состояние блокировки в цикле)
atomic_flag spinlock = ATOMIC_FLAG_INIT;

inline void spin_lock()
{
    while (spinlock.test_and_set(memory_order_acquire));
}

inline void spin_unlock()
{
    spinlock.clear(memory_order_release);
}

void spinlock_worker()
{
    for (int i = 0; i < ITERATIONS; ++i)
    {
        spin_lock();
        ++shared_counter;
        spin_unlock();
    }
}

// Spinwait (Использует атомарную операцию exchange для захвата доступа.)
atomic<bool> busy(false); 

void spinwait_worker()
{
    for (int i = 0; i < ITERATIONS; ++i)
    {
        while (busy.exchange(true, memory_order_acquire)); // Обмен с ожиданием
        ++shared_counter;
        busy.store(false, memory_order_release); // Освобождение
    }
}

// Monitor (Поток ждет сигнала, а не опрашивает)
mutex mon_mtx;
condition_variable cv;
bool available = true;

void monitor_worker()
{
    for (int i = 0; i < ITERATIONS; ++i)
    {
        unique_lock<mutex> lock(mon_mtx);
        cv.wait(lock, [] { return available; }); // Условие

        available = false; // Захватывает ресурс
        ++shared_counter; // Критическая секция
        available = true; // Освобождает ресурс

        lock.unlock(); // Разблокировка мьютекса
        cv.notify_one(); // Уведомление одного ожидающего потока
    }
}

//Runner
template<typename Func>
void run(Func func)
{
    vector<thread> threads;
    threads.reserve(THREAD_COUNT);

    for (int i = 0; i < THREAD_COUNT; ++i)
        threads.emplace_back(func); // Каждый поток выполняет функцию func

    for (auto& t : threads)
        t.join();
}

int main()
{
    cout << "Threads: " << THREAD_COUNT << ", Iterations per thread: " << ITERATIONS << "\n\n";

    shared_counter = 0;
    STOPWATCH("Mutex", run(mutex_worker));

    shared_counter = 0;
    STOPWATCH("Semaphore", run(semaphore_worker));

    shared_counter = 0;
    STOPWATCH("SpinLock", run(spinlock_worker));

    shared_counter = 0;
    STOPWATCH("SpinWait", run(spinwait_worker));

    shared_counter = 0;
    STOPWATCH("Monitor", run(monitor_worker));

    shared_counter = 0;
    STOPWATCH("Barrier", run(barrier_worker));
    return 0;
}
