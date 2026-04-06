#pragma once

#include <string>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <mutex>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace asynclog {

// 日志文件管理类
class LogFile {
public:
    // 轮转策略枚举
    enum class RotatePolicy {
        Size,       // 按文件大小轮转
        Time,       // 按时间轮转
        Daily,      // 按天轮转
        None        // 不轮转
    };
    
    struct Config {
        RotatePolicy policy = RotatePolicy::Size;
        size_t max_size = 10 * 1024 * 1024;  // 10MB
        size_t max_files = 5;                 // 最多保留5个备份文件
        std::chrono::hours rotate_interval{24}; // 轮转间隔（默认24小时）
    };
    
    explicit LogFile(const std::string& filename, const Config& config = Config())
        : filename_(filename)
        , config_(config)
        , current_size_(0)
        , last_rotate_(std::chrono::system_clock::now()) {
        
        // 确保目录存在
        std::filesystem::path path(filename);
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path());
        }
        
        // 打开文件
        open();
    }
    
    ~LogFile() {
        close();
    }
    
    // 禁止拷贝，允许移动
    LogFile(const LogFile&) = delete;
    LogFile& operator=(const LogFile&) = delete;
    
    LogFile(LogFile&& other) noexcept
        : filename_(std::move(other.filename_))
        , config_(other.config_)
        , file_(std::move(other.file_))
        , current_size_(other.current_size_)
        , last_rotate_(other.last_rotate_) {}
    
    LogFile& operator=(LogFile&& other) noexcept {
        if (this != &other) {
            close();
            filename_ = std::move(other.filename_);
            config_ = other.config_;
            file_ = std::move(other.file_);
            current_size_ = other.current_size_;
            last_rotate_ = other.last_rotate_;
        }
        return *this;
    }
    
    // 写入数据
    void write(const std::string& data) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        if (!is_open()) {
            open();
        }
        
        // 检查是否需要轮转
        if (should_rotate(data.size())) {
            rotate();
        }
        
        // 写入数据
        file_ << data;
        if (!file_.good()) {
            // 写入失败，尝试重新打开
            open();
            file_ << data;
        }
        
        current_size_ += data.size();
    }
    
    // 刷新缓冲区
    void flush() {
        std::unique_lock<std::mutex> lock(mutex_);
        if (file_.is_open()) {
            file_.flush();
        }
    }
    
    // 关闭文件
    void close() {
        std::unique_lock<std::mutex> lock(mutex_);
        if (file_.is_open()) {
            file_.flush();
            file_.close();
        }
    }
    
    // 检查文件是否打开
    bool is_open() const {
        return file_.is_open();
    }
    
    // 手动轮转
    void rotate() {
        std::unique_lock<std::mutex> lock(mutex_);
        rotate_unlocked();
    }
    
    // 获取当前文件大小
    size_t size() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return current_size_;
    }
    
    // 获取文件名
    std::string getFilename() const {
        return filename_;
    }
    
    // 设置配置
    void setConfig(const Config& config) {
        std::unique_lock<std::mutex> lock(mutex_);
        config_ = config;
    }
    
private:
    void open() {
        if (file_.is_open()) {
            file_.close();
        }
        
        file_.open(filename_, std::ios::out | std::ios::app);
        
        if (file_.is_open()) {
            // 获取当前文件大小
            file_.seekp(0, std::ios::end);
            current_size_ = file_.tellp();
        }
    }
    
    bool should_rotate(size_t data_size) {
        switch (config_.policy) {
            case RotatePolicy::Size:
                return current_size_ + data_size > config_.max_size;
            
            case RotatePolicy::Time: {
                auto now = std::chrono::system_clock::now();
                auto elapsed = now - last_rotate_;
                return elapsed >= config_.rotate_interval;
            }
            
            case RotatePolicy::Daily: {
                auto now = std::chrono::system_clock::now();
                auto now_time_t = std::chrono::system_clock::to_time_t(now);
                auto last_time_t = std::chrono::system_clock::to_time_t(last_rotate_);
                
                std::tm now_tm, last_tm;
#ifdef _WIN32
                localtime_s(&now_tm, &now_time_t);
                localtime_s(&last_tm, &last_time_t);
#else
                localtime_r(&now_time_t, &now_tm);
                localtime_r(&last_time_t, &last_tm);
#endif
                
                return now_tm.tm_yday != last_tm.tm_yday ||
                       now_tm.tm_year != last_tm.tm_year;
            }
            
            case RotatePolicy::None:
            default:
                return false;
        }
    }
    
    void rotate_unlocked() {
        if (!file_.is_open()) {
            return;
        }
        
        // 关闭当前文件
        file_.flush();
        file_.close();
        
        // 重命名现有备份文件
        for (int i = static_cast<int>(config_.max_files) - 1; i > 0; --i) {
            std::string old_name = getBackupFilename(i - 1);
            std::string new_name = getBackupFilename(i);
            
            if (std::filesystem::exists(old_name)) {
                if (std::filesystem::exists(new_name)) {
                    std::filesystem::remove(new_name);
                }
                std::filesystem::rename(old_name, new_name);
            }
        }
        
        // 重命名当前文件
        std::string backup_name = getBackupFilename(0);
        if (std::filesystem::exists(filename_)) {
            std::filesystem::rename(filename_, backup_name);
        }
        
        // 更新轮转时间
        last_rotate_ = std::chrono::system_clock::now();
        current_size_ = 0;
        
        // 打开新文件
        open();
    }
    
    std::string getBackupFilename(int index) const {
        if (index == 0) {
            return filename_ + ".1";
        }
        return filename_ + "." + std::to_string(index + 1);
    }
    
    std::string filename_;
    Config config_;
    std::ofstream file_;
    size_t current_size_;
    std::chrono::system_clock::time_point last_rotate_;
    mutable std::mutex mutex_;
};

// 多文件日志管理器
class MultiFileLogger {
public:
    // 根据日志级别选择不同的文件
    void addFile(LogLevel level, const std::string& filename, const LogFile::Config& config = LogFile::Config()) {
        std::unique_lock<std::mutex> lock(mutex_);
        files_[level] = std::make_unique<LogFile>(filename, config);
    }
    
    // 写入日志
    void write(LogLevel level, const std::string& data) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        // 写入对应级别的文件
        auto it = files_.find(level);
        if (it != files_.end() && it->second) {
            it->second->write(data);
        }
        
        // 同时写入所有级别的文件（如果配置了）
        auto all_it = files_.find(LogLevel::TRACE); // 使用TRACE作为所有级别的汇总
        if (all_it != files_.end() && all_it->second && all_it->first != level) {
            all_it->second->write(data);
        }
    }
    
    // 刷新所有文件
    void flush() {
        std::unique_lock<std::mutex> lock(mutex_);
        for (auto& [level, file] : files_) {
            if (file) {
                file->flush();
            }
        }
    }
    
    // 关闭所有文件
    void close() {
        std::unique_lock<std::mutex> lock(mutex_);
        for (auto& [level, file] : files_) {
            if (file) {
                file->close();
            }
        }
    }
    
private:
    std::unordered_map<LogLevel, std::unique_ptr<LogFile>> files_;
    mutable std::mutex mutex_;
};

} // namespace asynclog
