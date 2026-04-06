#pragma once

#include "log_level.hpp"
#include <string>
#include <chrono>
#include <sstream>
#include <thread>
#include <source_location>

namespace asynclog {

// 日志消息结构
struct LogMessage {
    LogLevel level;
    std::string message;
    std::chrono::system_clock::time_point timestamp;
    std::thread::id threadId;
    std::string file;
    int line;
    std::string function;
    
    LogMessage() = default;
    
    LogMessage(LogLevel lvl, std::string msg, 
               const std::source_location& loc = std::source_location::current())
        : level(lvl)
        , message(std::move(msg))
        , timestamp(std::chrono::system_clock::now())
        , threadId(std::this_thread::get_id())
        , file(loc.file_name())
        , line(loc.line())
        , function(loc.function_name())
    {}
    
    // 获取时间戳字符串
    std::string getTimestampString() const {
        auto time_t = std::chrono::system_clock::to_time_t(timestamp);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            timestamp.time_since_epoch()) % 1000;
        
        std::tm tm;
#ifdef _WIN32
        localtime_s(&tm, &time_t);
#else
        localtime_r(&time_t, &tm);
#endif
        
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d.%03lld",
            tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
            tm.tm_hour, tm.tm_min, tm.tm_sec, ms.count());
        
        return std::string(buffer);
    }
    
    // 获取线程ID字符串
    std::string getThreadIdString() const {
        std::ostringstream oss;
        oss << threadId;
        return oss.str();
    }
    
    // 获取文件名（不含路径）
    std::string getFileName() const {
        size_t pos = file.find_last_of("/\\");
        if (pos != std::string::npos) {
            return file.substr(pos + 1);
        }
        return file;
    }
};

} // namespace asynclog
