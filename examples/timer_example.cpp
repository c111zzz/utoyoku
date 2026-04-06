#include <corolib/corolib.hpp>
#include <iostream>
#include <chrono>

using namespace corolib;

// 基础睡眠示例
Task<void> basic_sleep_example() {
    std::cout << "\n=== Basic Sleep Example ===" << std::endl;
    
    auto start = std::chrono::steady_clock::now();
    std::cout << "Starting sleep..." << std::endl;
    
    co_await sleep_for(std::chrono::milliseconds(100));
    
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Slept for " << duration.count() << " ms" << std::endl;
    
    co_return;
}

// 多个定时任务示例
Task<void> multiple_timers_example() {
    std::cout << "\n=== Multiple Timers Example ===" << std::endl;
    
    auto task1 = []() -> Task<void> {
        co_await sleep_for(std::chrono::milliseconds(50));
        std::cout << "Task 1 completed after 50ms" << std::endl;
        co_return;
    };
    
    auto task2 = []() -> Task<void> {
        co_await sleep_for(std::chrono::milliseconds(100));
        std::cout << "Task 2 completed after 100ms" << std::endl;
        co_return;
    };
    
    auto task3 = []() -> Task<void> {
        co_await sleep_for(std::chrono::milliseconds(150));
        std::cout << "Task 3 completed after 150ms" << std::endl;
        co_return;
    };
    
    auto t1 = task1();
    auto t2 = task2();
    auto t3 = task3();
    
    t1.start();
    t2.start();
    t3.start();
    
    // 等待所有任务完成
    while (!t1.done() || !t2.done() || !t3.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

// 周期性任务示例
Task<void> periodic_task_example() {
    std::cout << "\n=== Periodic Task Example ===" << std::endl;
    
    int counter = 0;
    auto periodic = [&counter]() -> Task<void> {
        for (int i = 0; i < 5; ++i) {
            co_await sleep_for(std::chrono::milliseconds(50));
            std::cout << "Periodic tick " << ++counter << std::endl;
        }
        co_return;
    };
    
    auto task = periodic();
    task.start();
    
    while (!task.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

// 延迟执行示例
Task<void> delayed_execution_example() {
    std::cout << "\n=== Delayed Execution Example ===" << std::endl;
    
    auto delayed_task = []() -> Task<int> {
        std::cout << "Task started, waiting..." << std::endl;
        co_await sleep_for(std::chrono::milliseconds(100));
        std::cout << "Task resuming..." << std::endl;
        co_return 42;
    };
    
    auto task = delayed_task();
    task.start();
    
    auto result = task.get();
    std::cout << "Delayed task result: " << result << std::endl;
    
    co_return;
}

// 重试机制示例
Task<void> retry_example() {
    std::cout << "\n=== Retry Example ===" << std::endl;
    
    int attempt = 0;
    auto flaky_operation = [&attempt]() -> int {
        ++attempt;
        std::cout << "Attempt " << attempt << std::endl;
        if (attempt < 3) {
            throw std::runtime_error("Temporary failure");
        }
        return 42;
    };
    
    try {
        auto result = co_await retry(flaky_operation, 5, std::chrono::milliseconds(50));
        std::cout << "Success! Result: " << result << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Failed after retries: " << e.what() << std::endl;
    }
    
    co_return;
}

// 指数退避重试示例
Task<void> retry_with_backoff_example() {
    std::cout << "\n=== Retry with Backoff Example ===" << std::endl;
    
    int attempt = 0;
    auto flaky_operation = [&attempt]() -> int {
        ++attempt;
        std::cout << "Attempt " << attempt << " at " 
                  << std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::steady_clock::now().time_since_epoch()).count() 
                  << std::endl;
        if (attempt < 4) {
            throw std::runtime_error("Temporary failure");
        }
        return 100;
    };
    
    auto start = std::chrono::steady_clock::now();
    
    try {
        auto result = co_await retry_with_backoff(
            flaky_operation, 5, std::chrono::milliseconds(10), 2.0);
        
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "Success! Result: " << result << std::endl;
        std::cout << "Total time: " << duration.count() << " ms" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Failed: " << e.what() << std::endl;
    }
    
    co_return;
}

// 定时器管理器示例
Task<void> timer_manager_example() {
    std::cout << "\n=== Timer Manager Example ===" << std::endl;
    
    auto& timer_manager = TimerManager::instance();
    
    auto task1 = []() -> Task<void> {
        co_await sleep_for_managed(std::chrono::milliseconds(50));
        std::cout << "Timer 1 fired" << std::endl;
        co_return;
    }();
    
    auto task2 = []() -> Task<void> {
        co_await sleep_for_managed(std::chrono::milliseconds(100));
        std::cout << "Timer 2 fired" << std::endl;
        co_return;
    }();
    
    auto task3 = []() -> Task<void> {
        co_await sleep_for_managed(std::chrono::milliseconds(150));
        std::cout << "Timer 3 fired" << std::endl;
        co_return;
    }();
    
    task1.start();
    task2.start();
    task3.start();
    
    // 等待所有定时器触发
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    
    std::cout << "All timers completed" << std::endl;
    
    co_return;
}

// 超时示例
Task<void> timeout_example() {
    std::cout << "\n=== Timeout Example ===" << std::endl;
    
    auto slow_operation = []() -> Task<int> {
        co_await sleep_for(std::chrono::milliseconds(200));
        co_return 42;
    }();
    
    auto fast_operation = []() -> Task<int> {
        co_await sleep_for(std::chrono::milliseconds(50));
        co_return 100;
    }();
    
    // 快速操作应该成功
    try {
        auto result = co_await with_timeout(fast_operation, std::chrono::milliseconds(100));
        std::cout << "Fast operation completed: " << result << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Fast operation timed out: " << e.what() << std::endl;
    }
    
    // 慢操作应该超时
    try {
        auto result = co_await with_timeout(slow_operation, std::chrono::milliseconds(100));
        std::cout << "Slow operation completed: " << result << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Slow operation timed out as expected" << std::endl;
    }
    
    co_return;
}

// 性能测试
Task<void> timer_performance_test() {
    std::cout << "\n=== Timer Performance Test ===" << std::endl;
    
    const int num_timers = 100;
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<Task<void>> tasks;
    for (int i = 0; i < num_timers; ++i) {
        tasks.push_back([]() -> Task<void> {
            co_await sleep_for(std::chrono::milliseconds(10));
            co_return;
        }());
    }
    
    for (auto& task : tasks) {
        task.start();
    }
    
    // 等待所有任务完成
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Scheduled " << num_timers << " timers in " << duration.count() << " ms" << std::endl;
    
    co_return;
}

int main() {
    std::cout << "=== Timer Examples ===" << std::endl;
    
    auto task1 = basic_sleep_example();
    task1.get();
    
    auto task2 = multiple_timers_example();
    task2.get();
    
    auto task3 = periodic_task_example();
    task3.get();
    
    auto task4 = delayed_execution_example();
    task4.get();
    
    auto task5 = retry_example();
    task5.get();
    
    auto task6 = retry_with_backoff_example();
    task6.get();
    
    auto task7 = timer_manager_example();
    task7.get();
    
    auto task8 = timeout_example();
    task8.get();
    
    auto task9 = timer_performance_test();
    task9.get();
    
    std::cout << "\nAll timer examples completed!" << std::endl;
    return 0;
}
