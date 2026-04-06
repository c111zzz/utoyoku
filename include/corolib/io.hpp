#pragma once

#include "base.hpp"
#include "task.hpp"
#include "scheduler.hpp"
#include <fstream>
#include <sstream>
#include <future>
#include <thread>

namespace corolib {

// IO操作调度器 - 将阻塞IO操作放到后台线程执行
class IoScheduler {
public:
    static IoScheduler& instance() {
        static IoScheduler instance;
        return instance;
    }
    
    template<typename Func>
    auto schedule(Func&& func) -> Task<decltype(func())> {
        using ReturnType = decltype(func());
        
        struct IoAwaiter {
            Func func;
            std::future<ReturnType> future;
            
            bool await_ready() const noexcept { return false; }
            
            void await_suspend(std::coroutine_handle<> handle) {
                future = std::async(std::launch::async, [this]() -> ReturnType {
                    return func();
                });
                
                // 在另一个线程等待完成并恢复协程
                std::thread([handle, &future = future]() mutable {
                    future.wait();
                    handle.resume();
                }).detach();
            }
            
            ReturnType await_resume() {
                return future.get();
            }
        };
        
        IoAwaiter awaiter{std::forward<Func>(func), {}};
        co_return co_await awaiter;
    }
    
private:
    IoScheduler() = default;
};

// 异步文件读取
template<typename T = std::string>
Task<T> async_read_file(const std::string& filename) {
    co_return co_await IoScheduler::instance().schedule([filename]() -> T {
        if constexpr (std::is_same_v<T, std::string>) {
            std::ifstream file(filename);
            if (!file) {
                throw std::runtime_error("Failed to open file: " + filename);
            }
            std::stringstream buffer;
            buffer << file.rdbuf();
            return buffer.str();
        } else if constexpr (std::is_same_v<T, std::vector<char>>) {
            std::ifstream file(filename, std::ios::binary);
            if (!file) {
                throw std::runtime_error("Failed to open file: " + filename);
            }
            return std::vector<char>(
                std::istreambuf_iterator<char>(file),
                std::istreambuf_iterator<char>()
            );
        } else {
            static_assert(sizeof(T) == 0, "Unsupported type for async_read_file");
        }
    });
}

// 异步文件写入
template<typename T>
Task<void> async_write_file(const std::string& filename, const T& data) {
    co_await IoScheduler::instance().schedule([filename, &data]() -> void {
        std::ofstream file(filename);
        if (!file) {
            throw std::runtime_error("Failed to open file for writing: " + filename);
        }
        
        if constexpr (std::is_same_v<T, std::string>) {
            file << data;
        } else if constexpr (std::is_same_v<T, std::vector<char>>) {
            file.write(data.data(), data.size());
        } else {
            static_assert(sizeof(T) == 0, "Unsupported type for async_write_file");
        }
        
        if (!file) {
            throw std::runtime_error("Failed to write to file: " + filename);
        }
    });
}

// 异步执行函数
template<typename Func>
auto async(Func&& func) -> Task<decltype(func())> {
    co_return co_await IoScheduler::instance().schedule(std::forward<Func>(func));
}

// 异步执行（在线程池中）
template<typename Func>
auto async_pool(Func&& func, ThreadPoolScheduler& pool) -> Task<decltype(func())> {
    using ReturnType = decltype(func());
    
    struct PoolAwaiter {
        Func func;
        ThreadPoolScheduler& pool;
        std::optional<ReturnType> result;
        std::exception_ptr exception;
        std::mutex mutex;
        std::condition_variable cv;
        bool done = false;
        
        bool await_ready() const noexcept { return false; }
        
        void await_suspend(std::coroutine_handle<> handle) {
            pool.schedule([this, handle]() {
                try {
                    result = func();
                } catch (...) {
                    exception = std::current_exception();
                }
                {
                    std::unique_lock<std::mutex> lock(mutex);
                    done = true;
                }
                cv.notify_one();
                handle.resume();
            });
        }
        
        ReturnType await_resume() {
            if (exception) {
                std::rethrow_exception(exception);
            }
            return std::move(*result);
        }
    };
    
    PoolAwaiter awaiter{std::forward<Func>(func), pool, {}, nullptr, {}, {}, false};
    co_return co_await awaiter;
}

// 模拟异步IO（基于回调的包装）
template<typename Callback>
class AsyncIoAwaiter {
public:
    using ResultType = typename std::invoke_result_t<Callback>::type;
    
    explicit AsyncIoAwaiter(Callback callback) : callback_(std::move(callback)) {}
    
    bool await_ready() const noexcept { return false; }
    
    void await_suspend(std::coroutine_handle<> handle) {
        // 模拟异步操作完成
        std::thread([this, handle]() mutable {
            // 模拟IO延迟
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            result_ = callback_();
            handle.resume();
        }).detach();
    }
    
    ResultType await_resume() {
        return std::move(*result_);
    }
    
private:
    Callback callback_;
    std::optional<ResultType> result_;
};

// 包装基于回调的异步API
template<typename InitFunc, typename Callback>
auto wrap_callback(InitFunc init, Callback callback) -> Task<decltype(callback())> {
    using ReturnType = decltype(callback());
    
    struct CallbackAwaiter {
        InitFunc init;
        Callback callback;
        std::optional<ReturnType> result;
        std::coroutine_handle<> handle;
        
        bool await_ready() const noexcept { return false; }
        
        void await_suspend(std::coroutine_handle<> h) {
            handle = h;
            init([this](auto&&... args) {
                result = callback(std::forward<decltype(args)>(args)...);
                handle.resume();
            });
        }
        
        ReturnType await_resume() {
            return std::move(*result);
        }
    };
    
    CallbackAwaiter awaiter{std::move(init), std::move(callback), {}, nullptr};
    co_return co_await awaiter;
}

// HTTP客户端（简化示例）
struct HttpResponse {
    int status_code;
    std::string body;
    std::map<std::string, std::string> headers;
};

class HttpClient {
public:
    Task<HttpResponse> get(const std::string& url) {
        co_return co_await IoScheduler::instance().schedule([url]() -> HttpResponse {
            // 模拟HTTP GET请求
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            
            HttpResponse response;
            response.status_code = 200;
            response.body = "Response from " + url;
            response.headers["Content-Type"] = "text/plain";
            
            return response;
        });
    }
    
    Task<HttpResponse> post(const std::string& url, const std::string& body) {
        co_return co_await IoScheduler::instance().schedule([url, body]() -> HttpResponse {
            // 模拟HTTP POST请求
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            
            HttpResponse response;
            response.status_code = 201;
            response.body = "Created: " + body;
            response.headers["Content-Type"] = "text/plain";
            
            return response;
        });
    }
};

// 数据库连接（简化示例）
class DatabaseConnection {
public:
    Task<void> connect(const std::string& connection_string) {
        co_await IoScheduler::instance().schedule([connection_string]() {
            // 模拟连接数据库
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        });
    }
    
    Task<void> disconnect() {
        co_await IoScheduler::instance().schedule([]() {
            // 模拟断开连接
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        });
    }
    
    template<typename T>
    Task<std::vector<T>> query(const std::string& sql) {
        co_return co_await IoScheduler::instance().schedule([sql]() -> std::vector<T> {
            // 模拟查询
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            return std::vector<T>{};
        });
    }
    
    Task<int> execute(const std::string& sql) {
        co_return co_await IoScheduler::instance().schedule([sql]() -> int {
            // 模拟执行
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            return 1; // 受影响的行数
        });
    }
};

// 文件系统操作
namespace fs {

Task<bool> exists(const std::string& path) {
    co_return co_await IoScheduler::instance().schedule([path]() -> bool {
        std::ifstream file(path);
        return file.good();
    });
}

Task<void> remove(const std::string& path) {
    co_await IoScheduler::instance().schedule([path]() {
        std::remove(path.c_str());
    });
}

Task<void> rename(const std::string& old_path, const std::string& new_path) {
    co_await IoScheduler::instance().schedule([old_path, new_path]() {
        std::rename(old_path.c_str(), new_path.c_str());
    });
}

Task<size_t> file_size(const std::string& path) {
    co_return co_await IoScheduler::instance().schedule([path]() -> size_t {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            throw std::runtime_error("Failed to open file: " + path);
        }
        return file.tellg();
    });
}

} // namespace fs

// 缓冲IO
class BufferedReader {
public:
    explicit BufferedReader(size_t buffer_size = 8192) 
        : buffer_size_(buffer_size) {}
    
    Task<std::string> read_line(const std::string& filename) {
        co_return co_await IoScheduler::instance().schedule([this, filename]() -> std::string {
            std::ifstream file(filename);
            if (!file) {
                throw std::runtime_error("Failed to open file: " + filename);
            }
            
            std::string line;
            std::getline(file, line);
            return line;
        });
    }
    
    Task<std::vector<std::string>> read_all_lines(const std::string& filename) {
        co_return co_await IoScheduler::instance().schedule([this, filename]() -> std::vector<std::string> {
            std::ifstream file(filename);
            if (!file) {
                throw std::runtime_error("Failed to open file: " + filename);
            }
            
            std::vector<std::string> lines;
            std::string line;
            while (std::getline(file, line)) {
                lines.push_back(line);
            }
            return lines;
        });
    }
    
private:
    size_t buffer_size_;
    std::vector<char> buffer_;
};

class BufferedWriter {
public:
    explicit BufferedWriter(size_t buffer_size = 8192)
        : buffer_size_(buffer_size) {}
    
    Task<void> write_line(const std::string& filename, const std::string& line) {
        co_await IoScheduler::instance().schedule([filename, line]() {
            std::ofstream file(filename, std::ios::app);
            if (!file) {
                throw std::runtime_error("Failed to open file for writing: " + filename);
            }
            file << line << '\n';
        });
    }
    
    Task<void> write_lines(const std::string& filename, const std::vector<std::string>& lines) {
        co_await IoScheduler::instance().schedule([filename, &lines]() {
            std::ofstream file(filename);
            if (!file) {
                throw std::runtime_error("Failed to open file for writing: " + filename);
            }
            for (const auto& line : lines) {
                file << line << '\n';
            }
        });
    }
    
private:
    size_t buffer_size_;
    std::vector<char> buffer_;
};

} // namespace corolib
