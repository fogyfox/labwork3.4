#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <chrono>
#include <semaphore>
#include <atomic>
#include <random>

using namespace std;

const int N = 5; // Количество философов
const int MAX_MEALS = 3; // Каждый философ поест MAX_MEALS раз

class DiningPhilosophers {
private:
    vector<mutex> forks; // 5 вилок
    counting_semaphore<4> room; // Одновременно могут есть не более 4 философов
    mutex cout_mutex; // Для синхронизации вывода
    atomic<int> total_meals{0}; // Счетчик всех приемов пищи
    
public:
    DiningPhilosophers() : forks(N), room(4) {}
    
    void think(int id) {
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "Philosopher " << id << " is thinking\n";
        }
        this_thread::sleep_for(chrono::milliseconds(100 + rand() % 500));
    }
    
    void eat(int id) {
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "Philosopher " << id << " is eating\n";
        }
        this_thread::sleep_for(chrono::milliseconds(100 + rand() % 500));
    }
    
    void philosopher(int id) {
        int meals_eaten = 0;
        
        while (meals_eaten < MAX_MEALS) {
            think(id);
            
            // Запрашиваем место за столом
            room.acquire();
            
            // Берем вилки в правильном порядке
            int left = id;
            int right = (id + 1) % N;
            
            // Всегда берем сначала вилку с меньшим номером
            if (id == N - 1) {
                // Последний философ берет сначала правую вилку
                forks[right].lock();
                forks[left].lock();
            } else {
                forks[left].lock();
                forks[right].lock();
            }
            
            eat(id);
            
            // Освобождаем вилки в обратном порядке
            if (id == N - 1) {
                forks[left].unlock();
                forks[right].unlock();
            } else {
                forks[right].unlock();
                forks[left].unlock();
            }
            
            room.release();
            
            meals_eaten++;
            total_meals++;
        }
        
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "Philosopher " << id << " finished after " 
                 << meals_eaten << " meals\n";
        }
    }
    
    int getTotalMeals() const {
        return total_meals.load();
    }
};

int main() {
    // Инициализация генератора случайных чисел
    srand(static_cast<unsigned>(time(nullptr)));
    
    DiningPhilosophers dp;
    vector<thread> philosophers;
    
    cout << "Each philosopher will eat " << MAX_MEALS << " times\n\n";
    
    // Создаем потоки для философов
    for (int i = 0; i < N; ++i) {
        philosophers.emplace_back(&DiningPhilosophers::philosopher, &dp, i);
    }
    
    // Ждем завершения всех потоков
    for (auto& p : philosophers) {
        p.join();
    }
    
    cout << "Total meals eaten: " << dp.getTotalMeals() << endl;
    cout << "Expected total: " << N * MAX_MEALS << endl;
    
    return 0;
}