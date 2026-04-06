#include <asynclog/asynclog.hpp>
#include <iostream>
#include <cassert>
#include <string>

using namespace asynclog;

// 简单的测试宏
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

// 测试日志级别转换
bool test_log_level_conversion() {
    std::cout << "Testing log level conversion..." << std::endl;
    
    // 测试 toString
    TEST_ASSERT(std::string(LogLevelUtils::toString(LogLevel::TRACE)) == "TRACE");
    TEST_ASSERT(std::string(LogLevelUtils::toString(LogLevel::DEBUG)) == "DEBUG");
    TEST_ASSERT(std::string(LogLevelUtils::toString(LogLevel::INFO)) == "INFO");
    TEST_ASSERT(std::string(LogLevelUtils::toString(LogLevel::WARNING)) == "WARNING");
    TEST_ASSERT(std::string(LogLevelUtils::toString(LogLevel::ERROR)) == "ERROR");
    TEST_ASSERT(std::string(LogLevelUtils::toString(LogLevel::FATAL)) == "FATAL");
    
    // 测试 toShortString
    TEST_ASSERT(std::string(LogLevelUtils::toShortString(LogLevel::TRACE)) == "T");
    TEST_ASSERT(std::string(LogLevelUtils::toShortString(LogLevel::DEBUG)) == "D");
    TEST_ASSERT(std::string(LogLevelUtils::toShortString(LogLevel::INFO)) == "I");
    TEST_ASSERT(std::string(LogLevelUtils::toShortString(LogLevel::WARNING)) == "W");
    TEST_ASSERT(std::string(LogLevelUtils::toShortString(LogLevel::ERROR)) == "E");
    TEST_ASSERT(std::string(LogLevelUtils::toShortString(LogLevel::FATAL)) == "F");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试日志级别解析
bool test_log_level_parsing() {
    std::cout << "Testing log level parsing..." << std::endl;
    
    // 测试 fromString
    TEST_ASSERT(LogLevelUtils::fromString("TRACE") == LogLevel::TRACE);
    TEST_ASSERT(LogLevelUtils::fromString("DEBUG") == LogLevel::DEBUG);
    TEST_ASSERT(LogLevelUtils::fromString("INFO") == LogLevel::INFO);
    TEST_ASSERT(LogLevelUtils::fromString("WARNING") == LogLevel::WARNING);
    TEST_ASSERT(LogLevelUtils::fromString("ERROR") == LogLevel::ERROR);
    TEST_ASSERT(LogLevelUtils::fromString("FATAL") == LogLevel::FATAL);
    
    // 测试小写
    TEST_ASSERT(LogLevelUtils::fromString("trace") == LogLevel::TRACE);
    TEST_ASSERT(LogLevelUtils::fromString("debug") == LogLevel::DEBUG);
    TEST_ASSERT(LogLevelUtils::fromString("info") == LogLevel::INFO);
    
    // 测试别名
    TEST_ASSERT(LogLevelUtils::fromString("WARN") == LogLevel::WARNING);
    TEST_ASSERT(LogLevelUtils::fromString("warn") == LogLevel::WARNING);
    
    // 测试默认值
    TEST_ASSERT(LogLevelUtils::fromString("UNKNOWN") == LogLevel::INFO);
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试日志级别比较
bool test_log_level_comparison() {
    std::cout << "Testing log level comparison..." << std::endl;
    
    // 测试 isEnabled
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::TRACE, LogLevel::TRACE) == true);
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::DEBUG, LogLevel::TRACE) == true);
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::INFO, LogLevel::DEBUG) == true);
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::WARNING, LogLevel::INFO) == true);
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::ERROR, LogLevel::WARNING) == true);
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::FATAL, LogLevel::ERROR) == true);
    
    // 测试禁用情况
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::TRACE, LogLevel::DEBUG) == false);
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::DEBUG, LogLevel::INFO) == false);
    TEST_ASSERT(LogLevelUtils::isEnabled(LogLevel::INFO, LogLevel::WARNING) == false);
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试日志级别顺序
bool test_log_level_order() {
    std::cout << "Testing log level order..." << std::endl;
    
    // 确保日志级别顺序正确
    TEST_ASSERT(static_cast<int>(LogLevel::TRACE) < static_cast<int>(LogLevel::DEBUG));
    TEST_ASSERT(static_cast<int>(LogLevel::DEBUG) < static_cast<int>(LogLevel::INFO));
    TEST_ASSERT(static_cast<int>(LogLevel::INFO) < static_cast<int>(LogLevel::WARNING));
    TEST_ASSERT(static_cast<int>(LogLevel::WARNING) < static_cast<int>(LogLevel::ERROR));
    TEST_ASSERT(static_cast<int>(LogLevel::ERROR) < static_cast<int>(LogLevel::FATAL));
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试颜色代码
bool test_color_codes() {
    std::cout << "Testing color codes..." << std::endl;
    
    // 测试颜色代码不为空
    TEST_ASSERT(std::string(LogLevelUtils::getColorCode(LogLevel::TRACE)) != "");
    TEST_ASSERT(std::string(LogLevelUtils::getColorCode(LogLevel::DEBUG)) != "");
    TEST_ASSERT(std::string(LogLevelUtils::getColorCode(LogLevel::INFO)) != "");
    TEST_ASSERT(std::string(LogLevelUtils::getColorCode(LogLevel::WARNING)) != "");
    TEST_ASSERT(std::string(LogLevelUtils::getColorCode(LogLevel::ERROR)) != "");
    TEST_ASSERT(std::string(LogLevelUtils::getColorCode(LogLevel::FATAL)) != "");
    
    // 测试重置代码
    TEST_ASSERT(std::string(LogLevelUtils::getResetCode()) != "");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

int main() {
    std::cout << "=== Log Level Tests ===" << std::endl;
    std::cout << std::endl;
    
    int passed = 0;
    int failed = 0;
    
    if (test_log_level_conversion()) passed++; else failed++;
    if (test_log_level_parsing()) passed++; else failed++;
    if (test_log_level_comparison()) passed++; else failed++;
    if (test_log_level_order()) passed++; else failed++;
    if (test_color_codes()) passed++; else failed++;
    
    std::cout << std::endl;
    std::cout << "=== Test Summary ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}
