#include <asynclog/asynclog.hpp>
#include <iostream>

using namespace asynclog;

int main() {
    std::cout << "=== AsyncLog Console Example ===" << std::endl;
    std::cout << "This example demonstrates colored console output." << std::endl;
    std::cout << std::endl;
    
    // 初始化日志器 - 输出到控制台（带颜色）
    AsyncLogger::instance().initializeConsole(LogLevel::TRACE, std::make_unique<ColorFormatter>());
    
    // 记录不同级别的日志（带颜色）
    LOG_TRACE("Trace message - most detailed information");
    LOG_DEBUG("Debug message - debugging information");
    LOG_INFO("Info message - general information");
    LOG_WARNING("Warning message - potential issues");
    LOG_ERROR("Error message - something went wrong");
    LOG_FATAL("Fatal message - critical error");
    
    std::cout << std::endl;
    std::cout << "=== Pattern Formatter Example ===" << std::endl;
    
    // 停止当前日志器
    AsyncLogger::instance().stop();
    
    // 使用自定义格式模式
    auto formatter = std::make_unique<PatternFormatter>("[%L] %t - %m");
    AsyncLogger::instance().initializeConsole(LogLevel::INFO, std::move(formatter));
    
    LOG_INFO("Custom format pattern example");
    LOG_WARNING("Another message with custom format");
    
    std::cout << std::endl;
    std::cout << "=== JSON Formatter Example ===" << std::endl;
    
    // 停止当前日志器
    AsyncLogger::instance().stop();
    
    // 使用JSON格式
    AsyncLogger::instance().initializeConsole(LogLevel::INFO, std::make_unique<JsonFormatter>());
    
    LOG_INFO("JSON formatted log message");
    LOG_ERROR("Error with JSON format: failed to connect");
    
    AsyncLogger::instance().stop();
    
    return 0;
}
