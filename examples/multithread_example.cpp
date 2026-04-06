#include <asynclog/asynclog.hpp>
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>

using namespace asynclog;

// 多线程日志测试
void multiThreadTest(int numThreads, int messagesPerThread) {
    std::cout << "Multi-thread test: " << numThreads << " threads, " 
              << messagesPerThread << " messages each" << std::endl;
    
    AsyncLogger::instance().initialize("logs/multithread.log", LogLevel::INFO);
    
    std::atomic<int> completedThreads{0};
    std::vector<std::thread> threads;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([t, messagesPerThread, &completedThreads]() {
            for (int i = 0; i < messagesPerThread; ++i) {
                LOG_INFO("Thread-" + std::to_string(t) + " Message-" + std::to_string(i) +
                        " - Testing concurrent logging from multiple threads");
            }
            completedThreads++;
        });
    }
    
    // 等待所有线程完成
    for (auto& thread : threads) {
        thread.join();
    }
    
    AsyncLogger::instance().stop();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    int totalMessages = numThreads * messagesPerThread;
    double msgsPerSecond = (totalMessages * 1000.0) / duration.count();
    
    std::cout << "  Total messages: " << totalMessages << std::endl;
    std::cout << "  Total time: " << duration.count() << " ms" << std::endl;
    std::cout << "  Throughput: " << static_cast<int>(msgsPerSecond) << " msgs/sec" << std::endl;
    std::cout << std::endl;
}

// 生产者-消费者模式测试
void producerConsumerTest(int numProducers, int numConsumers, int totalMessages) {
    std::cout << "Producer-Consumer test: " << numProducers << " producers, " 
              << numConsumers << " consumers" << std::endl;
    
    AsyncLogger::instance().initialize("logs/producer_consumer.log", LogLevel::DEBUG);
    AsyncLogger::instance().setMaxBufferSize(1000);
    
    std::atomic<int> produced{0};
    std::atomic<int> consumed{0};
    std::atomic<bool> done{false};
    
    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 启动生产者
    for (int p = 0; p < numProducers; ++p) {
        producers.emplace_back([p, totalMessages, &produced]() {
            int messagesPerProducer = totalMessages / numProducers;
            for (int i = 0; i < messagesPerProducer; ++i) {
                LOG_DEBUG("Producer-" + std::to_string(p) + " producing item " + std::to_string(i));
                produced++;
            }
        });
    }
    
    // 启动消费者（这里消费者只是模拟，实际由后台线程处理）
    for (int c = 0; c < numConsumers; ++c) {
        consumers.emplace_back([c, &consumed, &done]() {
            while (!done || consumed.load() < produced.load()) {
                // 模拟消费操作
                consumed++;
                std::this_thread::sleep_for(std::chrono::microseconds(1));
            }
        });
    }
    
    // 等待生产者完成
    for (auto& thread : producers) {
        thread.join();
    }
    
    done = true;
    
    // 等待消费者完成
    for (auto& thread : consumers) {
        thread.join();
    }
    
    AsyncLogger::instance().stop();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    double msgsPerSecond = (totalMessages * 1000.0) / duration.count();
    
    std::cout << "  Total messages: " << totalMessages << std::endl;
    std::cout << "  Total time: " << duration.count() << " ms" << std::endl;
    std::cout << "  Throughput: " << static_cast<int>(msgsPerSecond) << " msgs/sec" << std::endl;
    std::cout << std::endl;
}

// 竞争条件测试
void raceConditionTest(int numThreads) {
    std::cout << "Race condition test: " << numThreads << " threads" << std::endl;
    
    AsyncLogger::instance().initialize("logs/race_condition.log", LogLevel::INFO);
    
    std::vector<std::thread> threads;
    std::atomic<int> counter{0};
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([t, &counter]() {
            for (int i = 0; i < 1000; ++i) {
                int current = ++counter;
                LOG_INFO("Thread-" + std::to_string(t) + " Counter-" + std::to_string(current));
                
                // 模拟一些工作
                if (i % 100 == 0) {
                    std::this_thread::yield();
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    AsyncLogger::instance().stop();
    
    std::cout << "  Final counter value: " << counter.load() << std::endl;
    std::cout << "  Expected value: " << (numThreads * 1000) << std::endl;
    std::cout << "  Race condition test completed." << std::endl;
    std::cout << std::endl;
}

// 日志级别过滤测试
void logLevelFilterTest(int numThreads) {
    std::cout << "Log level filter test" << std::endl;
    
    AsyncLogger::instance().initialize("logs/level_filter.log", LogLevel::WARNING);
    
    std::vector<std::thread> threads;
    std::atomic<int> traceCount{0};
    std::atomic<int> debugCount{0};
    std::atomic<int> infoCount{0};
    std::atomic<int> warningCount{0};
    std::atomic<int> errorCount{0};
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([t, &traceCount, &debugCount, &infoCount, &warningCount, &errorCount]() {
            for (int i = 0; i < 100; ++i) {
                LOG_TRACE("Trace message from thread " + std::to_string(t));
                traceCount++;
                
                LOG_DEBUG("Debug message from thread " + std::to_string(t));
                debugCount++;
                
                LOG_INFO("Info message from thread " + std::to_string(t));
                infoCount++;
                
                LOG_WARNING("Warning message from thread " + std::to_string(t));
                warningCount++;
                
                LOG_ERROR("Error message from thread " + std::to_string(t));
                errorCount++;
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    AsyncLogger::instance().stop();
    
    std::cout << "  Trace messages (filtered): " << traceCount.load() << std::endl;
    std::cout << "  Debug messages (filtered): " << debugCount.load() << std::endl;
    std::cout << "  Info messages (filtered): " << infoCount.load() << std::endl;
    std::cout << "  Warning messages (logged): " << warningCount.load() << std::endl;
    std::cout << "  Error messages (logged): " << errorCount.load() << std::endl;
    std::cout << "  Log level filter test completed." << std::endl;
    std::cout << std::endl;
}

// 压力测试
void stressTest(int durationSeconds) {
    std::cout << "Stress test: " << durationSeconds << " seconds" << std::endl;
    
    AsyncLogger::instance().initialize("logs/stress_test.log", LogLevel::INFO);
    AsyncLogger::instance().setMaxBufferSize(10000);
    
    std::atomic<bool> running{true};
    std::atomic<int> messageCount{0};
    
    const int numThreads = std::thread::hardware_concurrency();
    std::vector<std::thread> threads;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([t, &running, &messageCount]() {
            int localCount = 0;
            while (running) {
                LOG_INFO("Stress test message from thread " + std::to_string(t) + 
                        " count " + std::to_string(localCount++));
                messageCount++;
            }
        });
    }
    
    // 运行指定时间
    std::this_thread::sleep_for(std::chrono::seconds(durationSeconds));
    running = false;
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    AsyncLogger::instance().stop();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    double msgsPerSecond = (messageCount.load() * 1000.0) / duration.count();
    
    std::cout << "  Total messages: " << messageCount.load() << std::endl;
    std::cout << "  Duration: " << duration.count() << " ms" << std::endl;
    std::cout << "  Average throughput: " << static_cast<int>(msgsPerSecond) << " msgs/sec" << std::endl;
    std::cout << "  Stress test completed." << std::endl;
    std::cout << std::endl;
}

int main() {
    std::cout << "=== AsyncLog Multi-thread Example ===" << std::endl;
    std::cout << std::endl;
    
    // 基本多线程测试
    multiThreadTest(4, 1000);
    multiThreadTest(8, 500);
    
    // 生产者-消费者测试
    producerConsumerTest(4, 2, 10000);
    
    // 竞争条件测试
    raceConditionTest(8);
    
    // 日志级别过滤测试
    logLevelFilterTest(4);
    
    // 压力测试（5秒）
    stressTest(5);
    
    std::cout << "All multi-thread tests completed." << std::endl;
    
    return 0;
}
