#pragma once

#include <string>
#include <ostream>

namespace asynclog {

// 日志级别枚举
enum class LogLevel {
    TRACE = 0,    // 最详细的跟踪信息
    DEBUG = 1,    // 调试信息
    INFO = 2,     // 一般信息
    WARNING = 3,  // 警告信息
    ERROR = 4,    // 错误信息
    FATAL = 5     // 致命错误
};

// 日志级别工具类
class LogLevelUtils {
public:
    // 将日志级别转换为字符串
    static const char* toString(LogLevel level) {
        switch (level) {
            case LogLevel::TRACE:   return "TRACE";
            case LogLevel::DEBUG:   return "DEBUG";
            case LogLevel::INFO:    return "INFO";
            case LogLevel::WARNING: return "WARNING";
            case LogLevel::ERROR:   return "ERROR";
            case LogLevel::FATAL:   return "FATAL";
            default:                return "UNKNOWN";
        }
    }
    
    // 将日志级别转换为短字符串
    static const char* toShortString(LogLevel level) {
        switch (level) {
            case LogLevel::TRACE:   return "T";
            case LogLevel::DEBUG:   return "D";
            case LogLevel::INFO:    return "I";
            case LogLevel::WARNING: return "W";
            case LogLevel::ERROR:   return "E";
            case LogLevel::FATAL:   return "F";
            default:                return "?";
        }
    }
    
    // 从字符串解析日志级别
    static LogLevel fromString(const std::string& str) {
        if (str == "TRACE" || str == "trace") return LogLevel::TRACE;
        if (str == "DEBUG" || str == "debug") return LogLevel::DEBUG;
        if (str == "INFO" || str == "info") return LogLevel::INFO;
        if (str == "WARNING" || str == "warning" || str == "WARN" || str == "warn") return LogLevel::WARNING;
        if (str == "ERROR" || str == "error") return LogLevel::ERROR;
        if (str == "FATAL" || str == "fatal") return LogLevel::FATAL;
        return LogLevel::INFO; // 默认级别
    }
    
    // 获取日志级别的颜色代码（用于终端输出）
    static const char* getColorCode(LogLevel level) {
        switch (level) {
            case LogLevel::TRACE:   return "\033[37m";   // 白色
            case LogLevel::DEBUG:   return "\033[36m";   // 青色
            case LogLevel::INFO:    return "\033[32m";   // 绿色
            case LogLevel::WARNING: return "\033[33m";   // 黄色
            case LogLevel::ERROR:   return "\033[31m";   // 红色
            case LogLevel::FATAL:   return "\033[35m";   // 紫色
            default:                return "\033[0m";    // 默认
        }
    }
    
    // 重置颜色代码
    static const char* getResetCode() {
        return "\033[0m";
    }
    
    // 比较两个日志级别
    static bool isEnabled(LogLevel current, LogLevel threshold) {
        return static_cast<int>(current) >= static_cast<int>(threshold);
    }
};

// 重载输出运算符
inline std::ostream& operator<<(std::ostream& os, LogLevel level) {
    os << LogLevelUtils::toString(level);
    return os;
}

} // namespace asynclog
