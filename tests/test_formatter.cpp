#include <asynclog/asynclog.hpp>
#include <iostream>
#include <cassert>
#include <string>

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
            std::cerr << "TEST FAILED: String '" << (str) << "' does not contain '" << (substr) \
                      << "' at line " << __LINE__ << std::endl; \
            return false; \
        } \
    } while(0)

// 测试 PatternFormatter 基本功能
bool test_pattern_formatter_basic() {
    std::cout << "Testing PatternFormatter basic functionality..." << std::endl;
    
    PatternFormatter formatter("%t [%L] %m");
    LogMessage msg(LogLevel::INFO, "Test message");
    
    std::string result = formatter.format(msg);
    
    // 检查结果包含时间戳、级别和消息
    TEST_ASSERT_CONTAINS(result, "INFO");
    TEST_ASSERT_CONTAINS(result, "Test message");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 PatternFormatter 不同格式
bool test_pattern_formatter_patterns() {
    std::cout << "Testing PatternFormatter different patterns..." << std::endl;
    
    LogMessage msg(LogLevel::WARNING, "Warning message");
    
    // 测试短级别格式
    {
        PatternFormatter formatter("[%L] %m");
        std::string result = formatter.format(msg);
        TEST_ASSERT_CONTAINS(result, "W");
        TEST_ASSERT_CONTAINS(result, "Warning message");
    }
    
    // 测试文件和行号
    {
        PatternFormatter formatter("%f:%n %m");
        std::string result = formatter.format(msg);
        TEST_ASSERT_CONTAINS(result, "Warning message");
    }
    
    // 测试线程ID
    {
        PatternFormatter formatter("[%T] %m");
        std::string result = formatter.format(msg);
        TEST_ASSERT_CONTAINS(result, "Warning message");
    }
    
    // 测试函数名
    {
        PatternFormatter formatter("%F %m");
        std::string result = formatter.format(msg);
        TEST_ASSERT_CONTAINS(result, "Warning message");
    }
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 PatternFormatter 设置新模式
bool test_pattern_formatter_set_pattern() {
    std::cout << "Testing PatternFormatter setPattern..." << std::endl;
    
    PatternFormatter formatter("%t %m");
    LogMessage msg(LogLevel::ERROR, "Error message");
    
    std::string result1 = formatter.format(msg);
    TEST_ASSERT_CONTAINS(result1, "Error message");
    
    // 更改模式
    formatter.setPattern("[%L] %m");
    std::string result2 = formatter.format(msg);
    TEST_ASSERT_CONTAINS(result2, "ERROR");
    TEST_ASSERT_CONTAINS(result2, "Error message");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 JsonFormatter
bool test_json_formatter() {
    std::cout << "Testing JsonFormatter..." << std::endl;
    
    JsonFormatter formatter;
    LogMessage msg(LogLevel::DEBUG, "Debug message");
    
    std::string result = formatter.format(msg);
    
    // 检查JSON格式
    TEST_ASSERT_CONTAINS(result, "{");
    TEST_ASSERT_CONTAINS(result, "}");
    TEST_ASSERT_CONTAINS(result, "\"timestamp\"");
    TEST_ASSERT_CONTAINS(result, "\"level\"");
    TEST_ASSERT_CONTAINS(result, "\"message\"");
    TEST_ASSERT_CONTAINS(result, "\"DEBUG\"");
    TEST_ASSERT_CONTAINS(result, "Debug message");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 JsonFormatter 转义
bool test_json_formatter_escaping() {
    std::cout << "Testing JsonFormatter escaping..." << std::endl;
    
    JsonFormatter formatter;
    LogMessage msg(LogLevel::INFO, "Message with \"quotes\" and \\ backslash");
    
    std::string result = formatter.format(msg);
    
    // 检查转义字符
    TEST_ASSERT_CONTAINS(result, "\\\"");  // 转义的引号
    TEST_ASSERT_CONTAINS(result, "\\\\");  // 转义的反斜杠
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 ColorFormatter
bool test_color_formatter() {
    std::cout << "Testing ColorFormatter..." << std::endl;
    
    ColorFormatter formatter;
    LogMessage msg(LogLevel::FATAL, "Fatal message");
    
    std::string result = formatter.format(msg);
    
    // 检查包含消息内容
    TEST_ASSERT_CONTAINS(result, "Fatal message");
    TEST_ASSERT_CONTAINS(result, "F");  // 短级别
    
    // 检查包含ANSI颜色代码
    TEST_ASSERT_CONTAINS(result, "\033[");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试不同日志级别的格式化
bool test_formatter_levels() {
    std::cout << "Testing formatter with different levels..." << std::endl;
    
    PatternFormatter formatter("[%L] %m");
    
    // 测试所有级别
    LogMessage trace_msg(LogLevel::TRACE, "Trace");
    LogMessage debug_msg(LogLevel::DEBUG, "Debug");
    LogMessage info_msg(LogLevel::INFO, "Info");
    LogMessage warning_msg(LogLevel::WARNING, "Warning");
    LogMessage error_msg(LogLevel::ERROR, "Error");
    LogMessage fatal_msg(LogLevel::FATAL, "Fatal");
    
    TEST_ASSERT_CONTAINS(formatter.format(trace_msg), "TRACE");
    TEST_ASSERT_CONTAINS(formatter.format(debug_msg), "DEBUG");
    TEST_ASSERT_CONTAINS(formatter.format(info_msg), "INFO");
    TEST_ASSERT_CONTAINS(formatter.format(warning_msg), "WARNING");
    TEST_ASSERT_CONTAINS(formatter.format(error_msg), "ERROR");
    TEST_ASSERT_CONTAINS(formatter.format(fatal_msg), "FATAL");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试时间戳格式化
bool test_timestamp_formatting() {
    std::cout << "Testing timestamp formatting..." << std::endl;
    
    PatternFormatter formatter("%t %m");
    LogMessage msg(LogLevel::INFO, "Test");
    
    std::string result = formatter.format(msg);
    
    // 检查时间戳格式 (YYYY-MM-DD HH:MM:SS.mmm)
    TEST_ASSERT(result.length() > 20);  // 至少包含时间戳和消息
    TEST_ASSERT_CONTAINS(result, "Test");
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

int main() {
    std::cout << "=== Formatter Tests ===" << std::endl;
    std::cout << std::endl;
    
    int passed = 0;
    int failed = 0;
    
    if (test_pattern_formatter_basic()) passed++; else failed++;
    if (test_pattern_formatter_patterns()) passed++; else failed++;
    if (test_pattern_formatter_set_pattern()) passed++; else failed++;
    if (test_json_formatter()) passed++; else failed++;
    if (test_json_formatter_escaping()) passed++; else failed++;
    if (test_color_formatter()) passed++; else failed++;
    if (test_formatter_levels()) passed++; else failed++;
    if (test_timestamp_formatting()) passed++; else failed++;
    
    std::cout << std::endl;
    std::cout << "=== Test Summary ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}
