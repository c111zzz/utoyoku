#pragma once

#include "base.hpp"
#include "task.hpp"
#include "scheduler.hpp"
#include <chrono>
#include <set>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>

namespace corolib {

// 定时器等待器
template<typename Clock = std::chrono::steady_clock>
class SleepAwaiter {
public:
    using TimePoint = typename Clock::time_point;
    using Duration = typename Clock::duration;
    
    explicit SleepAwaiter(Duration duration) 
        : deadline_(Clock::now() + duration) {}
    
    explicit SleepAwaiter(TimePoint deadline) : deadline_(deadline) {}
    
    bool await_ready() const noexcept {
        return Clock::now() >= deadline_;
    }
    
    void await_suspend(std::coroutine_handle<> handle) {
        // 这里需要注册到定时器管理器
        // 简化实现：使用后台线程等待
        std::thread([handle, deadline = deadline_]() mutable {
            std::this_thread::sleep_until(deadline);
            if (handle && !handle.done()) {
                handle.resume();
            }
        }).detach();
    }
    
    void await_resume() const noexcept {}
    
private:
    TimePoint deadline_;
};

// 延迟等待
inline SleepAwaiter<> sleep_for(std::chrono::milliseconds duration) {
    return SleepAwaiter<>(duration);
}

inline SleepAwaiter<> sleep_until(std::chrono::steady_clock::time_point deadline) {
    return SleepAwaiter<>(deadline);
}

// 定时器管理器
class TimerManager {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = Clock::duration;
    
    TimerManager() : stop_flag_(false), timer_thread_([this] { timer_loop(); }) {}
    
    ~TimerManager() {
        stop();
        if (timer_thread_.joinable()) {
            timer_thread_.join();
        }
    }
    
    // 添加定时器任务
    void add_timer(TimePoint deadline, std::coroutine_handle<> handle) {
        {
            std::unique_lock<std::mutex> lock(timers_mutex_);
            timers_.insert({deadline, handle});
        }
        condition_.notify_one();
    }
    
    // 取消定时器
    bool cancel_timer(std::coroutine_handle<> handle) {
        std::unique_lock<std::mutex> lock(timers_mutex_);
        for (auto it = timers_.begin(); it != timers_.end(); ++it) {
            if (it->second == handle) {
                timers_.erase(it);
                return true;
            }
        }
        return false;
    }
    
    void stop() {
        {
            std::unique_lock<std::mutex> lock(timers_mutex_);
            stop_flag_ = true;
        }
        condition_.notify_all();
    }
    
    static TimerManager& instance() {
        static TimerManager instance;
        return instance;
    }
    
private:
    void timer_loop() {
        while (!stop_flag_) {
            std::unique_lock<std::mutex> lock(timers_mutex_);
            
            if (timers_.empty()) {
                condition_.wait(lock, [this] { return stop_flag_ || !timers_.empty(); });
                continue;
            }
            
            auto now = Clock::now();
            auto it = timers_.begin();
            
            if (it->first <= now) {
                // 定时器到期
                auto handle = it->second;
                timers_.erase(it);
                lock.unlock();
                
                if (handle && !handle.done()) {
                    handle.resume();
                }
            } else {
                // 等待下一个定时器
                condition_.wait_until(lock, it->first);
            }
        }
    }
    
    std::multimap<TimePoint, std::coroutine_handle<>> timers_;
    std::mutex timers_mutex_;
    std::condition_variable condition_;
    std::atomic<bool> stop_flag_;
    std::thread timer_thread_;
};

// 使用定时器管理器的睡眠等待器
class ManagedSleepAwaiter {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = Clock::duration;
    
    explicit ManagedSleepAwaiter(Duration duration) 
        : deadline_(Clock::now() + duration) {}
    
    explicit ManagedSleepAwaiter(TimePoint deadline) : deadline_(deadline) {}
    
    bool await_ready() const noexcept {
        return Clock::now() >= deadline_;
    }
    
    void await_suspend(std::coroutine_handle<> handle) {
        TimerManager::instance().add_timer(deadline_, handle);
    }
    
    void await_resume() const noexcept {}
    
private:
    TimePoint deadline_;
};

inline ManagedSleepAwaiter sleep_for_managed(std::chrono::milliseconds duration) {
    return ManagedSleepAwaiter(duration);
}

// 超时包装器
template<typename Awaitable>
class TimeoutAwaiter {
public:
    using Clock = std::chrono::steady_clock;
    
    TimeoutAwaiter(Awaitable awaitable, std::chrono::milliseconds timeout)
        : awaitable_(std::move(awaitable)), 
          timeout_(timeout),
          timed_out_(false) {}
    
    bool await_ready() {
        return awaitable_.await_ready();
    }
    
    template<typename Promise>
    void await_suspend(std::coroutine_handle<Promise> handle) {
        auto deadline = Clock::now() + timeout_;
        
        // 启动超时定时器
        TimerManager::instance().add_timer(deadline, 
            std::coroutine_handle<>::from_address(handle.address()));
        
        // 等待原操作
        if (!awaitable_.await_ready()) {
            awaitable_.await_suspend(handle);
        }
    }
    
    auto await_resume() {
        if (timed_out_) {
            throw std::runtime_error("Operation timed out");
        }
        return awaitable_.await_resume();
    }
    
    bool timed_out() const noexcept { return timed_out_; }
    
private:
    Awaitable awaitable_;
    std::chrono::milliseconds timeout_;
    bool timed_out_;
};

// 带超时的等待
template<typename Awaitable>
auto with_timeout(Awaitable&& awaitable, std::chrono::milliseconds timeout) {
    return TimeoutAwaiter<std::decay_t<Awaitable>>(
        std::forward<Awaitable>(awaitable), timeout);
}

// 定时器任务
class TimerTask {
public:
    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::milliseconds;
    using Callback = std::function<void()>;
    
    TimerTask(Duration interval, Callback callback, bool repeat = false)
        : interval_(interval), 
          callback_(std::move(callback)), 
          repeat_(repeat),
          active_(false) {}
    
    void start() {
        if (active_.exchange(true)) return;
        schedule_next();
    }
    
    void stop() {
        active_.store(false);
    }
    
    bool is_active() const noexcept { return active_.load(); }
    
private:
    void schedule_next() {
        if (!active_) return;
        
        auto deadline = Clock::now() + interval_;
        TimerManager::instance().add_timer(deadline, 
            std::coroutine_handle<>::from_address(nullptr)); // 简化处理
    }
    
    void on_timeout() {
        if (!active_) return;
        
        if (callback_) {
            callback_();
        }
        
        if (repeat_) {
            schedule_next();
        } else {
            active_.store(false);
        }
    }
    
    Duration interval_;
    Callback callback_;
    bool repeat_;
    std::atomic<bool> active_;
};

// 周期性执行
template<typename Func>
Task<void> periodic(Func func, std::chrono::milliseconds interval, size_t count = 0) {
    size_t executed = 0;
    while (count == 0 || executed < count) {
        co_await sleep_for(interval);
        func();
        ++executed;
    }
}

// 延迟执行
template<typename Func>
auto delay(Func func, std::chrono::milliseconds delay_time) -> Task<decltype(func())> {
    co_await sleep_for(delay_time);
    co_return func();
}

// 重试机制
template<typename Func>
auto retry(Func func, size_t max_attempts, std::chrono::milliseconds delay_between) 
    -> Task<decltype(func())> {
    for (size_t i = 0; i < max_attempts; ++i) {
        try {
            co_return func();
        } catch (...) {
            if (i == max_attempts - 1) {
                throw;
            }
            co_await sleep_for(delay_between);
        }
    }
    throw std::runtime_error("Retry failed");
}

// 带指数退避的重试
template<typename Func>
auto retry_with_backoff(Func func, size_t max_attempts, 
    std::chrono::milliseconds initial_delay,
    double backoff_factor = 2.0) -> Task<decltype(func())> {
    auto delay = initial_delay;
    for (size_t i = 0; i < max_attempts; ++i) {
        try {
            co_return func();
        } catch (...) {
            if (i == max_attempts - 1) {
                throw;
            }
            co_await sleep_for(delay);
            delay = std::chrono::milliseconds(
                static_cast<long long>(delay.count() * backoff_factor));
        }
    }
    throw std::runtime_error("Retry with backoff failed");
}

} // namespace corolib
