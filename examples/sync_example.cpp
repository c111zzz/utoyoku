#include <corolib/corolib.hpp>
#include <iostream>
#include <vector>

using namespace corolib;

// Mutex示例
Task<void> mutex_example() {
    std::cout << "\n=== Mutex Example ===" << std::endl;
    
    Mutex mutex;
    int shared_value = 0;
    
    auto increment = [&mutex, &shared_value](int id) -> Task<void> {
        co_await mutex.co_lock();
        
        std::cout << "Task " << id << " acquired lock" << std::endl;
        int temp = shared_value;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        shared_value = temp + 1;
        std::cout << "Task " << id << " incremented value to " << shared_value << std::endl;
        
        mutex.unlock();
        co_return;
    };
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < 5; ++i) {
        tasks.push_back(increment(i));
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    for (auto& task : tasks) {
        while (!task.done()) {
            std::this_thread::yield();
        }
    }
    
    std::cout << "Final shared value: " << shared_value << std::endl;
    co_return;
}

// Semaphore示例
Task<void> semaphore_example() {
    std::cout << "\n=== Semaphore Example ===" << std::endl;
    
    Semaphore semaphore(2); // 最多2个并发
    std::atomic<int> concurrent_count{0};
    std::atomic<int> max_concurrent{0};
    
    auto worker = [&semaphore, &concurrent_count, &max_concurrent](int id) -> Task<void> {
        co_await semaphore.acquire();
        
        int current = ++concurrent_count;
        int max = max_concurrent.load();
        while (current > max && !max_concurrent.compare_exchange_weak(max, current)) {}
        
        std::cout << "Worker " << id << " started (concurrent: " << current << ")" << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        
        std::cout << "Worker " << id << " finished" << std::endl;
        --concurrent_count;
        semaphore.release();
        
        co_return;
    };
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < 5; ++i) {
        tasks.push_back(worker(i));
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    
    std::cout << "Max concurrent workers: " << max_concurrent.load() << std::endl;
    co_return;
}

// Event示例
Task<void> event_example() {
    std::cout << "\n=== Event Example ===" << std::endl;
    
    Event event;
    std::atomic<int> completed{0};
    
    auto waiter = [&event, &completed](int id) -> Task<void> {
        std::cout << "Waiter " << id << " waiting for event..." << std::endl;
        co_await event.wait();
        std::cout << "Waiter " << id << " received event!" << std::endl;
        ++completed;
        co_return;
    };
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < 3; ++i) {
        tasks.push_back(waiter(i));
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::cout << "Signaling event..." << std::endl;
    event.signal();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::cout << "Completed waiters: " << completed.load() << std::endl;
    
    // 重置事件并再次使用
    event.reset();
    std::cout << "Event reset. Signaling again..." << std::endl;
    event.signal();
    
    co_return;
}

// Condition Variable示例
Task<void> condition_variable_example() {
    std::cout << "\n=== Condition Variable Example ===" << std::endl;
    
    Mutex mutex;
    ConditionVariable cv;
    bool ready = false;
    int data = 0;
    
    auto producer = [&mutex, &cv, &ready, &data]() -> Task<void> {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        
        co_await mutex.co_lock();
        data = 42;
        ready = true;
        std::cout << "Producer: data ready" << std::endl;
        mutex.unlock();
        
        cv.notify_one();
        co_return;
    };
    
    auto consumer = [&mutex, &cv, &ready, &data]() -> Task<void> {
        co_await mutex.co_lock();
        co_await cv.wait(mutex, [&ready]() { return ready; });
        
        std::cout << "Consumer: received data = " << data << std::endl;
        mutex.unlock();
        co_return;
    };
    
    auto prod_task = producer();
    auto cons_task = consumer();
    
    prod_task.start();
    cons_task.start();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    co_return;
}

// SharedMutex示例
Task<void> shared_mutex_example() {
    std::cout << "\n=== SharedMutex Example ===" << std::endl;
    
    SharedMutex mutex;
    int shared_data = 0;
    
    auto reader = [&mutex, &shared_data](int id) -> Task<void> {
        co_await mutex.co_lock_shared();
        std::cout << "Reader " << id << " reading data: " << shared_data << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        std::cout << "Reader " << id << " done" << std::endl;
        mutex.unlock_shared();
        co_return;
    };
    
    auto writer = [&mutex, &shared_data](int id) -> Task<void> {
        co_await mutex.co_lock();
        std::cout << "Writer " << id << " writing..." << std::endl;
        ++shared_data;
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        std::cout << "Writer " << id << " done, data = " << shared_data << std::endl;
        mutex.unlock();
        co_return;
    };
    
    std::vector<Task<void>> tasks;
    tasks.push_back(reader(1));
    tasks.push_back(reader(2));
    tasks.push_back(writer(1));
    tasks.push_back(reader(3));
    tasks.push_back(writer(2));
    
    for (auto& task : tasks) {
        task.start();
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    std::cout << "Final data: " << shared_data << std::endl;
    
    co_return;
}

// 死锁预防示例
Task<void> deadlock_prevention_example() {
    std::cout << "\n=== Deadlock Prevention Example ===" << std::endl;
    
    Mutex mutex1;
    Mutex mutex2;
    
    // 正确的锁顺序
    auto task1 = [&mutex1, &mutex2]() -> Task<void> {
        co_await mutex1.co_lock();
        std::cout << "Task1 acquired mutex1" << std::endl;
        
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        
        co_await mutex2.co_lock();
        std::cout << "Task1 acquired mutex2" << std::endl;
        
        mutex2.unlock();
        mutex1.unlock();
        std::cout << "Task1 released both mutexes" << std::endl;
        co_return;
    };
    
    // 相同的锁顺序（避免死锁）
    auto task2 = [&mutex1, &mutex2]() -> Task<void> {
        co_await mutex1.co_lock();
        std::cout << "Task2 acquired mutex1" << std::endl;
        
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        
        co_await mutex2.co_lock();
        std::cout << "Task2 acquired mutex2" << std::endl;
        
        mutex2.unlock();
        mutex1.unlock();
        std::cout << "Task2 released both mutexes" << std::endl;
        co_return;
    };
    
    auto t1 = task1();
    auto t2 = task2();
    
    t1.start();
    t2.start();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    std::cout << "No deadlock occurred!" << std::endl;
    
    co_return;
}

int main() {
    std::cout << "=== Synchronization Primitives Examples ===" << std::endl;
    
    // Mutex示例
    auto task1 = mutex_example();
    task1.get();
    
    // Semaphore示例
    auto task2 = semaphore_example();
    task2.get();
    
    // Event示例
    auto task3 = event_example();
    task3.get();
    
    // Condition Variable示例
    auto task4 = condition_variable_example();
    task4.get();
    
    // SharedMutex示例
    auto task5 = shared_mutex_example();
    task5.get();
    
    // 死锁预防示例
    auto task6 = deadlock_prevention_example();
    task6.get();
    
    std::cout << "\nAll synchronization examples completed!" << std::endl;
    return 0;
}
