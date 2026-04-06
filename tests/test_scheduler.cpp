#include <corolib/scheduler.hpp>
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

TEST(inline_scheduler) {
    InlineScheduler scheduler;
    
    bool executed = false;
    scheduler.schedule([&executed]() {
        executed = true;
    });
    
    ASSERT(executed);
    ASSERT(scheduler.in_scheduler_thread());
}

TEST(thread_pool_scheduler) {
    ThreadPoolScheduler scheduler(2);
    
    std::atomic<int> counter{0};
    const int num_tasks = 10;
    
    for (int i = 0; i < num_tasks; ++i) {
        scheduler.schedule([&counter]() {
            ++counter;
        });
    }
    
    // 等待任务完成
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    ASSERT(counter.load() == num_tasks);
    ASSERT(scheduler.thread_count() == 2);
}

TEST(single_thread_scheduler) {
    SingleThreadScheduler scheduler;
    
    std::atomic<int> counter{0};
    
    for (int i = 0; i < 5; ++i) {
        scheduler.schedule([&counter]() {
            ++counter;
        });
    }
    
    // 运行调度器
    std::thread t([&scheduler]() {
        scheduler.run_for(std::chrono::milliseconds(100));
    });
    
    t.join();
    
    ASSERT(counter.load() == 5);
}

TEST(scheduler_stop) {
    ThreadPoolScheduler scheduler(2);
    
    scheduler.stop();
    
    // 停止后提交的任务不应该执行
    bool executed = false;
    scheduler.schedule([&executed]() {
        executed = true;
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ASSERT(!executed);
}

TEST(schedule_coroutine_handle) {
    ThreadPoolScheduler scheduler(1);
    
    auto task = []() -> Task<int> {
        co_return 42;
    }();
    
    scheduler.schedule(task.handle());
    
    // 等待任务完成
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    ASSERT(task.done());
}

TEST(schedule_to_awaiter) {
    ThreadPoolScheduler scheduler(1);
    
    auto task = [&scheduler]() -> Task<int> {
        co_await schedule_to(scheduler);
        co_return 100;
    }();
    
    scheduler.schedule(task.handle());
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    ASSERT(task.done());
}

TEST(current_scheduler) {
    // 初始应该为nullptr
    ASSERT(Scheduler::current() == nullptr);
    
    InlineScheduler scheduler;
    Scheduler::set_current(&scheduler);
    
    ASSERT(Scheduler::current() == &scheduler);
    
    // 重置
    Scheduler::set_current(nullptr);
    ASSERT(Scheduler::current() == nullptr);
}

TEST(single_thread_pending_tasks) {
    SingleThreadScheduler scheduler;
    
    ASSERT(scheduler.pending_task_count() == 0);
    
    scheduler.schedule([]() {});
    ASSERT(scheduler.pending_task_count() == 1);
    
    scheduler.run_once();
    ASSERT(scheduler.pending_task_count() == 0);
}

TEST(thread_pool_concurrent_execution) {
    ThreadPoolScheduler scheduler(4);
    
    std::atomic<int> concurrent{0};
    std::atomic<int> max_concurrent{0};
    
    for (int i = 0; i < 20; ++i) {
        scheduler.schedule([&concurrent, &max_concurrent]() {
            int current = ++concurrent;
            int max = max_concurrent.load();
            while (current > max && !max_concurrent.compare_exchange_weak(max, current)) {}
            
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            --concurrent;
        });
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    ASSERT(max_concurrent.load() > 1); // 应该有多线程并发
}

int main() {
    std::cout << "=== Scheduler Module Tests ===" << std::endl;
    
    RUN_TEST(inline_scheduler);
    RUN_TEST(thread_pool_scheduler);
    RUN_TEST(single_thread_scheduler);
    RUN_TEST(scheduler_stop);
    RUN_TEST(schedule_coroutine_handle);
    RUN_TEST(schedule_to_awaiter);
    RUN_TEST(current_scheduler);
    RUN_TEST(single_thread_pending_tasks);
    RUN_TEST(thread_pool_concurrent_execution);
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}
