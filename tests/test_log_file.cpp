#include <asynclog/asynclog.hpp>
#include <iostream>
#include <cassert>
#include <string>
#include <filesystem>
#include <fstream>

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

// 清理测试文件
void cleanup_test_files() {
    std::filesystem::remove_all("test_logs");
}

// 测试 LogFile 基本功能
bool test_log_file_basic() {
    std::cout << "Testing LogFile basic functionality..." << std::endl;
    
    cleanup_test_files();
    
    {
        LogFile logFile("test_logs/basic.log");
        TEST_ASSERT(logFile.is_open());
        
        logFile.write("Test message 1\n");
        logFile.write("Test message 2\n");
        
        logFile.close();
    }
    
    // 验证文件内容
    std::ifstream file("test_logs/basic.log");
    TEST_ASSERT(file.is_open());
    
    std::string line1, line2;
    std::getline(file, line1);
    std::getline(file, line2);
    
    TEST_ASSERT_EQ(std::string("Test message 1"), line1);
    TEST_ASSERT_EQ(std::string("Test message 2"), line2);
    
    file.close();
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogFile 追加模式
bool test_log_file_append() {
    std::cout << "Testing LogFile append mode..." << std::endl;
    
    cleanup_test_files();
    
    // 第一次写入
    {
        LogFile logFile("test_logs/append.log");
        logFile.write("First line\n");
    }
    
    // 第二次写入（应该追加）
    {
        LogFile logFile("test_logs/append.log");
        logFile.write("Second line\n");
    }
    
    // 验证文件内容
    std::ifstream file("test_logs/append.log");
    TEST_ASSERT(file.is_open());
    
    std::string line1, line2;
    std::getline(file, line1);
    std::getline(file, line2);
    
    TEST_ASSERT_EQ(std::string("First line"), line1);
    TEST_ASSERT_EQ(std::string("Second line"), line2);
    
    file.close();
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogFile 大小轮转
bool test_log_file_size_rotation() {
    std::cout << "Testing LogFile size-based rotation..." << std::endl;
    
    cleanup_test_files();
    
    LogFile::Config config;
    config.policy = LogFile::RotatePolicy::Size;
    config.max_size = 100;  // 100 bytes for testing
    config.max_files = 3;
    
    {
        LogFile logFile("test_logs/rotation.log", config);
        
        // 写入足够的数据触发轮转
        for (int i = 0; i < 10; ++i) {
            logFile.write("This is a test message that will trigger rotation when the file size exceeds the limit.\n");
        }
    }
    
    // 验证轮转文件存在
    TEST_ASSERT(std::filesystem::exists("test_logs/rotation.log"));
    TEST_ASSERT(std::filesystem::exists("test_logs/rotation.log.1"));
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogFile 获取大小
bool test_log_file_size() {
    std::cout << "Testing LogFile size..." << std::endl;
    
    cleanup_test_files();
    
    {
        LogFile logFile("test_logs/size.log");
        
        size_t initialSize = logFile.size();
        TEST_ASSERT_EQ(0, initialSize);
        
        logFile.write("Hello, World!\n");
        logFile.flush();
        
        size_t newSize = logFile.size();
        TEST_ASSERT(newSize > 0);
    }
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogFile 获取文件名
bool test_log_file_filename() {
    std::cout << "Testing LogFile filename..." << std::endl;
    
    cleanup_test_files();
    
    {
        LogFile logFile("test_logs/filename.log");
        TEST_ASSERT_EQ(std::string("test_logs/filename.log"), logFile.getFilename());
    }
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogFile 配置
bool test_log_file_config() {
    std::cout << "Testing LogFile config..." << std::endl;
    
    cleanup_test_files();
    
    LogFile::Config config;
    config.policy = LogFile::RotatePolicy::Size;
    config.max_size = 1024;
    config.max_files = 5;
    
    {
        LogFile logFile("test_logs/config.log", config);
        logFile.write("Test message\n");
        
        // 修改配置
        LogFile::Config newConfig;
        newConfig.policy = LogFile::RotatePolicy::None;
        logFile.setConfig(newConfig);
    }
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogFile 刷新
bool test_log_file_flush() {
    std::cout << "Testing LogFile flush..." << std::endl;
    
    cleanup_test_files();
    
    {
        LogFile logFile("test_logs/flush.log");
        logFile.write("Test message\n");
        logFile.flush();
        
        // 验证文件内容已写入
        std::ifstream file("test_logs/flush.log");
        TEST_ASSERT(file.is_open());
        
        std::string line;
        std::getline(file, line);
        TEST_ASSERT_EQ(std::string("Test message"), line);
        
        file.close();
    }
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogFile 手动轮转
bool test_log_file_manual_rotation() {
    std::cout << "Testing LogFile manual rotation..." << std::endl;
    
    cleanup_test_files();
    
    LogFile::Config config;
    config.policy = LogFile::RotatePolicy::Size;
    config.max_size = 10000;  // 较大的限制
    config.max_files = 3;
    
    {
        LogFile logFile("test_logs/manual_rotation.log", config);
        logFile.write("First file content\n");
        
        // 手动轮转
        logFile.rotate();
        
        logFile.write("Second file content\n");
    }
    
    // 验证轮转文件存在
    TEST_ASSERT(std::filesystem::exists("test_logs/manual_rotation.log"));
    TEST_ASSERT(std::filesystem::exists("test_logs/manual_rotation.log.1"));
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

int main() {
    std::cout << "=== LogFile Tests ===" << std::endl;
    std::cout << std::endl;
    
    int passed = 0;
    int failed = 0;
    
    if (test_log_file_basic()) passed++; else failed++;
    if (test_log_file_append()) passed++; else failed++;
    if (test_log_file_size_rotation()) passed++; else failed++;
    if (test_log_file_size()) passed++; else failed++;
    if (test_log_file_filename()) passed++; else failed++;
    if (test_log_file_config()) passed++; else failed++;
    if (test_log_file_flush()) passed++; else failed++;
    if (test_log_file_manual_rotation()) passed++; else failed++;
    
    cleanup_test_files();
    
    std::cout << std::endl;
    std::cout << "=== Test Summary ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}
