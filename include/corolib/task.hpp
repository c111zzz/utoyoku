#pragma once

#include "base.hpp"
#include <variant>
#include <optional>
#include <functional>
#include <memory>

namespace corolib {

// 前向声明
class Scheduler;

// Task承诺类型
template<typename T>
struct TaskPromise : PromiseBase<T> {
    using HandleType = std::coroutine_handle<TaskPromise<T>>;
    
    Task<T> get_return_object();
    
    template<typename U>
    void return_value(U&& value) {
        value_.template emplace<T>(std::forward<U>(value));
    }
    
    T& result() & {
        this->rethrow_if_exception();
        return std::get<T>(value_);
    }
    
    T&& result() && {
        this->rethrow_if_exception();
        return std::get<T>(std::move(value_));
    }
    
    bool has_value() const noexcept {
        return std::holds_alternative<T>(value_);
    }
    
private:
    std::variant<std::monostate, T, std::exception_ptr> value_;
};

// void特化
template<>
struct TaskPromise<void> : PromiseBase<void> {
    using HandleType = std::coroutine_handle<TaskPromise<void>>;
    
    Task<void> get_return_object();
    
    void result() {
        this->rethrow_if_exception();
    }
};

// Task类 - 表示一个异步任务
template<typename T = void>
class Task {
public:
    using promise_type = TaskPromise<T>;
    using HandleType = std::coroutine_handle<promise_type>;
    
    // 等待器实现
    struct Awaiter {
        HandleType handle_;
        
        bool await_ready() const noexcept {
            return handle_.done();
        }
        
        template<typename Promise>
        auto await_suspend(std::coroutine_handle<Promise> awaiting) noexcept {
            handle_.promise().continuation_ = awaiting;
            return handle_;
        }
        
        decltype(auto) await_resume() {
            if constexpr (std::is_void_v<T>) {
                handle_.promise().result();
            } else {
                return handle_.promise().result();
            }
        }
    };
    
    Task() noexcept = default;
    explicit Task(HandleType handle) noexcept : handle_(handle) {}
    
    Task(Task&& other) noexcept : handle_(std::exchange(other.handle_, {})) {}
    Task& operator=(Task&& other) noexcept {
        if (this != &other) {
            if (handle_) {
                handle_.destroy();
            }
            handle_ = std::exchange(other.handle_, {});
        }
        return *this;
    }
    
    ~Task() {
        if (handle_) {
            handle_.destroy();
        }
    }
    
    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;
    
    bool valid() const noexcept { return handle_ != nullptr; }
    explicit operator bool() const noexcept { return valid(); }
    
    bool done() const noexcept {
        return handle_ ? handle_.done() : true;
    }
    
    HandleType handle() const noexcept { return handle_; }
    
    Awaiter operator co_await() const noexcept {
        return Awaiter{handle_};
    }
    
    // 启动任务（不等待结果）
    void start() {
        if (handle_ && !handle_.done()) {
            handle_.resume();
        }
    }
    
    // 同步等待结果（阻塞当前线程）
    auto get() {
        if (!handle_) {
            throw std::runtime_error("Task is empty");
        }
        
        while (!handle_.done()) {
            handle_.resume();
        }
        
        if constexpr (std::is_void_v<T>) {
            handle_.promise().result();
        } else {
            return handle_.promise().result();
        }
    }
    
    // 检查是否有值
    bool has_value() const noexcept {
        return handle_ && handle_.promise().has_value();
    }
    
    // 设置调度器
    void set_scheduler(Scheduler* scheduler) noexcept {
        if (handle_) {
            handle_.promise().scheduler_ = scheduler;
        }
    }
    
private:
    HandleType handle_ = nullptr;
};

// TaskPromise实现
template<typename T>
Task<T> TaskPromise<T>::get_return_object() {
    return Task<T>{HandleType::from_promise(*this)};
}

inline Task<void> TaskPromise<void>::get_return_object() {
    return Task<void>{HandleType::from_promise(*this)};
}

// 在Promise中添加成员
template<typename T>
struct TaskPromise : PromiseBase<T> {
    using HandleType = std::coroutine_handle<TaskPromise<T>>;
    
    Task<T> get_return_object() {
        return Task<T>{HandleType::from_promise(*this)};
    }
    
    template<typename U>
    void return_value(U&& value) {
        value_.template emplace<T>(std::forward<U>(value));
    }
    
    T& result() & {
        this->rethrow_if_exception();
        return std::get<T>(value_);
    }
    
    T&& result() && {
        this->rethrow_if_exception();
        return std::get<T>(std::move(value_));
    }
    
    bool has_value() const noexcept {
        return std::holds_alternative<T>(value_);
    }
    
    std::coroutine_handle<> continuation_;
    Scheduler* scheduler_ = nullptr;
    
private:
    std::variant<std::monostate, T, std::exception_ptr> value_;
};

template<>
struct TaskPromise<void> : PromiseBase<void> {
    using HandleType = std::coroutine_handle<TaskPromise<void>>;
    
    Task<void> get_return_object() {
        return Task<void>{HandleType::from_promise(*this)};
    }
    
    void result() {
        this->rethrow_if_exception();
    }
    
    std::coroutine_handle<> continuation_;
    Scheduler* scheduler_ = nullptr;
};

// 当所有任务完成
template<typename... Tasks>
auto when_all(Tasks&&... tasks) -> Task<std::tuple<decltype(co_await std::declval<Tasks>())...>> {
    co_return std::make_tuple(co_await std::forward<Tasks>(tasks)...);
}

// 当任意任务完成
template<typename T>
class WhenAnyResult {
public:
    size_t index;
    T value;
};

// 辅助函数：创建任务
inline Task<void> make_task() {
    co_return;
}

template<typename T>
Task<T> make_task(T value) {
    co_return value;
}

// 延迟执行
template<typename Func>
auto defer(Func&& func) -> Task<decltype(func())> {
    co_return func();
}

} // namespace corolib
