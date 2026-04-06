#include <asynclog/asynclog.hpp>
#include <iostream>
#include <cassert>
#include <string>
#include <filesystem>
#include <fstream>
#include <thread>
#include <chrono>

using namespace asynclog;

#define TEST_ASSERT(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "TEST FAILED: " << #condition << " at line " << __LINE__ << std::endl; \
            return false; \
        } \
    } while(0)

#define TEST_ASSERT_CONTAINS(str, substr) \
    do { \
        if ((str).find(substr) == std::string::npos) { \
            std::cerr << "TEST FAILED: String does not contain '" << (substr) \
                      << "' at line " << __LINE__ << std::endl; \
            return false; \
        } \
    } while(0)

// 清理测试文件
void cleanup_test_files() {
    std::filesystem::remove_all("test_logs");
    std::filesystem::create_directory("test_logs");
}

// 读取文件内容
std::string read_file_content(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return "";
    }
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    return content;
}

// 测试 AsyncLogger 基本功能
bool test_async_logger_basic() {
    std::cout << "Testing AsyncLogger basic functionality..." << std::endl;
    
    cleanup_test_files();
    
    AsyncLogger::instance().initialize("test_logs/async_basic.log", LogLevel::INFO);
    
    LOG_INFO("Test message 1");
    LOG_INFO("Test message 2");
    
    AsyncLogger::instance().stop();
    
    // 等待文件写入完成
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::string content = read_file_content("test_logs/async_basic.log");
    
    TEST_ASSERT_CONTAINS(content, "Test message 1");
    TEST_ASSERT_CONTAINS(content, "Test message 2");
    TEST_ASSERT_CONTAINS(content, "INFO");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 AsyncLogger 日志级别过滤
bool test_async_logger_level_filter() {
    std::cout << "Testing AsyncLogger level filtering..." << std::endl;
    
    cleanup_test_files();
    
    AsyncLogger::instance().initialize("test_logs/async_filter.log", LogLevel::WARNING);
    
    LOG_TRACE("Trace message");  // 应该被过滤
    LOG_DEBUG("Debug message");  // 应该被过滤
    LOG_INFO("Info message");    // 应该被过滤
    LOG_WARNING("Warning message");  // 应该被记录
    LOG_ERROR("Error message");      // 应该被记录
    
    AsyncLogger::instance().stop();
    
    // 等待文件写入完成
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::string content = read_file_content("test_logs/async_filter.log");
    
    // 检查高级别日志存在
    TEST_ASSERT_CONTAINS(content, "Warning message");
    TEST_ASSERT_CONTAINS(content, "Error message");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 AsyncLogger 设置日志级别
bool test_async_logger_set_level() {
    std::cout << "Testing AsyncLogger setLevel..." << std::endl;
    
    cleanup_test_files();
    
    AsyncLogger::instance().initialize("test_logs/async_set_level.log", LogLevel::ERROR);
    
    LOG_WARNING("Warning before level change");  // 应该被过滤
    
    // 更改日志级别
    AsyncLogger::instance().setLevel(LogLevel::INFO);
    
    LOG_INFO("Info after level change");     // 应该被记录
    LOG_WARNING("Warning after level change");  // 应该被记录
    
    AsyncLogger::instance().stop();
    
    // 等待文件写入完成
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::string content = read_file_content("test_logs/async_set_level.log");
    
    TEST_ASSERT_CONTAINS(content, "Info after level change");
    TEST_ASSERT_CONTAINS(content, "Warning after level change");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 AsyncLogger 多线程安全
bool test_async_logger_multithread() {
    std::cout << "Testing AsyncLogger multi-thread safety..." << std::endl;
    
    cleanup_test_files();
    
    AsyncLogger::instance().initialize("test_logs/async_multithread.log", LogLevel::INFO);
    AsyncLogger::instance().setMaxBufferSize(1000);
    
    const int numThreads = 4;
    const int messagesPerThread = 100;
    
    std::vector<std::thread> threads;
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([t, messagesPerThread]() {
            for (int i = 0; i < messagesPerThread; ++i) {
                LOG_INFO("Thread " + std::to_string(t) + " Message " + std::to_string(i));
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    AsyncLogger::instance().stop();
    
    // 等待文件写入完成
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    std::string content = read_file_content("test_logs/async_multithread.log");
    
    // 验证所有线程的消息都被记录
    for (int t = 0; t < numThreads; ++t) {
        std::string threadStr = "Thread " + std::to_string(t);
        TEST_ASSERT_CONTAINS(content, threadStr);
    }
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 AsyncLogger 刷新功能
bool test_async_logger_flush() {
    std::cout << "Testing AsyncLogger flush..." << std::endl;
    
    cleanup_test_files();
    
    AsyncLogger::instance().initialize("test_logs/async_flush.log", LogLevel::INFO);
    AsyncLogger::instance().setFlushInterval(std::chrono::seconds(10));  // 设置较长的刷新间隔
    
    LOG_INFO("Message before flush");
    
    // 手动刷新
    AsyncLogger::instance().flush();
    
    // 检查文件内容
    std::string content = read_file_content("test_logs/async_flush.log");
    TEST_ASSERT_CONTAINS(content, "Message before flush");
    
    AsyncLogger::instance().stop();
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 AsyncLogger 控制台输出
bool test_async_logger_console() {
    std::cout << "Testing AsyncLogger console output..." << std::endl;
    
    // 注意：这个测试主要检查不会崩溃
    AsyncLogger::instance().initializeConsole(LogLevel::INFO, std::make_unique<PatternFormatter>("%t [%L] %m"));
    
    LOG_INFO("Console test message 1");
    LOG_WARNING("Console test message 2");
    
    AsyncLogger::instance().stop();
    
    std::cout << "  PASSED (check console output above)" << std::endl;
    return true;
}

// 测试 AsyncLogger 重复初始化
bool test_async_logger_reinitialize() {
    std::cout << "Testing AsyncLogger reinitialize..." << std::endl;
    
    cleanup_test_files();
    
    // 第一次初始化
    AsyncLogger::instance().initialize("test_logs/async_reinit1.log", LogLevel::INFO);
    LOG_INFO("Message in first file");
    AsyncLogger::instance().stop();
    
    // 第二次初始化
    AsyncLogger::instance().initialize("test_logs/async_reinit2.log", LogLevel::INFO);
    LOG_INFO("Message in second file");
    AsyncLogger::instance().stop();
    
    // 等待文件写入完成
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // 验证两个文件的内容
    std::string content1 = read_file_content("test_logs/async_reinit1.log");
    std::string content2 = read_file_content("test_logs/async_reinit2.log");
    
    TEST_ASSERT_CONTAINS(content1, "Message in first file");
    TEST_ASSERT_CONTAINS(content2, "Message in second file");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 AsyncLogger 大量日志
bool test_async_logger_high_volume() {
    std::cout << "Testing AsyncLogger high volume..." << std::endl;
    
    cleanup_test_files();
    
    AsyncLogger::instance().initialize("test_logs/async_volume.log", LogLevel::INFO);
    AsyncLogger::instance().setMaxBufferSize(10000);
    
    const int numMessages = 10000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < numMessages; ++i) {
        LOG_INFO("High volume message " + std::to_string(i));
    }
    
    AsyncLogger::instance().stop();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    // 等待文件写入完成
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    std::string content = read_file_content("test_logs/async_volume.log");
    
    // 验证最后一条消息
    TEST_ASSERT_CONTAINS(content, "High volume message 9999");
    
    std::cout << "  PASSED (" << numMessages << " messages in " << duration.count() << " ms)" << std::endl;
    return true;
}

int main() {
    std::cout << "=== AsyncLogger Tests ===" << std::endl;
    std::cout << std::endl;
    
    int passed = 0;
    int failed = 0;
    
    if (test_async_logger_basic()) passed++; else failed++;
    if (test_async_logger_level_filter()) passed++; else failed++;
    if (test_async_logger_set_level()) passed++; else failed++;
    if (test_async_logger_multithread()) passed++; else failed++;
    if (test_async_logger_flush()) passed++; else failed++;
    if (test_async_logger_console()) passed++; else failed++;
    if (test_async_logger_reinitialize()) passed++; else failed++;
    if (test_async_logger_high_volume()) passed++; else failed++;
    
    cleanup_test_files();
    
    std::cout << std::endl;
    std::cout << "=== Test Summary ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}
