#include <corolib/corolib.hpp>
#include <iostream>
#include <chrono>

using namespace corolib;

// 模拟工作负载
Task<int> do_work(int id, int duration_ms) {
    std::cout << "[Thread " << std::this_thread::get_id() << "] Starting work " << id << std::endl;
    
    // 模拟工作
    std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));
    
    std::cout << "[Thread " << std::this_thread::get_id() << "] Finished work " << id << std::endl;
    co_return id * 10;
}

// 使用线程池调度器的示例
void thread_pool_example() {
    std::cout << "\n=== Thread Pool Scheduler Example ===" << std::endl;
    
    ThreadPoolScheduler scheduler(4); // 4个线程的线程池
    
    std::vector<Task<int>> tasks;
    for (int i = 0; i < 10; ++i) {
        tasks.push_back(do_work(i, 100));
    }
    
    // 提交所有任务到线程池
    for (auto& task : tasks) {
        scheduler.schedule(task.handle());
    }
    
    // 等待所有任务完成
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    std::cout << "All tasks completed!" << std::endl;
}

// 使用单线程调度器的示例
void single_thread_example() {
    std::cout << "\n=== Single Thread Scheduler Example ===" << std::endl;
    
    SingleThreadScheduler scheduler;
    
    // 提交一些任务
    for (int i = 0; i < 5; ++i) {
        scheduler.schedule([i]() {
            std::cout << "Task " << i << " executed on thread " 
                      << std::this_thread::get_id() << std::endl;
        });
    }
    
    // 运行调度器一段时间
    scheduler.run_for(std::chrono::milliseconds(500));
    
    std::cout << "Single thread scheduler finished!" << std::endl;
}

// 任务切换示例
Task<void> switching_scheduler(ThreadPoolScheduler& pool, SingleThreadScheduler& single) {
    std::cout << "\n=== Scheduler Switching Example ===" << std::endl;
    
    std::cout << "Starting on thread: " << std::this_thread::get_id() << std::endl;
    
    // 切换到线程池
    co_await schedule_to(pool);
    std::cout << "After switching to thread pool: " << std::this_thread::get_id() << std::endl;
    
    // 做一些工作
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // 切换回单线程调度器
    co_await schedule_to(single);
    std::cout << "After switching to single thread: " << std::this_thread::get_id() << std::endl;
    
    co_return;
}

// 嵌套任务示例
Task<int> nested_task(int level, ThreadPoolScheduler& scheduler) {
    std::cout << "Nested task level " << level << " on thread " 
              << std::this_thread::get_id() << std::endl;
    
    if (level > 0) {
        auto inner = nested_task(level - 1, scheduler);
        scheduler.schedule(inner.handle());
        auto result = co_await inner;
        co_return result + level;
    }
    
    co_return level;
}

// 调度器性能测试
void performance_test() {
    std::cout << "\n=== Performance Test ===" << std::endl;
    
    const int num_tasks = 1000;
    ThreadPoolScheduler scheduler(std::thread::hardware_concurrency());
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<Task<int>> tasks;
    for (int i = 0; i < num_tasks; ++i) {
        tasks.push_back(make_task(i));
    }
    
    for (auto& task : tasks) {
        scheduler.schedule(task.handle());
    }
    
    // 等待所有任务完成
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Scheduled " << num_tasks << " tasks in " << duration.count() << " ms" << std::endl;
}

int main() {
    std::cout << "Main thread ID: " << std::this_thread::get_id() << std::endl;
    
    // 内联调度器示例
    std::cout << "=== Inline Scheduler Example ===" << std::endl;
    InlineScheduler inline_scheduler;
    inline_scheduler.schedule([]() {
        std::cout << "Inline task executed immediately" << std::endl;
    });
    
    // 线程池示例
    thread_pool_example();
    
    // 单线程调度器示例
    single_thread_example();
    
    // 调度器切换示例
    {
        ThreadPoolScheduler pool(2);
        SingleThreadScheduler single;
        
        auto task = switching_scheduler(pool, single);
        pool.schedule(task.handle());
        
        // 运行单线程调度器
        std::thread single_thread([&single]() {
            single.run_for(std::chrono::seconds(2));
        });
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
        single.stop();
        single_thread.join();
    }
    
    // 嵌套任务示例
    std::cout << "\n=== Nested Tasks Example ===" << std::endl;
    {
        ThreadPoolScheduler pool(2);
        auto task = nested_task(3, pool);
        pool.schedule(task.handle());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    
    // 性能测试
    performance_test();
    
    std::cout << "\nAll scheduler examples completed!" << std::endl;
    return 0;
}
