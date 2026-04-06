#pragma once

#include "base.hpp"
#include "task.hpp"
#include <queue>
#include <mutex>
#include <atomic>
#include <vector>

namespace corolib {

// 协程互斥锁
class Mutex {
public:
    Mutex() : locked_(false) {}
    
    // 不可复制不可移动
    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;
    
    // 锁等待器
    class LockAwaiter {
    public:
        LockAwaiter(Mutex& mutex) : mutex_(mutex) {}
        
        bool await_ready() const noexcept {
            return !mutex_.locked_.exchange(true, std::memory_order_acquire);
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(mutex_.waiters_mutex_);
            mutex_.waiters_.push(handle);
        }
        
        void await_resume() const noexcept {}
        
    private:
        Mutex& mutex_;
    };
    
    // 解锁等待器
    class UnlockAwaiter {
    public:
        explicit UnlockAwaiter(Mutex& mutex) : mutex_(mutex) {}
        
        bool await_ready() const noexcept {
            return true;
        }
        
        void await_suspend(std::coroutine_handle<>) const noexcept {}
        
        void await_resume() {
            mutex_.unlock();
        }
        
    private:
        Mutex& mutex_;
    };
    
    LockAwaiter co_lock() {
        return LockAwaiter(*this);
    }
    
    void unlock() {
        std::coroutine_handle<> next;
        {
            std::unique_lock<std::mutex> lock(waiters_mutex_);
            if (!waiters_.empty()) {
                next = waiters_.front();
                waiters_.pop();
            } else {
                locked_.store(false, std::memory_order_release);
                return;
            }
        }
        if (next) {
            next.resume();
        }
    }
    
    bool try_lock() noexcept {
        return !locked_.exchange(true, std::memory_order_acquire);
    }
    
    bool is_locked() const noexcept {
        return locked_.load(std::memory_order_relaxed);
    }
    
private:
    std::atomic<bool> locked_;
    std::queue<std::coroutine_handle<>> waiters_;
    std::mutex waiters_mutex_;
};

// RAII锁守卫
class LockGuard {
public:
    explicit LockGuard(Mutex& mutex) : mutex_(mutex), locked_(false) {}
    
    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;
    
    ~LockGuard() {
        if (locked_) {
            mutex_.unlock();
        }
    }
    
    auto lock() -> Task<void> {
        co_await mutex_.co_lock();
        locked_ = true;
    }
    
    void unlock() {
        if (locked_) {
            mutex_.unlock();
            locked_ = false;
        }
    }
    
    bool owns_lock() const noexcept { return locked_; }
    
private:
    Mutex& mutex_;
    bool locked_;
};

// 协程信号量
class Semaphore {
public:
    explicit Semaphore(size_t count = 0) : count_(count) {}
    
    Semaphore(const Semaphore&) = delete;
    Semaphore& operator=(const Semaphore&) = delete;
    
    class AcquireAwaiter {
    public:
        explicit AcquireAwaiter(Semaphore& sem) : sem_(sem) {}
        
        bool await_ready() const noexcept {
            auto count = sem_.count_.load(std::memory_order_relaxed);
            return count > 0 && sem_.count_.compare_exchange_strong(
                count, count - 1, std::memory_order_acquire);
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(sem_.waiters_mutex_);
            sem_.waiters_.push(handle);
        }
        
        void await_resume() const noexcept {}
        
    private:
        Semaphore& sem_;
    };
    
    AcquireAwaiter acquire() {
        return AcquireAwaiter(*this);
    }
    
    void release() {
        std::coroutine_handle<> next;
        {
            std::unique_lock<std::mutex> lock(waiters_mutex_);
            if (!waiters_.empty()) {
                next = waiters_.front();
                waiters_.pop();
            } else {
                count_.fetch_add(1, std::memory_order_release);
                return;
            }
        }
        if (next) {
            next.resume();
        }
    }
    
    bool try_acquire() noexcept {
        auto count = count_.load(std::memory_order_relaxed);
        return count > 0 && count_.compare_exchange_strong(
            count, count - 1, std::memory_order_acquire);
    }
    
    size_t count() const noexcept {
        return count_.load(std::memory_order_relaxed);
    }
    
private:
    std::atomic<size_t> count_;
    std::queue<std::coroutine_handle<>> waiters_;
    std::mutex waiters_mutex_;
};

// 协程条件变量
class ConditionVariable {
public:
    ConditionVariable() = default;
    
    ConditionVariable(const ConditionVariable&) = delete;
    ConditionVariable& operator=(const ConditionVariable&) = delete;
    
    class WaitAwaiter {
    public:
        WaitAwaiter(ConditionVariable& cv, Mutex& mutex) 
            : cv_(cv), mutex_(mutex) {}
        
        bool await_ready() const noexcept { return false; }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(cv_.waiters_mutex_);
            cv_.waiters_.push_back({handle, &mutex_});
            mutex_.unlock();
        }
        
        void await_resume() {
            // 重新获取锁
        }
        
    private:
        ConditionVariable& cv_;
        Mutex& mutex_;
    };
    
    WaitAwaiter wait(Mutex& mutex) {
        return WaitAwaiter(*this, mutex);
    }
    
    template<typename Predicate>
    Task<void> wait(Mutex& mutex, Predicate pred) {
        while (!pred()) {
            co_await WaitAwaiter(*this, mutex);
            co_await mutex.co_lock();
        }
    }
    
    void notify_one() {
        std::coroutine_handle<> next;
        Mutex* mutex = nullptr;
        {
            std::unique_lock<std::mutex> lock(waiters_mutex_);
            if (!waiters_.empty()) {
                auto [handle, mtx] = waiters_.front();
                waiters_.pop_front();
                next = handle;
                mutex = mtx;
            }
        }
        if (next && mutex) {
            // 重新获取锁后再恢复协程
            next.resume();
        }
    }
    
    void notify_all() {
        std::vector<std::pair<std::coroutine_handle<>, Mutex*>> to_wake;
        {
            std::unique_lock<std::mutex> lock(waiters_mutex_);
            to_wake.reserve(waiters_.size());
            for (auto& [handle, mutex] : waiters_) {
                to_wake.emplace_back(handle, mutex);
            }
            waiters_.clear();
        }
        for (auto& [handle, mutex] : to_wake) {
            if (handle) {
                handle.resume();
            }
        }
    }
    
private:
    struct Waiter {
        std::coroutine_handle<> handle;
        Mutex* mutex;
    };
    
    std::deque<Waiter> waiters_;
    std::mutex waiters_mutex_;
};

// 协程事件
class Event {
public:
    Event() : signaled_(false) {}
    
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;
    
    class WaitAwaiter {
    public:
        explicit WaitAwaiter(Event& event) : event_(event) {}
        
        bool await_ready() const noexcept {
            return event_.signaled_.load(std::memory_order_acquire);
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(event_.waiters_mutex_);
            if (event_.signaled_.load(std::memory_order_relaxed)) {
                handle.resume();
            } else {
                event_.waiters_.push(handle);
            }
        }
        
        void await_resume() const noexcept {}
        
    private:
        Event& event_;
    };
    
    WaitAwaiter wait() {
        return WaitAwaiter(*this);
    }
    
    void signal() {
        std::queue<std::coroutine_handle<>> to_wake;
        {
            std::unique_lock<std::mutex> lock(waiters_mutex_);
            signaled_.store(true, std::memory_order_release);
            to_wake = std::move(waiters_);
        }
        while (!to_wake.empty()) {
            auto handle = to_wake.front();
            to_wake.pop();
            if (handle) {
                handle.resume();
            }
        }
    }
    
    void reset() {
        std::unique_lock<std::mutex> lock(waiters_mutex_);
        signaled_.store(false, std::memory_order_release);
    }
    
    bool is_signaled() const noexcept {
        return signaled_.load(std::memory_order_acquire);
    }
    
private:
    std::atomic<bool> signaled_;
    std::queue<std::coroutine_handle<>> waiters_;
    std::mutex waiters_mutex_;
};

// 读写锁
class SharedMutex {
public:
    SharedMutex() : writer_active_(false), reader_count_(0) {}
    
    SharedMutex(const SharedMutex&) = delete;
    SharedMutex& operator=(const SharedMutex&) = delete;
    
    // 独占锁（写锁）
    class UniqueLockAwaiter {
    public:
        explicit UniqueLockAwaiter(SharedMutex& mutex) : mutex_(mutex) {}
        
        bool await_ready() const noexcept {
            return !mutex_.writer_active_.exchange(true, std::memory_order_acquire) &&
                   mutex_.reader_count_.load(std::memory_order_acquire) == 0;
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(mutex_.waiters_mutex_);
            mutex_.unique_waiters_.push(handle);
        }
        
        void await_resume() const noexcept {}
        
    private:
        SharedMutex& mutex_;
    };
    
    // 共享锁（读锁）
    class SharedLockAwaiter {
    public:
        explicit SharedLockAwaiter(SharedMutex& mutex) : mutex_(mutex) {}
        
        bool await_ready() const noexcept {
            return !mutex_.writer_active_.load(std::memory_order_acquire);
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(mutex_.waiters_mutex_);
            mutex_.shared_waiters_.push(handle);
        }
        
        void await_resume() const noexcept {
            mutex_.reader_count_.fetch_add(1, std::memory_order_release);
        }
        
    private:
        SharedMutex& mutex_;
    };
    
    UniqueLockAwaiter co_lock() {
        return UniqueLockAwaiter(*this);
    }
    
    SharedLockAwaiter co_lock_shared() {
        return SharedLockAwaiter(*this);
    }
    
    void unlock() {
        writer_active_.store(false, std::memory_order_release);
        resume_waiters();
    }
    
    void unlock_shared() {
        if (reader_count_.fetch_sub(1, std::memory_order_release) == 1) {
            resume_waiters();
        }
    }
    
private:
    void resume_waiters() {
        std::queue<std::coroutine_handle<>> to_wake;
        {
            std::unique_lock<std::mutex> lock(waiters_mutex_);
            
            // 优先唤醒独占锁等待者
            if (!writer_active_.load(std::memory_order_relaxed) &&
                reader_count_.load(std::memory_order_relaxed) == 0 &&
                !unique_waiters_.empty()) {
                to_wake.push(unique_waiters_.front());
                unique_waiters_.pop();
                writer_active_.store(true, std::memory_order_relaxed);
            } else if (!writer_active_.load(std::memory_order_relaxed)) {
                // 唤醒所有共享锁等待者
                to_wake = std::move(shared_waiters_);
            }
        }
        
        while (!to_wake.empty()) {
            auto handle = to_wake.front();
            to_wake.pop();
            if (handle) {
                handle.resume();
            }
        }
    }
    
    std::atomic<bool> writer_active_;
    std::atomic<size_t> reader_count_;
    std::queue<std::coroutine_handle<>> unique_waiters_;
    std::queue<std::coroutine_handle<>> shared_waiters_;
    std::mutex waiters_mutex_;
};

} // namespace corolib
