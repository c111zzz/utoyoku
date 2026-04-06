#include <corolib/sync.hpp>
#include <iostream>
#include <cassert>
#include <atomic>

using namespace corolib;

#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    std::cout << "Running " << #name << "... "; \
    test_##name(); \
    std::cout << "PASSED" << std::endl; \
} while(0)
#define ASSERT(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAILED: " << #cond << " at line " << __LINE__ << std::endl; \
        std::exit(1); \
    } \
} while(0)

TEST(mutex_basic) {
    Mutex mutex;
    ASSERT(!mutex.is_locked());
    
    mutex.co_lock();
    ASSERT(mutex.is_locked());
    
    mutex.unlock();
    ASSERT(!mutex.is_locked());
}

TEST(mutex_try_lock) {
    Mutex mutex;
    ASSERT(mutex.try_lock());
    ASSERT(mutex.is_locked());
    ASSERT(!mutex.try_lock()); // 已经被锁定
    
    mutex.unlock();
}

TEST(semaphore_basic) {
    Semaphore sem(2);
    ASSERT(sem.count() == 2);
    
    ASSERT(sem.try_acquire());
    ASSERT(sem.count() == 1);
    
    ASSERT(sem.try_acquire());
    ASSERT(sem.count() == 0);
    
    ASSERT(!sem.try_acquire()); // 没有可用资源
    
    sem.release();
    ASSERT(sem.count() == 1);
}

TEST(event_basic) {
    Event event;
    ASSERT(!event.is_signaled());
    
    event.signal();
    ASSERT(event.is_signaled());
    
    event.reset();
    ASSERT(!event.is_signaled());
}

TEST(event_multiple_waiters) {
    Event event;
    std::atomic<int> signaled_count{0};
    
    auto waiter = [&event, &signaled_count]() -> Task<void> {
        co_await event.wait();
        ++signaled_count;
        co_return;
    };
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < 5; ++i) {
        tasks.push_back(waiter());
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    ASSERT(signaled_count.load() == 0);
    
    event.signal();
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    ASSERT(signaled_count.load() == 5);
}

TEST(shared_mutex_basic) {
    SharedMutex mutex;
    
    // 获取共享锁
    mutex.co_lock_shared();
    ASSERT(!mutex.try_lock()); // 共享锁存在时不能获取独占锁
    mutex.unlock_shared();
    
    // 获取独占锁
    mutex.co_lock();
    ASSERT(!mutex.try_lock_shared()); // 独占锁存在时不能获取共享锁
    mutex.unlock();
}

TEST(lock_guard_basic) {
    Mutex mutex;
    LockGuard guard(mutex);
    
    ASSERT(!guard.owns_lock());
    
    auto lock_task = [&guard]() -> Task<void> {
        co_await guard.lock();
        co_return;
    };
    
    auto task = lock_task();
    task.start();
    
    while (!task.done()) {
        std::this_thread::yield();
    }
    
    ASSERT(guard.owns_lock());
    
    guard.unlock();
    ASSERT(!guard.owns_lock());
}

TEST(mutex_contention) {
    Mutex mutex;
    std::atomic<int> counter{0};
    const int num_tasks = 10;
    
    auto incrementer = [&mutex, &counter]() -> Task<void> {
        co_await mutex.co_lock();
        int temp = counter.load();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        counter.store(temp + 1);
        mutex.unlock();
        co_return;
    };
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < num_tasks; ++i) {
        tasks.push_back(incrementer());
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    for (auto& task : tasks) {
        while (!task.done()) {
            std::this_thread::yield();
        }
    }
    
    ASSERT(counter.load() == num_tasks);
}

TEST(semaphore_limit_concurrency) {
    Semaphore sem(2);
    std::atomic<int> concurrent{0};
    std::atomic<int> max_concurrent{0};
    const int num_tasks = 10;
    
    auto worker = [&sem, &concurrent, &max_concurrent]() -> Task<void> {
        co_await sem.acquire();
        int current = ++concurrent;
        int max = max_concurrent.load();
        while (current > max && !max_concurrent.compare_exchange_weak(max, current)) {}
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        --concurrent;
        sem.release();
        co_return;
    };
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < num_tasks; ++i) {
        tasks.push_back(worker());
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    for (auto& task : tasks) {
        while (!task.done()) {
            std::this_thread::yield();
        }
    }
    
    ASSERT(max_concurrent.load() <= 2);
}

TEST(condition_variable_basic) {
    Mutex mutex;
    ConditionVariable cv;
    bool ready = false;
    
    auto producer = [&mutex, &cv, &ready]() -> Task<void> {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        co_await mutex.co_lock();
        ready = true;
        mutex.unlock();
        cv.notify_one();
        co_return;
    };
    
    auto consumer = [&mutex, &cv, &ready]() -> Task<void> {
        co_await mutex.co_lock();
        co_await cv.wait(mutex, [&ready]() { return ready; });
        ASSERT(ready);
        mutex.unlock();
        co_return;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    while (!cons.done()) {
        std::this_thread::yield();
    }
}

int main() {
    std::cout << "=== Sync Module Tests ===" << std::endl;
    
    RUN_TEST(mutex_basic);
    RUN_TEST(mutex_try_lock);
    RUN_TEST(semaphore_basic);
    RUN_TEST(event_basic);
    RUN_TEST(event_multiple_waiters);
    RUN_TEST(shared_mutex_basic);
    RUN_TEST(lock_guard_basic);
    RUN_TEST(mutex_contention);
    RUN_TEST(semaphore_limit_concurrency);
    RUN_TEST(condition_variable_basic);
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}
