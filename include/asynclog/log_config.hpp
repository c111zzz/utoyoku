#pragma once

#include "log_level.hpp"
#include "log_formatter.hpp"
#include "log_file.hpp"
#include <string>
#include <memory>
#include <fstream>
#include <sstream>
#include <map>

namespace asynclog {

// 日志配置类
class LogConfig {
public:
    // 输出目标
    enum class OutputTarget {
        Console,    // 控制台
        File,       // 文件
        Both        // 两者都输出
    };
    
    LogConfig()
        : level_(LogLevel::INFO)
        , target_(OutputTarget::Console)
        , formatter_type_("pattern")
        , pattern_("%t [%L] [%T] %m (%f:%n)")
        , filename_("app.log")
        , rotate_policy_(LogFile::RotatePolicy::Size)
        , max_file_size_(10 * 1024 * 1024)  // 10MB
        , max_backup_files_(5)
        , flush_interval_sec_(3)
        , max_buffer_size_(1000)
        , async_mode_(true)
        , console_color_(true) {}
    
    // 从配置文件加载
    static LogConfig fromFile(const std::string& filename) {
        LogConfig config;
        config.loadFromFile(filename);
        return config;
    }
    
    // 加载配置文件
    void loadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return; // 使用默认配置
        }
        
        std::string line;
        while (std::getline(file, line)) {
            // 跳过空行和注释
            if (line.empty() || line[0] == '#') {
                continue;
            }
            
            // 解析键值对
            size_t pos = line.find('=');
            if (pos == std::string::npos) {
                continue;
            }
            
            std::string key = trim(line.substr(0, pos));
            std::string value = trim(line.substr(pos + 1));
            
            parseOption(key, value);
        }
    }
    
    // 保存配置文件
    void saveToFile(const std::string& filename) const {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return;
        }
        
        file << "# AsyncLog Configuration File\n\n";
        
        file << "# Log Level: TRACE, DEBUG, INFO, WARNING, ERROR, FATAL\n";
        file << "level = " << LogLevelUtils::toString(level_) << "\n\n";
        
        file << "# Output Target: console, file, both\n";
        file << "target = " << targetToString(target_) << "\n\n";
        
        file << "# Formatter Type: pattern, json, color\n";
        file << "formatter = " << formatter_type_ << "\n\n";
        
        file << "# Pattern (for pattern formatter)\n";
        file << "pattern = " << pattern_ << "\n\n";
        
        file << "# Log File Settings\n";
        file << "filename = " << filename_ << "\n";
        file << "rotate_policy = " << rotatePolicyToString(rotate_policy_) << "\n";
        file << "max_file_size = " << max_file_size_ << "\n";
        file << "max_backup_files = " << max_backup_files_ << "\n\n";
        
        file << "# Performance Settings\n";
        file << "flush_interval = " << flush_interval_sec_ << "\n";
        file << "max_buffer_size = " << max_buffer_size_ << "\n";
        file << "async_mode = " << (async_mode_ ? "true" : "false") << "\n\n";
        
        file << "# Console Settings\n";
        file << "console_color = " << (console_color_ ? "true" : "false") << "\n";
    }
    
    // Setter方法
    void setLevel(LogLevel level) { level_ = level; }
    void setTarget(OutputTarget target) { target_ = target; }
    void setFormatterType(const std::string& type) { formatter_type_ = type; }
    void setPattern(const std::string& pattern) { pattern_ = pattern; }
    void setFilename(const std::string& filename) { filename_ = filename; }
    void setRotatePolicy(LogFile::RotatePolicy policy) { rotate_policy_ = policy; }
    void setMaxFileSize(size_t size) { max_file_size_ = size; }
    void setMaxBackupFiles(size_t count) { max_backup_files_ = count; }
    void setFlushInterval(int seconds) { flush_interval_sec_ = seconds; }
    void setMaxBufferSize(size_t size) { max_buffer_size_ = size; }
    void setAsyncMode(bool async) { async_mode_ = async; }
    void setConsoleColor(bool color) { console_color_ = color; }
    
    // Getter方法
    LogLevel getLevel() const { return level_; }
    OutputTarget getTarget() const { return target_; }
    std::string getFormatterType() const { return formatter_type_; }
    std::string getPattern() const { return pattern_; }
    std::string getFilename() const { return filename_; }
    LogFile::RotatePolicy getRotatePolicy() const { return rotate_policy_; }
    size_t getMaxFileSize() const { return max_file_size_; }
    size_t getMaxBackupFiles() const { return max_backup_files_; }
    int getFlushInterval() const { return flush_interval_sec_; }
    size_t getMaxBufferSize() const { return max_buffer_size_; }
    bool isAsyncMode() const { return async_mode_; }
    bool isConsoleColor() const { return console_color_; }
    
    // 创建格式化器
    std::unique_ptr<LogFormatter> createFormatter() const {
        if (formatter_type_ == "json") {
            return std::make_unique<JsonFormatter>();
        } else if (formatter_type_ == "color") {
            return std::make_unique<ColorFormatter>();
        } else {
            return std::make_unique<PatternFormatter>(pattern_);
        }
    }
    
    // 创建日志文件配置
    LogFile::Config createFileConfig() const {
        LogFile::Config config;
        config.policy = rotate_policy_;
        config.max_size = max_file_size_;
        config.max_files = max_backup_files_;
        return config;
    }
    
private:
    void parseOption(const std::string& key, const std::string& value) {
        if (key == "level") {
            level_ = LogLevelUtils::fromString(value);
        } else if (key == "target") {
            target_ = stringToTarget(value);
        } else if (key == "formatter") {
            formatter_type_ = value;
        } else if (key == "pattern") {
            pattern_ = value;
        } else if (key == "filename") {
            filename_ = value;
        } else if (key == "rotate_policy") {
            rotate_policy_ = stringToRotatePolicy(value);
        } else if (key == "max_file_size") {
            max_file_size_ = std::stoull(value);
        } else if (key == "max_backup_files") {
            max_backup_files_ = std::stoull(value);
        } else if (key == "flush_interval") {
            flush_interval_sec_ = std::stoi(value);
        } else if (key == "max_buffer_size") {
            max_buffer_size_ = std::stoull(value);
        } else if (key == "async_mode") {
            async_mode_ = (value == "true" || value == "1");
        } else if (key == "console_color") {
            console_color_ = (value == "true" || value == "1");
        }
    }
    
    static std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            return "";
        }
        size_t last = str.find_last_not_of(" \t\r\n");
        return str.substr(first, last - first + 1);
    }
    
    static std::string targetToString(OutputTarget target) {
        switch (target) {
            case OutputTarget::Console: return "console";
            case OutputTarget::File: return "file";
            case OutputTarget::Both: return "both";
            default: return "console";
        }
    }
    
    static OutputTarget stringToTarget(const std::string& str) {
        if (str == "file") return OutputTarget::File;
        if (str == "both") return OutputTarget::Both;
        return OutputTarget::Console;
    }
    
    static std::string rotatePolicyToString(LogFile::RotatePolicy policy) {
        switch (policy) {
            case LogFile::RotatePolicy::Size: return "size";
            case LogFile::RotatePolicy::Time: return "time";
            case LogFile::RotatePolicy::Daily: return "daily";
            case LogFile::RotatePolicy::None: return "none";
            default: return "size";
        }
    }
    
    static LogFile::RotatePolicy stringToRotatePolicy(const std::string& str) {
        if (str == "time") return LogFile::RotatePolicy::Time;
        if (str == "daily") return LogFile::RotatePolicy::Daily;
        if (str == "none") return LogFile::RotatePolicy::None;
        return LogFile::RotatePolicy::Size;
    }
    
    LogLevel level_;
    OutputTarget target_;
    std::string formatter_type_;
    std::string pattern_;
    std::string filename_;
    LogFile::RotatePolicy rotate_policy_;
    size_t max_file_size_;
    size_t max_backup_files_;
    int flush_interval_sec_;
    size_t max_buffer_size_;
    bool async_mode_;
    bool console_color_;
};

} // namespace asynclog
