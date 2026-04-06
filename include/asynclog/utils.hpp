#pragma once

#include <string>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <ctime>

namespace asynclog {

// 时间工具类
class TimeUtils {
public:
    // 获取当前时间字符串
    static std::string getCurrentTimeString(const std::string& format = "%Y-%m-%d %H:%M:%S") {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        
        std::tm tm;
#ifdef _WIN32
        localtime_s(&tm, &time_t);
#else
        localtime_r(&time_t, &tm);
#endif
        
        char buffer[64];
        std::strftime(buffer, sizeof(buffer), format.c_str(), &tm);
        
        return std::string(buffer);
    }
    
    // 获取当前时间字符串（带毫秒）
    static std::string getCurrentTimeStringWithMs() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::tm tm;
#ifdef _WIN32
        localtime_s(&tm, &time_t);
#else
        localtime_r(&time_t, &tm);
#endif
        
        char buffer[64];
        std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d.%03lld",
            tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
            tm.tm_hour, tm.tm_min, tm.tm_sec, ms.count());
        
        return std::string(buffer);
    }
    
    // 获取当前日期字符串
    static std::string getCurrentDateString() {
        return getCurrentTimeString("%Y-%m-%d");
    }
    
    // 格式化持续时间
    template<typename Duration>
    static std::string formatDuration(Duration duration) {
        auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);
        duration -= hours;
        auto minutes = std::chrono::duration_cast<std::chrono::minutes>(duration);
        duration -= minutes;
        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
        duration -= seconds;
        auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(duration);
        
        std::ostringstream oss;
        oss << std::setfill('0');
        
        if (hours.count() > 0) {
            oss << std::setw(2) << hours.count() << ":";
        }
        
        oss << std::setw(2) << minutes.count() << ":"
            << std::setw(2) << seconds.count() << "."
            << std::setw(3) << milliseconds.count();
        
        return oss.str();
    }
};

// 字符串工具类
class StringUtils {
public:
    // 去除字符串两端的空白字符
    static std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            return "";
        }
        size_t last = str.find_last_not_of(" \t\r\n");
        return str.substr(first, last - first + 1);
    }
    
    // 去除字符串左边的空白字符
    static std::string trimLeft(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            return "";
        }
        return str.substr(first);
    }
    
    // 去除字符串右边的空白字符
    static std::string trimRight(const std::string& str) {
        size_t last = str.find_last_not_of(" \t\r\n");
        if (last == std::string::npos) {
            return "";
        }
        return str.substr(0, last + 1);
    }
    
    // 将字符串转换为大写
    static std::string toUpper(const std::string& str) {
        std::string result = str;
        for (char& c : result) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return result;
    }
    
    // 将字符串转换为小写
    static std::string toLower(const std::string& str) {
        std::string result = str;
        for (char& c : result) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return result;
    }
    
    // 替换字符串中的所有子串
    static std::string replaceAll(const std::string& str, const std::string& from, const std::string& to) {
        std::string result = str;
        size_t pos = 0;
        while ((pos = result.find(from, pos)) != std::string::npos) {
            result.replace(pos, from.length(), to);
            pos += to.length();
        }
        return result;
    }
    
    // 分割字符串
    static std::vector<std::string> split(const std::string& str, char delimiter) {
        std::vector<std::string> tokens;
        std::istringstream iss(str);
        std::string token;
        
        while (std::getline(iss, token, delimiter)) {
            tokens.push_back(token);
        }
        
        return tokens;
    }
    
    // 检查字符串是否以指定前缀开头
    static bool startsWith(const std::string& str, const std::string& prefix) {
        return str.size() >= prefix.size() && str.compare(0, prefix.size(), prefix) == 0;
    }
    
    // 检查字符串是否以指定后缀结尾
    static bool endsWith(const std::string& str, const std::string& suffix) {
        return str.size() >= suffix.size() && str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
    }
    
    // 格式化字符串（类似printf）
    template<typename... Args>
    static std::string format(const std::string& format, Args... args) {
        int size = std::snprintf(nullptr, 0, format.c_str(), args...) + 1;
        if (size <= 0) {
            return "";
        }
        
        std::vector<char> buffer(size);
        std::snprintf(buffer.data(), size, format.c_str(), args...);
        return std::string(buffer.data(), buffer.size() - 1);
    }
};

// 文件工具类
class FileUtils {
public:
    // 获取文件大小
    static size_t getFileSize(const std::string& filename) {
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            return 0;
        }
        return file.tellg();
    }
    
    // 检查文件是否存在
    static bool fileExists(const std::string& filename) {
        std::ifstream file(filename);
        return file.good();
    }
    
    // 获取文件扩展名
    static std::string getExtension(const std::string& filename) {
        size_t pos = filename.find_last_of('.');
        if (pos == std::string::npos) {
            return "";
        }
        return filename.substr(pos + 1);
    }
    
    // 获取文件名（不含路径）
    static std::string getFilename(const std::string& path) {
        size_t pos = path.find_last_of("/\\");
        if (pos == std::string::npos) {
            return path;
        }
        return path.substr(pos + 1);
    }
    
    // 获取文件所在目录
    static std::string getDirectory(const std::string& path) {
        size_t pos = path.find_last_of("/\\");
        if (pos == std::string::npos) {
            return "";
        }
        return path.substr(0, pos);
    }
    
    // 格式化文件大小
    static std::string formatFileSize(size_t size) {
        const char* units[] = {"B", "KB", "MB", "GB", "TB"};
        int unit_index = 0;
        double size_d = static_cast<double>(size);
        
        while (size_d >= 1024.0 && unit_index < 4) {
            size_d /= 1024.0;
            ++unit_index;
        }
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << size_d << " " << units[unit_index];
        return oss.str();
    }
};

// 性能计时器
class Timer {
public:
    Timer() : start_(std::chrono::high_resolution_clock::now()) {}
    
    // 重置计时器
    void reset() {
        start_ = std::chrono::high_resolution_clock::now();
    }
    
    // 获取经过的毫秒数
    double elapsedMs() const {
        auto now = std::chrono::high_resolution_clock::now();
        auto duration = now - start_;
        return std::chrono::duration<double, std::milli>(duration).count();
    }
    
    // 获取经过的微秒数
    double elapsedUs() const {
        auto now = std::chrono::high_resolution_clock::now();
        auto duration = now - start_;
        return std::chrono::duration<double, std::micro>(duration).count();
    }
    
    // 获取经过的秒数
    double elapsedSeconds() const {
        auto now = std::chrono::high_resolution_clock::now();
        auto duration = now - start_;
        return std::chrono::duration<double>(duration).count();
    }
    
private:
    std::chrono::high_resolution_clock::time_point start_;
};

// 作用域计时器（RAII）
class ScopedTimer {
public:
    explicit ScopedTimer(const std::string& name)
        : name_(name)
        , start_(std::chrono::high_resolution_clock::now()) {}
    
    ~ScopedTimer() {
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double, std::milli>(end - start_).count();
        // 这里可以输出到日志，暂时不实现
    }
    
private:
    std::string name_;
    std::chrono::high_resolution_clock::time_point start_;
};

// 单例模式基类
template<typename T>
class Singleton {
public:
    static T& instance() {
        static T instance;
        return instance;
    }
    
protected:
    Singleton() = default;
    ~Singleton() = default;
    
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
};

} // namespace asynclog
