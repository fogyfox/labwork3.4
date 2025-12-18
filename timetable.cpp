#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <random>
#include <chrono>
#include <atomic>

using namespace std;


struct Schedule {
    string name; // ФИО преподавателя
    int week; // номер недели
    int day; // день недели
    int startHour; // время начала пары
    int duration; // длительность пары
};

// Генерация случайного расписания 
Schedule generateRandomSchedule(const vector<string>& teachers) {
    static thread_local mt19937 gen(random_device{}());
    uniform_int_distribution<int> teacherDist(0, teachers.size()-1);
    uniform_int_distribution<int> weekDist(1, 52);
    uniform_int_distribution<int> dayDist(1, 7);
    uniform_int_distribution<int> startDist(8, 18); // пары 8-18 часов
    uniform_int_distribution<int> durDist(1, 3);

    return { teachers[teacherDist(gen)], weekDist(gen), dayDist(gen), startDist(gen), durDist(gen) };
}

// Последовательная обработка 
int countHoursSequential(const vector<Schedule>& data, const string& teacher, int week) {
    int total = 0;
    for (const auto& s : data) {
        if (s.name == teacher && s.week == week) {
            total += s.duration;
        }
    }
    return total;
}

// Многопоточная обработка 
int countHoursParallel(const vector<Schedule>& data, const string& teacher, int week, int numThreads) {
    atomic<int> total{0};
    size_t chunk = data.size() / numThreads;
    vector<thread> threads;

    auto worker = [&](size_t start, size_t end) {
        int localTotal = 0;
        for (size_t i = start; i < end; ++i) {
            if (data[i].name == teacher && data[i].week == week) {
                localTotal += data[i].duration;
            }
        }
        total += localTotal;
    };

    for (int i = 0; i < numThreads; ++i) {
        size_t start = i * chunk;
        size_t end = (i == numThreads-1) ? data.size() : start + chunk;
        threads.emplace_back(worker, start, end);
    }

    for (auto& t : threads) t.join();
    return total.load();
}


int main() {
    size_t dataSize = 10000; // размер массива данных
    int numThreads = 8; // количество потоков
    string teacherName = "Иванов И.И.";
    int targetWeek = 12;

    // Возможные преподаватели
    vector<string> teachers = { "Иванов И.И.", "Петров П.П.", "Сидоров С.С.", "Кузнецов К.К." };

    // Генерация данных
    vector<Schedule> data(dataSize);
    for (size_t i = 0; i < dataSize; ++i) {
        data[i] = generateRandomSchedule(teachers);
    }

    // Последовательная обработка
    auto start = chrono::high_resolution_clock::now();
    int hoursSeq = countHoursSequential(data, teacherName, targetWeek);
    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double> durationSeq = end - start;
    cout << "Последовательная обработка: " << hoursSeq << " hours, time: " << durationSeq.count() << "s" << endl;

    //Многопоточная обработка 
    start = chrono::high_resolution_clock::now();
    int hoursPar = countHoursParallel(data, teacherName, targetWeek, numThreads);
    end = chrono::high_resolution_clock::now();
    chrono::duration<double> durationPar = end - start;
    cout << "Многопоточная обработка (" << numThreads << " threads): " << hoursPar << " hours, time: " << durationPar.count() << "s" << endl;

    return 0;
}
