#pragma once

#include "log_message.hpp"
#include "log_formatter.hpp"
#include "lockfree_queue.hpp"
#include "log_file.hpp"
#include <thread>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <functional>
#include <vector>
#include <memory>

namespace asynclog {

// 双缓冲区结构
class DoubleBuffer {
public:
    using Buffer = std::vector<LogMessage>;
    
    DoubleBuffer() {
        buffers_[0].reserve(1024);
        buffers_[1].reserve(1024);
        current_buffer_ = &buffers_[0];
    }
    
    // 添加日志消息到当前缓冲区
    void add(const LogMessage& msg) {
        std::unique_lock<std::mutex> lock(mutex_);
        current_buffer_->push_back(msg);
    }
    
    void add(LogMessage&& msg) {
        std::unique_lock<std::mutex> lock(mutex_);
        current_buffer_->push_back(std::move(msg));
    }
    
    // 交换缓冲区
    Buffer* swap() {
        std::unique_lock<std::mutex> lock(mutex_);
        Buffer* full_buffer = current_buffer_;
        current_buffer_ = (current_buffer_ == &buffers_[0]) ? &buffers_[1] : &buffers_[0];
        if (current_buffer_->capacity() == 0) {
            current_buffer_->reserve(1024);
        }
        current_buffer_->clear();
        return full_buffer;
    }
    
    // 获取当前缓冲区大小
    size_t size() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return current_buffer_->size();
    }
    
private:
    Buffer buffers_[2];
    Buffer* current_buffer_;
    mutable std::mutex mutex_;
};

// 异步日志器
class AsyncLogger {
public:
    AsyncLogger()
        : running_(false)
        , log_level_(LogLevel::INFO)
        , flush_interval_(std::chrono::seconds(3))
        , max_buffer_size_(1000) {}
    
    ~AsyncLogger() {
        stop();
    }
    
    // 禁止拷贝和移动
    AsyncLogger(const AsyncLogger&) = delete;
    AsyncLogger& operator=(const AsyncLogger&) = delete;
    
    // 获取单例实例
    static AsyncLogger& instance() {
        static AsyncLogger instance;
        return instance;
    }
    
    // 初始化日志器
    void initialize(const std::string& filename,
                    LogLevel level = LogLevel::INFO,
                    std::unique_ptr<LogFormatter> formatter = nullptr) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        if (running_) {
            return; // 已经初始化
        }
        
        log_level_ = level;
        formatter_ = formatter ? std::move(formatter) : std::make_unique<PatternFormatter>();
        
        // 创建日志文件
        log_file_ = std::make_unique<LogFile>(filename);
        
        // 启动后台线程
        running_ = true;
        worker_thread_ = std::thread(&AsyncLogger::worker_loop, this);
    }
    
    // 初始化日志器（控制台输出）
    void initializeConsole(LogLevel level = LogLevel::INFO,
                          std::unique_ptr<LogFormatter> formatter = nullptr) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        if (running_) {
            return;
        }
        
        log_level_ = level;
        formatter_ = formatter ? std::move(formatter) : std::make_unique<ColorFormatter>();
        console_output_ = true;
        
        // 启动后台线程
        running_ = true;
        worker_thread_ = std::thread(&AsyncLogger::worker_loop, this);
    }
    
    // 停止日志器
    void stop() {
        {
            std::unique_lock<std::mutex> lock(mutex_);
            if (!running_) {
                return;
            }
            running_ = false;
        }
        
        condition_.notify_all();
        
        if (worker_thread_.joinable()) {
            worker_thread_.join();
        }
        
        // 刷新剩余日志
        flush();
        
        // 关闭日志文件
        if (log_file_) {
            log_file_->close();
        }
    }
    
    // 记录日志
    void log(const LogMessage& msg) {
        if (!LogLevelUtils::isEnabled(msg.level, log_level_)) {
            return;
        }
        
        // 添加到双缓冲区
        buffer_.add(msg);
        
        // 如果缓冲区满了，通知后台线程
        if (buffer_.size() >= max_buffer_size_) {
            condition_.notify_one();
        }
    }
    
    void log(LogMessage&& msg) {
        if (!LogLevelUtils::isEnabled(msg.level, log_level_)) {
            return;
        }
        
        buffer_.add(std::move(msg));
        
        if (buffer_.size() >= max_buffer_size_) {
            condition_.notify_one();
        }
    }
    
    // 刷新日志
    void flush() {
        auto* full_buffer = buffer_.swap();
        
        if (full_buffer && !full_buffer->empty()) {
            write_buffer(*full_buffer);
        }
    }
    
    // 设置日志级别
    void setLevel(LogLevel level) {
        std::unique_lock<std::mutex> lock(mutex_);
        log_level_ = level;
    }
    
    LogLevel getLevel() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return log_level_;
    }
    
    // 设置刷新间隔
    void setFlushInterval(std::chrono::seconds interval) {
        std::unique_lock<std::mutex> lock(mutex_);
        flush_interval_ = interval;
    }
    
    // 设置最大缓冲区大小
    void setMaxBufferSize(size_t size) {
        max_buffer_size_ = size;
    }
    
    // 添加附加器
    void addAppender(std::function<void(const std::string&)> appender) {
        std::unique_lock<std::mutex> lock(mutex_);
        appenders_.push_back(std::move(appender));
    }
    
private:
    void worker_loop() {
        while (running_) {
            std::unique_lock<std::mutex> lock(mutex_);
            
            // 等待条件或超时
            condition_.wait_for(lock, flush_interval_, [this] {
                return !running_ || buffer_.size() >= max_buffer_size_;
            });
            
            lock.unlock();
            
            // 交换并写入缓冲区
            auto* full_buffer = buffer_.swap();
            
            if (full_buffer && !full_buffer->empty()) {
                write_buffer(*full_buffer);
            }
        }
        
        // 最后一次刷新
        auto* full_buffer = buffer_.swap();
        if (full_buffer && !full_buffer->empty()) {
            write_buffer(*full_buffer);
        }
    }
    
    void write_buffer(const DoubleBuffer::Buffer& buffer) {
        for (const auto& msg : buffer) {
            std::string formatted = formatter_->format(msg);
            
            // 写入文件
            if (log_file_ && log_file_->is_open()) {
                log_file_->write(formatted);
            }
            
            // 控制台输出
            if (console_output_) {
                std::cout << formatted << std::endl;
            }
            
            // 调用附加器
            for (auto& appender : appenders_) {
                appender(formatted);
            }
        }
        
        // 刷新文件
        if (log_file_) {
            log_file_->flush();
        }
    }
    
    DoubleBuffer buffer_;
    LockFreeQueue<LogMessage> queue_;
    
    std::atomic<bool> running_;
    LogLevel log_level_;
    std::unique_ptr<LogFormatter> formatter_;
    std::unique_ptr<LogFile> log_file_;
    bool console_output_ = false;
    
    std::thread worker_thread_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::chrono::seconds flush_interval_;
    size_t max_buffer_size_;
    
    std::vector<std::function<void(const std::string&)>> appenders_;
};

// 便捷的日志宏
#define LOG_TRACE(msg) \
    asynclog::AsyncLogger::instance().log(asynclog::LogMessage(asynclog::LogLevel::TRACE, msg))

#define LOG_DEBUG(msg) \
    asynclog::AsyncLogger::instance().log(asynclog::LogMessage(asynclog::LogLevel::DEBUG, msg))

#define LOG_INFO(msg) \
    asynclog::AsyncLogger::instance().log(asynclog::LogMessage(asynclog::LogLevel::INFO, msg))

#define LOG_WARNING(msg) \
    asynclog::AsyncLogger::instance().log(asynclog::LogMessage(asynclog::LogLevel::WARNING, msg))

#define LOG_ERROR(msg) \
    asynclog::AsyncLogger::instance().log(asynclog::LogMessage(asynclog::LogLevel::ERROR, msg))

#define LOG_FATAL(msg) \
    asynclog::AsyncLogger::instance().log(asynclog::LogMessage(asynclog::LogLevel::FATAL, msg))

} // namespace asynclog
