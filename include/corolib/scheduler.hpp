#pragma once

#include "base.hpp"
#include "task.hpp"
#include <queue>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <functional>
#include <atomic>
#include <chrono>

namespace corolib {

// 可调度任务接口
class Schedulable {
public:
    virtual ~Schedulable() = default;
    virtual void resume() = 0;
    virtual bool done() const = 0;
    virtual std::coroutine_handle<> handle() const = 0;
};

// 调度器基类
class Scheduler {
public:
    virtual ~Scheduler() = default;
    
    // 提交任务
    virtual void schedule(std::coroutine_handle<> handle) = 0;
    virtual void schedule(std::function<void()> task) = 0;
    
    // 运行调度器
    virtual void run() = 0;
    virtual void stop() = 0;
    
    // 检查是否在调度器线程中
    virtual bool in_scheduler_thread() const = 0;
    
    // 获取当前调度器
    static Scheduler* current() noexcept;
    static void set_current(Scheduler* scheduler) noexcept;
};

// 简单的内联调度器（立即执行）
class InlineScheduler : public Scheduler {
public:
    void schedule(std::coroutine_handle<> handle) override {
        if (handle && !handle.done()) {
            handle.resume();
        }
    }
    
    void schedule(std::function<void()> task) override {
        task();
    }
    
    void run() override {}
    void stop() override {}
    
    bool in_scheduler_thread() const override { return true; }
};

// 线程池调度器
class ThreadPoolScheduler : public Scheduler {
public:
    explicit ThreadPoolScheduler(size_t num_threads = std::thread::hardware_concurrency())
        : stop_flag_(false) {
        for (size_t i = 0; i < num_threads; ++i) {
            workers_.emplace_back([this] { worker_loop(); });
        }
    }
    
    ~ThreadPoolScheduler() {
        stop();
        for (auto& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
    
    void schedule(std::coroutine_handle<> handle) override {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (stop_flag_) return;
            tasks_.push([handle]() mutable {
                if (handle && !handle.done()) {
                    handle.resume();
                }
            });
        }
        condition_.notify_one();
    }
    
    void schedule(std::function<void()> task) override {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (stop_flag_) return;
            tasks_.push(std::move(task));
        }
        condition_.notify_one();
    }
    
    void run() override {
        worker_loop();
    }
    
    void stop() override {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            stop_flag_ = true;
        }
        condition_.notify_all();
    }
    
    bool in_scheduler_thread() const override {
        auto id = std::this_thread::get_id();
        for (const auto& worker : workers_) {
            if (worker.get_id() == id) {
                return true;
            }
        }
        return false;
    }
    
    size_t thread_count() const noexcept {
        return workers_.size();
    }
    
private:
    void worker_loop() {
        while (true) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                condition_.wait(lock, [this] { return stop_flag_ || !tasks_.empty(); });
                
                if (stop_flag_ && tasks_.empty()) {
                    return;
                }
                
                task = std::move(tasks_.front());
                tasks_.pop();
            }
            
            if (task) {
                task();
            }
        }
    }
    
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex queue_mutex_;
    std::condition_variable condition_;
    bool stop_flag_;
};

// 单线程调度器（用于IO或UI线程）
class SingleThreadScheduler : public Scheduler {
public:
    SingleThreadScheduler() : stop_flag_(false), thread_id_(std::this_thread::get_id()) {}
    
    void schedule(std::coroutine_handle<> handle) override {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (stop_flag_) return;
            tasks_.push([handle]() mutable {
                if (handle && !handle.done()) {
                    handle.resume();
                }
            });
        }
        condition_.notify_one();
    }
    
    void schedule(std::function<void()> task) override {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (stop_flag_) return;
            tasks_.push(std::move(task));
        }
        condition_.notify_one();
    }
    
    void run() override {
        thread_id_ = std::this_thread::get_id();
        
        while (!stop_flag_) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                condition_.wait_for(lock, std::chrono::milliseconds(10), 
                    [this] { return stop_flag_ || !tasks_.empty(); });
                
                if (tasks_.empty()) continue;
                
                task = std::move(tasks_.front());
                tasks_.pop();
            }
            
            if (task) {
                task();
            }
        }
    }
    
    void run_once() {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (tasks_.empty()) return;
            task = std::move(tasks_.front());
            tasks_.pop();
        }
        if (task) {
            task();
        }
    }
    
    void run_for(std::chrono::milliseconds duration) {
        auto end = std::chrono::steady_clock::now() + duration;
        while (std::chrono::steady_clock::now() < end && !stop_flag_) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                auto status = condition_.wait_until(lock, end);
                if (status == std::cv_status::timeout) break;
                if (tasks_.empty()) continue;
                
                task = std::move(tasks_.front());
                tasks_.pop();
            }
            if (task) {
                task();
            }
        }
    }
    
    void stop() override {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            stop_flag_ = true;
        }
        condition_.notify_all();
    }
    
    bool in_scheduler_thread() const override {
        return std::this_thread::get_id() == thread_id_;
    }
    
    bool has_pending_tasks() const {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        return !tasks_.empty();
    }
    
    size_t pending_task_count() const {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        return tasks_.size();
    }
    
private:
    std::queue<std::function<void()>> tasks_;
    mutable std::mutex queue_mutex_;
    std::condition_variable condition_;
    std::atomic<bool> stop_flag_;
    std::thread::id thread_id_;
};

// 调度到指定调度器的等待器
class ScheduleAwaiter {
public:
    explicit ScheduleAwaiter(Scheduler& scheduler) : scheduler_(scheduler) {}
    
    bool await_ready() const noexcept { return false; }
    
    void await_suspend(std::coroutine_handle<> handle) const {
        scheduler_.schedule(handle);
    }
    
    void await_resume() const noexcept {}
    
private:
    Scheduler& scheduler_;
};

// 切换到指定调度器执行
inline ScheduleAwaiter schedule_to(Scheduler& scheduler) {
    return ScheduleAwaiter(scheduler);
}

// 生成当前线程的调度器引用
class CurrentSchedulerAwaiter {
public:
    bool await_ready() const noexcept { return true; }
    void await_suspend(std::coroutine_handle<>) const noexcept {}
    
    Scheduler* await_resume() const noexcept {
        return Scheduler::current();
    }
};

inline CurrentSchedulerAwaiter current_scheduler() {
    return CurrentSchedulerAwaiter{};
}

// 线程局部存储当前调度器
inline Scheduler* Scheduler::current() noexcept {
    thread_local Scheduler* current_scheduler = nullptr;
    return current_scheduler;
}

inline void Scheduler::set_current(Scheduler* scheduler) noexcept {
    thread_local Scheduler** current_scheduler = []() -> Scheduler** {
        thread_local Scheduler* ptr = nullptr;
        return &ptr;
    }();
    *current_scheduler = scheduler;
}

} // namespace corolib
