#include <asynclog/asynclog.hpp>
#include <iostream>
#include <cassert>
#include <string>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>

using namespace asynclog;

#define TEST_ASSERT(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "TEST FAILED: " << #condition << " at line " << __LINE__ << std::endl; \
            return false; \
        } \
    } while(0)

#define TEST_ASSERT_EQ(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            std::cerr << "TEST FAILED: Expected " << (expected) << " but got " << (actual) \
                      << " at line " << __LINE__ << std::endl; \
            return false; \
        } \
    } while(0)

// 测试 LockFreeQueue 基本功能
bool test_lockfree_queue_basic() {
    std::cout << "Testing LockFreeQueue basic functionality..." << std::endl;
    
    LockFreeQueue<int> queue;
    
    // 测试空队列
    int value;
    TEST_ASSERT(queue.empty());
    TEST_ASSERT(!queue.pop(value));
    TEST_ASSERT_EQ(0, queue.size());
    
    // 测试入队
    queue.push(1);
    queue.push(2);
    queue.push(3);
    
    TEST_ASSERT(!queue.empty());
    
    // 测试出队
    TEST_ASSERT(queue.pop(value));
    TEST_ASSERT_EQ(1, value);
    
    TEST_ASSERT(queue.pop(value));
    TEST_ASSERT_EQ(2, value);
    
    TEST_ASSERT(queue.pop(value));
    TEST_ASSERT_EQ(3, value);
    
    // 队列应该为空
    TEST_ASSERT(queue.empty());
    TEST_ASSERT(!queue.pop(value));
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LockFreeQueue 移动语义
bool test_lockfree_queue_move() {
    std::cout << "Testing LockFreeQueue move semantics..." << std::endl;
    
    LockFreeQueue<std::string> queue;
    
    std::string str1 = "Hello";
    std::string str2 = "World";
    
    queue.push(std::move(str1));
    queue.push(std::move(str2));
    
    std::string result1, result2;
    TEST_ASSERT(queue.pop(result1));
    TEST_ASSERT_EQ(std::string("Hello"), result1);
    
    TEST_ASSERT(queue.pop(result2));
    TEST_ASSERT_EQ(std::string("World"), result2);
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LockFreeQueue emplace
bool test_lockfree_queue_emplace() {
    std::cout << "Testing LockFreeQueue emplace..." << std::endl;
    
    struct TestStruct {
        int a;
        std::string b;
        
        TestStruct(int a_, std::string b_) : a(a_), b(std::move(b_)) {}
    };
    
    LockFreeQueue<TestStruct> queue;
    
    queue.emplace(1, "one");
    queue.emplace(2, "two");
    
    TestStruct value{0, ""};
    TEST_ASSERT(queue.pop(value));
    TEST_ASSERT_EQ(1, value.a);
    TEST_ASSERT_EQ(std::string("one"), value.b);
    
    TEST_ASSERT(queue.pop(value));
    TEST_ASSERT_EQ(2, value.a);
    TEST_ASSERT_EQ(std::string("two"), value.b);
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LockFreeQueue 单生产者单消费者
bool test_lockfree_queue_spsc() {
    std::cout << "Testing LockFreeQueue single producer single consumer..." << std::endl;
    
    LockFreeQueue<int> queue;
    const int numItems = 10000;
    
    std::thread producer([&queue, numItems]() {
        for (int i = 0; i < numItems; ++i) {
            queue.push(i);
        }
    });
    
    std::thread consumer([&queue, numItems]() {
        int count = 0;
        int value;
        while (count < numItems) {
            if (queue.pop(value)) {
                TEST_ASSERT_EQ(count, value);
                ++count;
            }
        }
    });
    
    producer.join();
    consumer.join();
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LockFreeQueue 多生产者多消费者
bool test_lockfree_queue_mpmc() {
    std::cout << "Testing LockFreeQueue multi producer multi consumer..." << std::endl;
    
    LockFreeQueue<int> queue;
    const int numProducers = 4;
    const int numConsumers = 4;
    const int itemsPerProducer = 1000;
    
    std::atomic<int> produced{0};
    std::atomic<int> consumed{0};
    
    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;
    
    // 启动生产者
    for (int p = 0; p < numProducers; ++p) {
        producers.emplace_back([p, &queue, &produced]() {
            for (int i = 0; i < itemsPerProducer; ++i) {
                queue.push(p * itemsPerProducer + i);
                ++produced;
            }
        });
    }
    
    // 启动消费者
    for (int c = 0; c < numConsumers; ++c) {
        consumers.emplace_back([&queue, &consumed, numProducers, itemsPerProducer]() {
            int value;
            while (consumed.load() < numProducers * itemsPerProducer) {
                if (queue.pop(value)) {
                    ++consumed;
                }
            }
        });
    }
    
    // 等待所有线程完成
    for (auto& t : producers) {
        t.join();
    }
    for (auto& t : consumers) {
        t.join();
    }
    
    TEST_ASSERT_EQ(numProducers * itemsPerProducer, produced.load());
    TEST_ASSERT_EQ(numProducers * itemsPerProducer, consumed.load());
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LockFreeQueue 性能
bool test_lockfree_queue_performance() {
    std::cout << "Testing LockFreeQueue performance..." << std::endl;
    
    LockFreeQueue<int> queue;
    const int numItems = 1000000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 生产
    std::thread producer([&queue, numItems]() {
        for (int i = 0; i < numItems; ++i) {
            queue.push(i);
        }
    });
    
    // 消费
    std::thread consumer([&queue, numItems]() {
        int count = 0;
        int value;
        while (count < numItems) {
            if (queue.pop(value)) {
                ++count;
            }
        }
    });
    
    producer.join();
    consumer.join();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    double opsPerSecond = (numItems * 2.0 * 1000) / duration.count();  // 入队+出队
    
    std::cout << "  PASSED (" << numItems << " items, " << duration.count() << " ms, " 
              << static_cast<int>(opsPerSecond) << " ops/sec)" << std::endl;
    return true;
}

// 测试 BatchLockFreeQueue
bool test_batch_lockfree_queue() {
    std::cout << "Testing BatchLockFreeQueue..." << std::endl;
    
    BatchLockFreeQueue<int> queue(100);
    
    // 测试单元素操作
    queue.push(1);
    queue.push(2);
    queue.push(3);
    
    int value;
    TEST_ASSERT(queue.pop(value));
    TEST_ASSERT_EQ(1, value);
    
    // 测试批量入队
    std::vector<int> batch = {4, 5, 6, 7, 8};
    queue.push_batch(batch.begin(), batch.end());
    
    // 测试批量出队
    std::vector<int> results;
    size_t count = queue.pop_batch(std::back_inserter(results), 10);
    
    TEST_ASSERT(count >= 4);  // 至少应该出队4个元素
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LockFreeQueue 内存安全
bool test_lockfree_queue_memory_safety() {
    std::cout << "Testing LockFreeQueue memory safety..." << std::endl;
    
    // 测试大量入队出队操作，检查内存泄漏
    {
        LockFreeQueue<std::string> queue;
        
        for (int round = 0; round < 100; ++round) {
            // 入队
            for (int i = 0; i < 1000; ++i) {
                queue.push("Test string " + std::to_string(i));
            }
            
            // 出队
            std::string value;
            for (int i = 0; i < 1000; ++i) {
                queue.pop(value);
            }
        }
    }
    
    // 如果程序没有崩溃或内存错误，测试通过
    std::cout << "  PASSED" << std::endl;
    return true;
}

int main() {
    std::cout << "=== LockFreeQueue Tests ===" << std::endl;
    std::cout << std::endl;
    
    int passed = 0;
    int failed = 0;
    
    if (test_lockfree_queue_basic()) passed++; else failed++;
    if (test_lockfree_queue_move()) passed++; else failed++;
    if (test_lockfree_queue_emplace()) passed++; else failed++;
    if (test_lockfree_queue_spsc()) passed++; else failed++;
    if (test_lockfree_queue_mpmc()) passed++; else failed++;
    if (test_lockfree_queue_performance()) passed++; else failed++;
    if (test_batch_lockfree_queue()) passed++; else failed++;
    if (test_lockfree_queue_memory_safety()) passed++; else failed++;
    
    std::cout << std::endl;
    std::cout << "=== Test Summary ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}
