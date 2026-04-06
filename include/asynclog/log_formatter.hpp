#pragma once

#include "log_message.hpp"
#include <string>
#include <sstream>
#include <functional>
#include <vector>

namespace asynclog {

// 格式化标志枚举
enum class FormatFlag {
    Timestamp,      // %t - 时间戳
    Level,          // %l - 日志级别
    ShortLevel,     // %L - 短日志级别
    Message,        // %m - 消息内容
    File,           // %f - 文件名
    Line,           // %n - 行号
    Function,       // %F - 函数名
    ThreadId,       // %T - 线程ID
    NewLine,        // %N - 换行
    Percent         // %% - 百分号
};

// 日志格式化器基类
class LogFormatter {
public:
    virtual ~LogFormatter() = default;
    
    // 格式化日志消息
    virtual std::string format(const LogMessage& msg) const = 0;
};

// 模式格式化器 - 支持自定义格式模式
class PatternFormatter : public LogFormatter {
public:
    explicit PatternFormatter(const std::string& pattern = "%t [%L] [%T] %m (%f:%n)")
        : pattern_(pattern) {
        parsePattern();
    }
    
    std::string format(const LogMessage& msg) const override {
        std::ostringstream oss;
        
        for (const auto& token : tokens_) {
            switch (token.flag) {
                case FormatFlag::Timestamp:
                    oss << msg.getTimestampString();
                    break;
                case FormatFlag::Level:
                    oss << LogLevelUtils::toString(msg.level);
                    break;
                case FormatFlag::ShortLevel:
                    oss << LogLevelUtils::toShortString(msg.level);
                    break;
                case FormatFlag::Message:
                    oss << msg.message;
                    break;
                case FormatFlag::File:
                    oss << msg.getFileName();
                    break;
                case FormatFlag::Line:
                    oss << msg.line;
                    break;
                case FormatFlag::Function:
                    oss << msg.function;
                    break;
                case FormatFlag::ThreadId:
                    oss << msg.getThreadIdString();
                    break;
                case FormatFlag::NewLine:
                    oss << '\n';
                    break;
                case FormatFlag::Percent:
                    oss << '%';
                    break;
            }
            
            if (!token.literal.empty()) {
                oss << token.literal;
            }
        }
        
        return oss.str();
    }
    
    void setPattern(const std::string& pattern) {
        pattern_ = pattern;
        parsePattern();
    }
    
private:
    struct Token {
        FormatFlag flag;
        std::string literal;
    };
    
    void parsePattern() {
        tokens_.clear();
        size_t i = 0;
        
        while (i < pattern_.size()) {
            if (pattern_[i] == '%' && i + 1 < pattern_.size()) {
                char next = pattern_[i + 1];
                Token token;
                
                switch (next) {
                    case 't': token.flag = FormatFlag::Timestamp; break;
                    case 'l': token.flag = FormatFlag::Level; break;
                    case 'L': token.flag = FormatFlag::ShortLevel; break;
                    case 'm': token.flag = FormatFlag::Message; break;
                    case 'f': token.flag = FormatFlag::File; break;
                    case 'n': token.flag = FormatFlag::Line; break;
                    case 'F': token.flag = FormatFlag::Function; break;
                    case 'T': token.flag = FormatFlag::ThreadId; break;
                    case 'N': token.flag = FormatFlag::NewLine; break;
                    case '%': token.flag = FormatFlag::Percent; break;
                    default:
                        token.flag = FormatFlag::Percent;
                        token.literal = std::string(1, next);
                        break;
                }
                
                tokens_.push_back(token);
                i += 2;
            } else {
                // 收集字面量
                std::string literal;
                while (i < pattern_.size() && pattern_[i] != '%') {
                    literal += pattern_[i];
                    ++i;
                }
                
                if (!literal.empty()) {
                    Token token;
                    token.flag = FormatFlag::Percent; // 占位
                    token.literal = literal;
                    tokens_.push_back(token);
                }
            }
        }
    }
    
    std::string pattern_;
    std::vector<Token> tokens_;
};

// JSON格式化器 - 输出JSON格式
class JsonFormatter : public LogFormatter {
public:
    std::string format(const LogMessage& msg) const override {
        std::ostringstream oss;
        oss << "{";
        oss << "\"timestamp\":\"" << msg.getTimestampString() << "\",";
        oss << "\"level\":\"" << LogLevelUtils::toString(msg.level) << "\",";
        oss << "\"message\":\"" << escapeJson(msg.message) << "\",";
        oss << "\"file\":\"" << msg.getFileName() << "\",";
        oss << "\"line\":" << msg.line << ",";
        oss << "\"function\":\"" << msg.function << "\",";
        oss << "\"thread\":\"" << msg.getThreadIdString() << "\"";
        oss << "}";
        return oss.str();
    }
    
private:
    std::string escapeJson(const std::string& str) const {
        std::ostringstream oss;
        for (char c : str) {
            switch (c) {
                case '"': oss << "\\\""; break;
                case '\\': oss << "\\\\"; break;
                case '\b': oss << "\\b"; break;
                case '\f': oss << "\\f"; break;
                case '\n': oss << "\\n"; break;
                case '\r': oss << "\\r"; break;
                case '\t': oss << "\\t"; break;
                default:
                    if (c >= 0x20 && c <= 0x7E) {
                        oss << c;
                    } else {
                        oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << (int)(unsigned char)c;
                    }
            }
        }
        return oss.str();
    }
};

// 彩色格式化器 - 终端输出带颜色
class ColorFormatter : public LogFormatter {
public:
    std::string format(const LogMessage& msg) const override {
        std::ostringstream oss;
        
        // 添加颜色
        oss << LogLevelUtils::getColorCode(msg.level);
        
        // 格式化内容
        oss << msg.getTimestampString() << " ";
        oss << "[" << LogLevelUtils::toShortString(msg.level) << "] ";
        oss << "[" << msg.getThreadIdString() << "] ";
        oss << msg.message;
        
        // 重置颜色
        oss << LogLevelUtils::getResetCode();
        
        return oss.str();
    }
};

} // namespace asynclog
