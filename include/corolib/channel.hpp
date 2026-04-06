#pragma once

#include "base.hpp"
#include "task.hpp"
#include "sync.hpp"
#include <queue>
#include <optional>
#include <variant>
#include <mutex>

namespace corolib {

// 通道关闭异常
class ChannelClosedException : public std::runtime_error {
public:
    ChannelClosedException() : std::runtime_error("Channel is closed") {}
};

// 无界通道
template<typename T>
class UnboundedChannel {
public:
    UnboundedChannel() : closed_(false) {}
    
    UnboundedChannel(const UnboundedChannel&) = delete;
    UnboundedChannel& operator=(const UnboundedChannel&) = delete;
    
    // 发送等待器
    class SendAwaiter {
    public:
        SendAwaiter(UnboundedChannel& ch, T value) 
            : channel_(ch), value_(std::move(value)) {}
        
        bool await_ready() const noexcept {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            return !channel_.closed_;
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            if (channel_.closed_) {
                lock.unlock();
                handle.resume();
                return;
            }
            channel_.queue_.push(std::move(value_));
            if (!channel_.receivers_.empty()) {
                auto receiver = channel_.receivers_.front();
                channel_.receivers_.pop();
                lock.unlock();
                receiver.resume();
            }
            lock.unlock();
            handle.resume();
        }
        
        bool await_resume() const {
            if (channel_.closed_) {
                throw ChannelClosedException();
            }
            return true;
        }
        
    private:
        UnboundedChannel& channel_;
        T value_;
    };
    
    // 接收等待器
    class ReceiveAwaiter {
    public:
        explicit ReceiveAwaiter(UnboundedChannel& ch) : channel_(ch) {}
        
        bool await_ready() const noexcept {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            return !channel_.queue_.empty() || channel_.closed_;
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            if (!channel_.queue_.empty() || channel_.closed_) {
                lock.unlock();
                handle.resume();
                return;
            }
            channel_.receivers_.push(handle);
        }
        
        std::optional<T> await_resume() {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            if (channel_.queue_.empty()) {
                return std::nullopt;
            }
            T value = std::move(channel_.queue_.front());
            channel_.queue_.pop();
            return value;
        }
        
    private:
        UnboundedChannel& channel_;
    };
    
    SendAwaiter send(T value) {
        return SendAwaiter(*this, std::move(value));
    }
    
    ReceiveAwaiter receive() {
        return ReceiveAwaiter(*this);
    }
    
    bool try_send(const T& value) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (closed_) return false;
        queue_.push(value);
        if (!receivers_.empty()) {
            auto receiver = receivers_.front();
            receivers_.pop();
            lock.unlock();
            receiver.resume();
        }
        return true;
    }
    
    std::optional<T> try_receive() {
        std::unique_lock<std::mutex> lock(mutex_);
        if (queue_.empty()) {
            return std::nullopt;
        }
        T value = std::move(queue_.front());
        queue_.pop();
        return value;
    }
    
    void close() {
        std::queue<std::coroutine_handle<>> to_wake;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            closed_ = true;
            to_wake = std::move(receivers_);
        }
        while (!to_wake.empty()) {
            auto handle = to_wake.front();
            to_wake.pop();
            if (handle) handle.resume();
        }
    }
    
    bool is_closed() const noexcept {
        std::unique_lock<std::mutex> lock(mutex_);
        return closed_;
    }
    
    size_t size() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return queue_.size();
    }
    
    bool empty() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return queue_.empty();
    }
    
private:
    std::queue<T> queue_;
    std::queue<std::coroutine_handle<>> receivers_;
    mutable std::mutex mutex_;
    bool closed_;
};

// 有界通道
template<typename T>
class BoundedChannel {
public:
    explicit BoundedChannel(size_t capacity) 
        : capacity_(capacity), closed_(false) {}
    
    BoundedChannel(const BoundedChannel&) = delete;
    BoundedChannel& operator=(const BoundedChannel&) = delete;
    
    // 发送等待器
    class SendAwaiter {
    public:
        SendAwaiter(BoundedChannel& ch, T value) 
            : channel_(ch), value_(std::move(value)) {}
        
        bool await_ready() const noexcept {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            return channel_.queue_.size() < channel_.capacity_ && !channel_.closed_;
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            if (channel_.closed_) {
                lock.unlock();
                handle.resume();
                return;
            }
            if (channel_.queue_.size() < channel_.capacity_) {
                channel_.queue_.push(std::move(value_));
                if (!channel_.receivers_.empty()) {
                    auto receiver = channel_.receivers_.front();
                    channel_.receivers_.pop();
                    lock.unlock();
                    receiver.resume();
                }
                lock.unlock();
                handle.resume();
            } else {
                channel_.senders_.push({handle, std::move(value_)});
            }
        }
        
        bool await_resume() const {
            if (channel_.closed_) {
                throw ChannelClosedException();
            }
            return true;
        }
        
    private:
        BoundedChannel& channel_;
        T value_;
    };
    
    // 接收等待器
    class ReceiveAwaiter {
    public:
        explicit ReceiveAwaiter(BoundedChannel& ch) : channel_(ch) {}
        
        bool await_ready() const noexcept {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            return !channel_.queue_.empty() || channel_.closed_;
        }
        
        void await_suspend(std::coroutine_handle<> handle) {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            if (!channel_.queue_.empty() || channel_.closed_) {
                lock.unlock();
                handle.resume();
                return;
            }
            channel_.receivers_.push(handle);
        }
        
        std::optional<T> await_resume() {
            std::unique_lock<std::mutex> lock(channel_.mutex_);
            if (channel_.queue_.empty()) {
                return std::nullopt;
            }
            T value = std::move(channel_.queue_.front());
            channel_.queue_.pop();
            
            // 唤醒等待的发送者
            if (!channel_.senders_.empty()) {
                auto [sender_handle, sender_value] = std::move(channel_.senders_.front());
                channel_.senders_.pop();
                channel_.queue_.push(std::move(sender_value));
                lock.unlock();
                sender_handle.resume();
            }
            
            return value;
        }
        
    private:
        BoundedChannel& channel_;
    };
    
    SendAwaiter send(T value) {
        return SendAwaiter(*this, std::move(value));
    }
    
    ReceiveAwaiter receive() {
        return ReceiveAwaiter(*this);
    }
    
    bool try_send(T value) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (closed_) return false;
        if (queue_.size() >= capacity_) return false;
        
        queue_.push(std::move(value));
        if (!receivers_.empty()) {
            auto receiver = receivers_.front();
            receivers_.pop();
            lock.unlock();
            receiver.resume();
        }
        return true;
    }
    
    std::optional<T> try_receive() {
        std::unique_lock<std::mutex> lock(mutex_);
        if (queue_.empty()) {
            return std::nullopt;
        }
        T value = std::move(queue_.front());
        queue_.pop();
        
        // 唤醒等待的发送者
        if (!senders_.empty()) {
            auto [sender_handle, sender_value] = std::move(senders_.front());
            senders_.pop();
            queue_.push(std::move(sender_value));
            lock.unlock();
            sender_handle.resume();
        }
        
        return value;
    }
    
    void close() {
        std::queue<std::coroutine_handle<>> to_wake;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            closed_ = true;
            to_wake = std::move(receivers_);
            
            // 唤醒所有等待的发送者（抛出异常）
            while (!senders_.empty()) {
                auto [handle, _] = std::move(senders_.front());
                senders_.pop();
                to_wake.push(handle);
            }
        }
        while (!to_wake.empty()) {
            auto handle = to_wake.front();
            to_wake.pop();
            if (handle) handle.resume();
        }
    }
    
    bool is_closed() const noexcept {
        std::unique_lock<std::mutex> lock(mutex_);
        return closed_;
    }
    
    size_t size() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return queue_.size();
    }
    
    bool empty() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return queue_.empty();
    }
    
    bool full() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return queue_.size() >= capacity_;
    }
    
    size_t capacity() const noexcept { return capacity_; }
    
private:
    struct Sender {
        std::coroutine_handle<> handle;
        T value;
    };
    
    size_t capacity_;
    std::queue<T> queue_;
    std::queue<Sender> senders_;
    std::queue<std::coroutine_handle<>> receivers_;
    mutable std::mutex mutex_;
    bool closed_;
};

// 通道类型别名
template<typename T>
using Channel = UnboundedChannel<T>;

// 选择器 - 多路复用通道操作
template<typename... Channels>
class Selector {
public:
    explicit Selector(Channels&... channels) : channels_(channels...) {}
    
    template<size_t I>
    auto select() {
        return std::get<I>(channels_).receive();
    }
    
    template<size_t I, typename T>
    auto send(T&& value) {
        return std::get<I>(channels_).send(std::forward<T>(value));
    }
    
private:
    std::tuple<Channels&...> channels_;
};

// 创建选择器
template<typename... Channels>
Selector<Channels...> select(Channels&... channels) {
    return Selector<Channels...>(channels...);
}

// 扇出 - 一个发送者到多个接收者
template<typename T>
Task<void> fan_out(Channel<T>& input, std::vector<Channel<T>*>& outputs) {
    while (true) {
        auto value = co_await input.receive();
        if (!value) break;
        
        for (auto* out : outputs) {
            co_await out->send(*value);
        }
    }
    
    for (auto* out : outputs) {
        out->close();
    }
}

// 扇入 - 多个发送者到一个接收者
template<typename T>
Task<void> fan_in(std::vector<Channel<T>*>& inputs, Channel<T>& output) {
    std::atomic<size_t> active_inputs = inputs.size();
    
    for (auto* in : inputs) {
        // 为每个输入启动一个处理协程
        [](Channel<T>* in, Channel<T>* out, std::atomic<size_t>& active) -> Task<void> {
            while (true) {
                auto value = co_await in->receive();
                if (!value) break;
                co_await out->send(*value);
            }
            if (--active == 0) {
                out->close();
            }
        }(in, &output, active_inputs);
    }
    
    co_return;
}

// 映射 - 转换通道中的值
template<typename T, typename U, typename Func>
Task<void> map(Channel<T>& input, Channel<U>& output, Func transform) {
    while (true) {
        auto value = co_await input.receive();
        if (!value) break;
        co_await output.send(transform(*value));
    }
    output.close();
}

// 过滤 - 筛选通道中的值
template<typename T, typename Func>
Task<void> filter(Channel<T>& input, Channel<T>& output, Func predicate) {
    while (true) {
        auto value = co_await input.receive();
        if (!value) break;
        if (predicate(*value)) {
            co_await output.send(*value);
        }
    }
    output.close();
}

// 合并 - 合并多个通道
template<typename T>
Task<void> merge(std::vector<Channel<T>*>& inputs, Channel<T>& output) {
    std::atomic<size_t> active_inputs = inputs.size();
    
    for (auto* in : inputs) {
        [](Channel<T>* in, Channel<T>* out, std::atomic<size_t>& active) -> Task<void> {
            while (true) {
                auto value = co_await in->receive();
                if (!value) break;
                co_await out->send(*value);
            }
            if (--active == 0) {
                out->close();
            }
        }(in, &output, active_inputs);
    }
    
    co_return;
}

} // namespace corolib
