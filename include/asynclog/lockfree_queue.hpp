#pragma once

#include <atomic>
#include <memory>
#include <vector>
#include <cassert>

namespace asynclog {

// 无锁队列节点
template<typename T>
struct Node {
    T data;
    std::atomic<Node<T>*> next;
    
    template<typename... Args>
    explicit Node(Args&&... args)
        : data(std::forward<Args>(args)...)
        , next(nullptr)
    {}
};

// 基于MSQueue算法的无锁队列
template<typename T>
class LockFreeQueue {
public:
    LockFreeQueue() {
        Node<T>* dummy = new Node<T>();
        head_.store(dummy);
        tail_.store(dummy);
    }
    
    ~LockFreeQueue() {
        while (Node<T>* old_head = head_.load()) {
            head_.store(old_head->next.load());
            delete old_head;
        }
    }
    
    // 禁止拷贝和移动
    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue& operator=(const LockFreeQueue&) = delete;
    
    // 入队操作
    template<typename... Args>
    void emplace(Args&&... args) {
        Node<T>* new_node = new Node<T>(std::forward<Args>(args)...);
        
        while (true) {
            Node<T>* tail = tail_.load(std::memory_order_acquire);
            Node<T>* next = tail->next.load(std::memory_order_acquire);
            
            // 检查tail是否仍然是最新的
            if (tail == tail_.load(std::memory_order_acquire)) {
                if (next == nullptr) {
                    // 尝试将新节点链接到队列尾部
                    if (tail->next.compare_exchange_weak(next, new_node,
                            std::memory_order_release,
                            std::memory_order_relaxed)) {
                        // 尝试更新tail指针
                        tail_.compare_exchange_strong(tail, new_node,
                            std::memory_order_release,
                            std::memory_order_relaxed);
                        size_.fetch_add(1, std::memory_order_relaxed);
                        return;
                    }
                } else {
                    // tail落后了，尝试更新tail
                    tail_.compare_exchange_strong(tail, next,
                        std::memory_order_release,
                        std::memory_order_relaxed);
                }
            }
        }
    }
    
    // 入队操作（拷贝）
    void push(const T& value) {
        emplace(value);
    }
    
    // 入队操作（移动）
    void push(T&& value) {
        emplace(std::move(value));
    }
    
    // 出队操作
    bool pop(T& value) {
        while (true) {
            Node<T>* head = head_.load(std::memory_order_acquire);
            Node<T>* tail = tail_.load(std::memory_order_acquire);
            Node<T>* next = head->next.load(std::memory_order_acquire);
            
            // 检查head是否仍然是最新的
            if (head == head_.load(std::memory_order_acquire)) {
                if (head == tail) {
                    // 队列为空或tail落后
                    if (next == nullptr) {
                        return false; // 队列为空
                    }
                    // 更新tail
                    tail_.compare_exchange_strong(tail, next,
                        std::memory_order_release,
                        std::memory_order_relaxed);
                } else {
                    // 队列非空
                    if (next != nullptr) {
                        value = std::move(next->data);
                        // 尝试更新head
                        if (head_.compare_exchange_weak(head, next,
                                std::memory_order_release,
                                std::memory_order_relaxed)) {
                            size_.fetch_sub(1, std::memory_order_relaxed);
                            // 安全删除旧head节点（可以使用Hazard Pointer优化）
                            delete head;
                            return true;
                        }
                    }
                }
            }
        }
    }
    
    // 尝试出队（非阻塞）
    bool try_pop(T& value) {
        return pop(value);
    }
    
    // 检查队列是否为空
    bool empty() const {
        Node<T>* head = head_.load(std::memory_order_acquire);
        Node<T>* tail = tail_.load(std::memory_order_acquire);
        return head == tail;
    }
    
    // 获取队列大小（近似值）
    size_t size() const {
        return size_.load(std::memory_order_relaxed);
    }
    
private:
    std::atomic<Node<T>*> head_;
    std::atomic<Node<T>*> tail_;
    std::atomic<size_t> size_{0};
};

// 批量无锁队列 - 支持批量入队和出队
template<typename T>
class BatchLockFreeQueue {
public:
    explicit BatchLockFreeQueue(size_t batch_size = 100)
        : batch_size_(batch_size) {}
    
    // 批量入队
    template<typename Iterator>
    void push_batch(Iterator begin, Iterator end) {
        std::vector<T> batch;
        batch.reserve(batch_size_);
        
        for (auto it = begin; it != end; ++it) {
            batch.push_back(*it);
            if (batch.size() >= batch_size_) {
                flush_batch(batch);
            }
        }
        
        if (!batch.empty()) {
            flush_batch(batch);
        }
    }
    
    // 批量出队
    template<typename OutputIterator>
    size_t pop_batch(OutputIterator out, size_t max_count) {
        size_t count = 0;
        T value;
        
        while (count < max_count && queue_.pop(value)) {
            *out++ = std::move(value);
            ++count;
        }
        
        return count;
    }
    
    // 单元素入队
    void push(const T& value) {
        queue_.push(value);
    }
    
    void push(T&& value) {
        queue_.push(std::move(value));
    }
    
    // 单元素出队
    bool pop(T& value) {
        return queue_.pop(value);
    }
    
    bool empty() const {
        return queue_.empty();
    }
    
    size_t size() const {
        return queue_.size();
    }
    
private:
    void flush_batch(std::vector<T>& batch) {
        for (auto& item : batch) {
            queue_.push(std::move(item));
        }
        batch.clear();
    }
    
    LockFreeQueue<T> queue_;
    size_t batch_size_;
};

} // namespace asynclog
