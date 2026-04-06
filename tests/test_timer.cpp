#include <corolib/timer.hpp>
#include <iostream>
#include <cassert>
#include <chrono>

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

TEST(sleep_for_basic) {
    auto start = std::chrono::steady_clock::now();
    
    auto task = []() -> Task<void> {
        co_await sleep_for(std::chrono::milliseconds(50));
        co_return;
    }();
    
    task.start();
    task.get();
    
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    ASSERT(duration.count() >= 50);
}

TEST(sleep_until_basic) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(50);
    
    auto task = [&deadline]() -> Task<void> {
        co_await sleep_until(deadline);
        co_return;
    }();
    
    task.start();
    task.get();
    
    ASSERT(std::chrono::steady_clock::now() >= deadline);
}

TEST(multiple_sleeps) {
    auto task = []() -> Task<int> {
        int count = 0;
        for (int i = 0; i < 5; ++i) {
            co_await sleep_for(std::chrono::milliseconds(10));
            ++count;
        }
        co_return count;
    }();
    
    task.start();
    int result = task.get();
    ASSERT(result == 5);
}

TEST(delay_function) {
    auto start = std::chrono::steady_clock::now();
    
    auto task = []() -> Task<int> {
        co_return co_await delay([]() { return 42; }, std::chrono::milliseconds(50));
    }();
    
    task.start();
    int result = task.get();
    
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    ASSERT(result == 42);
    ASSERT(duration.count() >= 50);
}

TEST(periodic_function) {
    std::atomic<int> counter{0};
    
    auto task = [&counter]() -> Task<void> {
        co_await periodic([&counter]() { ++counter; }, 
                         std::chrono::milliseconds(10), 5);
        co_return;
    }();
    
    task.start();
    task.get();
    
    ASSERT(counter.load() == 5);
}

TEST(retry_success) {
    int attempt = 0;
    auto flaky = [&attempt]() -> int {
        ++attempt;
        if (attempt < 3) {
            throw std::runtime_error("fail");
        }
        return 42;
    };
    
    auto task = [&flaky]() -> Task<int> {
        co_return co_await retry(flaky, 5, std::chrono::milliseconds(10));
    }();
    
    task.start();
    int result = task.get();
    
    ASSERT(result == 42);
    ASSERT(attempt == 3);
}

TEST(retry_failure) {
    int attempt = 0;
    auto always_fail = [&attempt]() -> int {
        ++attempt;
        throw std::runtime_error("always fail");
    };
    
    auto task = [&always_fail]() -> Task<int> {
        co_return co_await retry(always_fail, 3, std::chrono::milliseconds(5));
    }();
    
    task.start();
    
    bool caught = false;
    try {
        task.get();
    } catch (const std::runtime_error&) {
        caught = true;
    }
    
    ASSERT(caught);
    ASSERT(attempt == 3);
}

TEST(retry_with_backoff) {
    int attempt = 0;
    auto flaky = [&attempt]() -> int {
        ++attempt;
        if (attempt < 3) {
            throw std::runtime_error("fail");
        }
        return 100;
    };
    
    auto start = std::chrono::steady_clock::now();
    
    auto task = [&flaky]() -> Task<int> {
        co_return co_await retry_with_backoff(flaky, 5, 
            std::chrono::milliseconds(5), 2.0);
    }();
    
    task.start();
    int result = task.get();
    
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    ASSERT(result == 100);
    // 应该有退避延迟：5ms + 10ms = 15ms
    ASSERT(duration.count() >= 15);
}

TEST(sleep_awaiter_ready) {
    auto awaiter = sleep_for(std::chrono::milliseconds(0));
    ASSERT(awaiter.await_ready());
}

TEST(sleep_awaiter_not_ready) {
    auto awaiter = sleep_for(std::chrono::milliseconds(100));
    ASSERT(!awaiter.await_ready());
}

TEST(timer_manager_instance) {
    auto& instance1 = TimerManager::instance();
    auto& instance2 = TimerManager::instance();
    ASSERT(&instance1 == &instance2);
}

TEST(concurrent_timers) {
    std::atomic<int> completed{0};
    const int num_timers = 10;
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < num_timers; ++i) {
        tasks.push_back([&completed]() -> Task<void> {
            co_await sleep_for(std::chrono::milliseconds(20));
            ++completed;
            co_return;
        }());
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    for (auto& task : tasks) {
        task.get();
    }
    
    ASSERT(completed.load() == num_timers);
}

TEST(timer_accuracy) {
    const int sleep_ms = 100;
    auto start = std::chrono::steady_clock::now();
    
    auto task = [sleep_ms]() -> Task<void> {
        co_await sleep_for(std::chrono::milliseconds(sleep_ms));
        co_return;
    }();
    
    task.start();
    task.get();
    
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    // 允许10ms的误差
    ASSERT(duration.count() >= sleep_ms);
    ASSERT(duration.count() < sleep_ms + 50);
}

int main() {
    std::cout << "=== Timer Module Tests ===" << std::endl;
    
    RUN_TEST(sleep_for_basic);
    RUN_TEST(sleep_until_basic);
    RUN_TEST(multiple_sleeps);
    RUN_TEST(delay_function);
    RUN_TEST(periodic_function);
    RUN_TEST(retry_success);
    RUN_TEST(retry_failure);
    RUN_TEST(retry_with_backoff);
    RUN_TEST(sleep_awaiter_ready);
    RUN_TEST(sleep_awaiter_not_ready);
    RUN_TEST(timer_manager_instance);
    RUN_TEST(concurrent_timers);
    RUN_TEST(timer_accuracy);
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}
