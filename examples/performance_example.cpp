#include <asynclog/asynclog.hpp>
#include <iostream>
#include <chrono>
#include <vector>
#include <thread>

using namespace asynclog;

// 性能测试函数
void performanceTest(int numMessages, int numThreads) {
    std::cout << "Performance Test: " << numMessages << " messages, " 
              << numThreads << " threads" << std::endl;
    
    // 初始化日志器
    AsyncLogger::instance().initialize("logs/perf_test.log", LogLevel::INFO);
    AsyncLogger::instance().setMaxBufferSize(10000);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> threads;
    int messagesPerThread = numMessages / numThreads;
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([t, messagesPerThread]() {
            for (int i = 0; i < messagesPerThread; ++i) {
                LOG_INFO("Thread " + std::to_string(t) + 
                        " message " + std::to_string(i) +
                        " - This is a test log message with some content to simulate real usage");
            }
        });
    }
    
    // 等待所有线程完成
    for (auto& thread : threads) {
        thread.join();
    }
    
    // 停止日志器（确保所有日志都写入）
    AsyncLogger::instance().stop();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    double msgsPerSecond = (numMessages * 1000.0) / duration.count();
    
    std::cout << "  Total time: " << duration.count() << " ms" << std::endl;
    std::cout << "  Messages per second: " << static_cast<int>(msgsPerSecond) << std::endl;
    std::cout << "  Average latency: " << (duration.count() * 1000.0 / numMessages) << " us" << std::endl;
    std::cout << std::endl;
}

// 对比测试：同步 vs 异步
void comparisonTest() {
    std::cout << "=== Comparison: Sync vs Async ===" << std::endl;
    
    const int numMessages = 100000;
    
    // 异步测试
    {
        std::cout << "Async logging:" << std::endl;
        AsyncLogger::instance().initialize("logs/async_test.log", LogLevel::INFO);
        
        auto start = std::chrono::high_resolution_clock::now();
        
        for (int i = 0; i < numMessages; ++i) {
            LOG_INFO("Async message " + std::to_string(i));
        }
        
        AsyncLogger::instance().stop();
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "  Time: " << duration.count() << " ms" << std::endl;
        std::cout << "  Throughput: " << (numMessages * 1000 / duration.count()) << " msgs/sec" << std::endl;
    }
    
    std::cout << std::endl;
    
    // 模拟同步测试（直接写入文件）
    {
        std::cout << "Sync logging (simulated):" << std::endl;
        
        auto start = std::chrono::high_resolution_clock::now();
        
        std::ofstream file("logs/sync_test.log");
        for (int i = 0; i < numMessages; ++i) {
            file << "Sync message " << i << std::endl;
        }
        file.close();
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "  Time: " << duration.count() << " ms" << std::endl;
        std::cout << "  Throughput: " << (numMessages * 1000 / duration.count()) << " msgs/sec" << std::endl;
    }
    
    std::cout << std::endl;
}

// 缓冲区大小影响测试
void bufferSizeTest() {
    std::cout << "=== Buffer Size Impact Test ===" << std::endl;
    
    const int numMessages = 50000;
    std::vector<size_t> bufferSizes = {100, 500, 1000, 5000, 10000};
    
    for (size_t bufferSize : bufferSizes) {
        AsyncLogger::instance().initialize("logs/buffer_test.log", LogLevel::INFO);
        AsyncLogger::instance().setMaxBufferSize(bufferSize);
        
        auto start = std::chrono::high_resolution_clock::now();
        
        for (int i = 0; i < numMessages; ++i) {
            LOG_INFO("Message " + std::to_string(i));
        }
        
        AsyncLogger::instance().stop();
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "Buffer size " << bufferSize << ": " 
                  << duration.count() << " ms ("
                  << (numMessages * 1000 / duration.count()) << " msgs/sec)" << std::endl;
    }
    
    std::cout << std::endl;
}

int main() {
    std::cout << "=== AsyncLog Performance Test ===" << std::endl;
    std::cout << std::endl;
    
    // 单线程性能测试
    performanceTest(100000, 1);
    
    // 多线程性能测试
    performanceTest(100000, 4);
    performanceTest(100000, 8);
    
    // 对比测试
    comparisonTest();
    
    // 缓冲区大小测试
    bufferSizeTest();
    
    std::cout << "Performance tests completed." << std::endl;
    
    return 0;
}
