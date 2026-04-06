#pragma once

#include <coroutine>
#include <type_traits>
#include <utility>
#include <exception>
#include <atomic>
#include <cstddef>

namespace corolib {

// 前向声明
template<typename T = void>
class Task;

class Scheduler;

// 协程状态枚举
enum class CoroState {
    Created,    // 刚创建
    Running,    // 运行中
    Suspended,  // 挂起
    Completed,  // 完成
    Cancelled   // 取消
};

// 可等待概念
template<typename Awaitable>
concept Awaiter = requires(Awaitable a, std::coroutine_handle<> h) {
    { a.await_ready() } -> std::convertible_to<bool>;
    { a.await_suspend(h) };
    { a.await_resume() };
};

template<typename Awaitable>
concept AwaitableType = requires(Awaitable a) {
    { a.operator co_await() } -> Awaiter;
} || Awaiter<Awaitable>;

// 基础协程承诺类型
template<typename T>
struct PromiseBase {
    std::suspend_always initial_suspend() const noexcept { return {}; }
    std::suspend_always final_suspend() const noexcept { return {}; }
    void unhandled_exception() { exception_ = std::current_exception(); }
    
    void rethrow_if_exception() {
        if (exception_) {
            std::rethrow_exception(exception_);
        }
    }
    
    bool has_exception() const noexcept { return exception_ != nullptr; }
    
private:
    std::exception_ptr exception_;
};

// void特化
template<>
struct PromiseBase<void> {
    std::suspend_always initial_suspend() const noexcept { return {}; }
    std::suspend_always final_suspend() const noexcept { return {}; }
    void unhandled_exception() { exception_ = std::current_exception(); }
    void return_void() const noexcept {}
    
    void rethrow_if_exception() {
        if (exception_) {
            std::rethrow_exception(exception_);
        }
    }
    
    bool has_exception() const noexcept { return exception_ != nullptr; }
    
private:
    std::exception_ptr exception_;
};

// 协程句柄包装器
template<typename T = void>
class CoroutineHandle {
public:
    using HandleType = std::coroutine_handle<T>;
    
    CoroutineHandle() noexcept = default;
    explicit CoroutineHandle(HandleType h) noexcept : handle_(h) {}
    
    CoroutineHandle(const CoroutineHandle&) = delete;
    CoroutineHandle& operator=(const CoroutineHandle&) = delete;
    
    CoroutineHandle(CoroutineHandle&& other) noexcept 
        : handle_(std::exchange(other.handle_, {})) {}
    
    CoroutineHandle& operator=(CoroutineHandle&& other) noexcept {
        if (this != &other) {
            if (handle_) {
                handle_.destroy();
            }
            handle_ = std::exchange(other.handle_, {});
        }
        return *this;
    }
    
    ~CoroutineHandle() {
        if (handle_) {
            handle_.destroy();
        }
    }
    
    bool valid() const noexcept { return handle_ != nullptr; }
    explicit operator bool() const noexcept { return valid(); }
    
    HandleType get() const noexcept { return handle_; }
    HandleType operator->() const noexcept { return handle_; }
    
    void resume() {
        if (handle_ && !handle_.done()) {
            handle_.resume();
        }
    }
    
    bool done() const noexcept {
        return handle_ ? handle_.done() : true;
    }
    
    void destroy() {
        if (handle_) {
            handle_.destroy();
            handle_ = nullptr;
        }
    }
    
private:
    HandleType handle_ = nullptr;
};

// 引用计数基类
class RefCounted {
public:
    RefCounted() noexcept : ref_count_(1) {}
    virtual ~RefCounted() = default;
    
    void add_ref() noexcept { ref_count_.fetch_add(1, std::memory_order_relaxed); }
    
    void release() noexcept {
        if (ref_count_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete this;
        }
    }
    
    long use_count() const noexcept {
        return ref_count_.load(std::memory_order_acquire);
    }
    
private:
    std::atomic_long ref_count_;
};

// 引用计数指针
template<typename T>
class RefPtr {
public:
    RefPtr() noexcept : ptr_(nullptr) {}
    explicit RefPtr(T* ptr) noexcept : ptr_(ptr) {}
    
    RefPtr(const RefPtr& other) noexcept : ptr_(other.ptr_) {
        if (ptr_) ptr_->add_ref();
    }
    
    RefPtr(RefPtr&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {}
    
    ~RefPtr() {
        if (ptr_) ptr_->release();
    }
    
    RefPtr& operator=(const RefPtr& other) noexcept {
        if (this != &other) {
            if (ptr_) ptr_->release();
            ptr_ = other.ptr_;
            if (ptr_) ptr_->add_ref();
        }
        return *this;
    }
    
    RefPtr& operator=(RefPtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) ptr_->release();
            ptr_ = std::exchange(other.ptr_, nullptr);
        }
        return *this;
    }
    
    T* get() const noexcept { return ptr_; }
    T* operator->() const noexcept { return ptr_; }
    T& operator*() const noexcept { return *ptr_; }
    explicit operator bool() const noexcept { return ptr_ != nullptr; }
    
    void reset(T* ptr = nullptr) noexcept {
        if (ptr_) ptr_->release();
        ptr_ = ptr;
    }
    
    T* detach() noexcept { return std::exchange(ptr_, nullptr); }
    
private:
    T* ptr_;
};

// 无操作等待器
struct NoopAwaiter {
    bool await_ready() const noexcept { return true; }
    void await_suspend(std::coroutine_handle<>) const noexcept {}
    void await_resume() const noexcept {}
};

// 始终挂起等待器
struct AlwaysSuspendAwaiter {
    bool await_ready() const noexcept { return false; }
    void await_suspend(std::coroutine_handle<> h) const noexcept { h.resume(); }
    void await_resume() const noexcept {}
};

} // namespace corolib
