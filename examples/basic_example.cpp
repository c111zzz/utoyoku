#include <asynclog/asynclog.hpp>
#include <iostream>
#include <thread>
#include <chrono>

using namespace asynclog;

int main() {
    std::cout << "=== AsyncLog Basic Example ===" << std::endl;
    
    // 初始化日志器 - 输出到文件
    AsyncLogger::instance().initialize("logs/app.log", LogLevel::DEBUG);
    
    // 记录不同级别的日志
    LOG_TRACE("This is a trace message");
    LOG_DEBUG("This is a debug message");
    LOG_INFO("This is an info message");
    LOG_WARNING("This is a warning message");
    LOG_ERROR("This is an error message");
    LOG_FATAL("This is a fatal message");
    
    // 记录带变量的日志
    int userId = 12345;
    std::string username = "john_doe";
    LOG_INFO("User login: id=" + std::to_string(userId) + ", username=" + username);
    
    // 模拟一些业务逻辑
    for (int i = 0; i < 10; ++i) {
        LOG_DEBUG("Processing item " + std::to_string(i));
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    
    LOG_INFO("Processing completed");
    
    // 停止日志器（会自动刷新缓冲区）
    AsyncLogger::instance().stop();
    
    std::cout << "Logs written to logs/app.log" << std::endl;
    
    return 0;
}
