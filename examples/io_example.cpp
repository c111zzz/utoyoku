#include <corolib/corolib.hpp>
#include <iostream>
#include <fstream>
#include <sstream>

using namespace corolib;

// 异步文件读取示例
Task<void> file_read_example() {
    std::cout << "\n=== File Read Example ===" << std::endl;
    
    // 创建测试文件
    const std::string filename = "test_file.txt";
    {
        std::ofstream file(filename);
        file << "Hello, Coroutines!\n";
        file << "This is a test file.\n";
        file << "Line 3\n";
    }
    
    try {
        auto content = co_await async_read_file(filename);
        std::cout << "File content:" << std::endl;
        std::cout << content << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Error reading file: " << e.what() << std::endl;
    }
    
    // 清理
    std::remove(filename.c_str());
    
    co_return;
}

// 异步文件写入示例
Task<void> file_write_example() {
    std::cout << "\n=== File Write Example ===" << std::endl;
    
    const std::string filename = "output.txt";
    std::string content = "This is async written content!\n";
    
    try {
        co_await async_write_file(filename, content);
        std::cout << "File written successfully" << std::endl;
        
        // 验证写入
        auto read_content = co_await async_read_file(filename);
        std::cout << "Verified content: " << read_content;
    } catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << std::endl;
    }
    
    // 清理
    std::remove(filename.c_str());
    
    co_return;
}

// 异步执行示例
Task<void> async_execution_example() {
    std::cout << "\n=== Async Execution Example ===" << std::endl;
    
    // 在后台线程执行计算
    auto result1 = co_await async([]() -> int {
        std::cout << "Computing in background thread..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        return 42;
    });
    std::cout << "Async result: " << result1 << std::endl;
    
    // 执行字符串操作
    auto result2 = co_await async([]() -> std::string {
        return "Hello from async!";
    });
    std::cout << "Async string: " << result2 << std::endl;
    
    co_return;
}

// HTTP客户端示例
Task<void> http_client_example() {
    std::cout << "\n=== HTTP Client Example ===" << std::endl;
    
    HttpClient client;
    
    try {
        auto response = co_await client.get("https://api.example.com/data");
        std::cout << "GET Status: " << response.status_code << std::endl;
        std::cout << "GET Body: " << response.body << std::endl;
    } catch (const std::exception& e) {
        std::cout << "GET Error: " << e.what() << std::endl;
    }
    
    try {
        auto response = co_await client.post("https://api.example.com/data", "{\"key\":\"value\"}");
        std::cout << "POST Status: " << response.status_code << std::endl;
        std::cout << "POST Body: " << response.body << std::endl;
    } catch (const std::exception& e) {
        std::cout << "POST Error: " << e.what() << std::endl;
    }
    
    co_return;
}

// 数据库操作示例
Task<void> database_example() {
    std::cout << "\n=== Database Example ===" << std::endl;
    
    DatabaseConnection db;
    
    try {
        co_await db.connect("postgresql://localhost:5432/mydb");
        std::cout << "Connected to database" << std::endl;
        
        auto affected = co_await db.execute("INSERT INTO users (name) VALUES ('Alice')");
        std::cout << "Inserted " << affected << " row(s)" << std::endl;
        
        auto users = co_await db.query<std::map<std::string, std::string>>("SELECT * FROM users");
        std::cout << "Query returned " << users.size() << " row(s)" << std::endl;
        
        co_await db.disconnect();
        std::cout << "Disconnected from database" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Database error: " << e.what() << std::endl;
    }
    
    co_return;
}

// 文件系统操作示例
Task<void> filesystem_example() {
    std::cout << "\n=== Filesystem Example ===" << std::endl;
    
    const std::string filename = "test_fs.txt";
    
    // 创建测试文件
    {
        std::ofstream file(filename);
        file << "Test content for file size check";
    }
    
    try {
        bool exists = co_await fs::exists(filename);
        std::cout << "File exists: " << (exists ? "yes" : "no") << std::endl;
        
        if (exists) {
            auto size = co_await fs::file_size(filename);
            std::cout << "File size: " << size << " bytes" << std::endl;
        }
        
        co_await fs::remove(filename);
        std::cout << "File removed" << std::endl;
        
        exists = co_await fs::exists(filename);
        std::cout << "File exists after removal: " << (exists ? "yes" : "no") << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Filesystem error: " << e.what() << std::endl;
    }
    
    co_return;
}

// 缓冲读写示例
Task<void> buffered_io_example() {
    std::cout << "\n=== Buffered IO Example ===" << std::endl;
    
    const std::string filename = "buffered_test.txt";
    
    // 写入多行
    BufferedWriter writer;
    std::vector<std::string> lines = {
        "Line 1: First",
        "Line 2: Second",
        "Line 3: Third"
    };
    
    try {
        co_await writer.write_lines(filename, lines);
        std::cout << "Written " << lines.size() << " lines" << std::endl;
        
        // 追加一行
        co_await writer.write_line(filename, "Line 4: Appended");
        std::cout << "Appended one more line" << std::endl;
        
        // 读取所有行
        BufferedReader reader;
        auto read_lines = co_await reader.read_all_lines(filename);
        std::cout << "Read " << read_lines.size() << " lines:" << std::endl;
        for (const auto& line : read_lines) {
            std::cout << "  " << line << std::endl;
        }
        
        // 读取单行
        auto first_line = co_await reader.read_line(filename);
        std::cout << "First line: " << first_line << std::endl;
        
    } catch (const std::exception& e) {
        std::cout << "Buffered IO error: " << e.what() << std::endl;
    }
    
    // 清理
    std::remove(filename.c_str());
    
    co_return;
}

// 并发IO示例
Task<void> concurrent_io_example() {
    std::cout << "\n=== Concurrent IO Example ===" << std::endl;
    
    // 创建多个测试文件
    std::vector<std::string> filenames;
    for (int i = 0; i < 5; ++i) {
        std::string filename = "concurrent_" + std::to_string(i) + ".txt";
        filenames.push_back(filename);
        
        std::ofstream file(filename);
        file << "Content of file " << i;
    }
    
    // 并发读取所有文件
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<Task<std::string>> read_tasks;
    for (const auto& filename : filenames) {
        read_tasks.push_back(async_read_file(filename));
    }
    
    for (auto& task : read_tasks) {
        task.start();
    }
    
    for (size_t i = 0; i < read_tasks.size(); ++i) {
        try {
            auto content = read_tasks[i].get();
            std::cout << "File " << i << ": " << content;
        } catch (const std::exception& e) {
            std::cout << "Error reading file " << i << ": " << e.what() << std::endl;
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Concurrent read completed in " << duration.count() << " ms" << std::endl;
    
    // 清理
    for (const auto& filename : filenames) {
        std::remove(filename.c_str());
    }
    
    co_return;
}

// IO错误处理示例
Task<void> error_handling_example() {
    std::cout << "\n=== IO Error Handling Example ===" << std::endl;
    
    // 尝试读取不存在的文件
    try {
        auto content = co_await async_read_file("nonexistent_file.txt");
        std::cout << "Content: " << content << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Expected error (file not found): " << e.what() << std::endl;
    }
    
    // 尝试写入无效路径
    try {
        co_await async_write_file("/invalid/path/file.txt", "content");
        std::cout << "Write succeeded" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Expected error (invalid path): " << e.what() << std::endl;
    }
    
    // 使用try-catch块
    auto safe_read = [](const std::string& filename) -> Task<std::optional<std::string>> {
        try {
            auto content = co_await async_read_file(filename);
            co_return content;
        } catch (...) {
            co_return std::nullopt;
        }
    };
    
    auto result = co_await safe_read("another_nonexistent.txt");
    if (result) {
        std::cout << "Read: " << *result << std::endl;
    } else {
        std::cout << "Safe read returned nullopt (file not found)" << std::endl;
    }
    
    co_return;
}

// IO性能测试
Task<void> io_performance_test() {
    std::cout << "\n=== IO Performance Test ===" << std::endl;
    
    const std::string filename = "perf_test.txt";
    const int num_iterations = 100;
    
    // 准备测试数据
    std::string test_data(1000, 'X'); // 1KB数据
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 并发写入
    std::vector<Task<void>> write_tasks;
    for (int i = 0; i < num_iterations; ++i) {
        std::string fname = filename + "_" + std::to_string(i);
        write_tasks.push_back(async_write_file(fname, test_data));
    }
    
    for (auto& task : write_tasks) {
        task.start();
    }
    
    for (auto& task : write_tasks) {
        task.get();
    }
    
    auto write_end = std::chrono::high_resolution_clock::now();
    auto write_duration = std::chrono::duration_cast<std::chrono::milliseconds>(write_end - start);
    
    std::cout << "Wrote " << num_iterations << " files in " << write_duration.count() << " ms" << std::endl;
    
    // 并发读取
    std::vector<Task<std::string>> read_tasks;
    for (int i = 0; i < num_iterations; ++i) {
        std::string fname = filename + "_" + std::to_string(i);
        read_tasks.push_back(async_read_file(fname));
    }
    
    for (auto& task : read_tasks) {
        task.start();
    }
    
    for (auto& task : read_tasks) {
        task.get();
    }
    
    auto read_end = std::chrono::high_resolution_clock::now();
    auto read_duration = std::chrono::duration_cast<std::chrono::milliseconds>(read_end - write_end);
    
    std::cout << "Read " << num_iterations << " files in " << read_duration.count() << " ms" << std::endl;
    
    // 清理
    for (int i = 0; i < num_iterations; ++i) {
        std::string fname = filename + "_" + std::to_string(i);
        std::remove(fname.c_str());
    }
    
    co_return;
}

int main() {
    std::cout << "=== IO Examples ===" << std::endl;
    
    auto task1 = file_read_example();
    task1.get();
    
    auto task2 = file_write_example();
    task2.get();
    
    auto task3 = async_execution_example();
    task3.get();
    
    auto task4 = http_client_example();
    task4.get();
    
    auto task5 = database_example();
    task5.get();
    
    auto task6 = filesystem_example();
    task6.get();
    
    auto task7 = buffered_io_example();
    task7.get();
    
    auto task8 = concurrent_io_example();
    task8.get();
    
    auto task9 = error_handling_example();
    task9.get();
    
    auto task10 = io_performance_test();
    task10.get();
    
    std::cout << "\nAll IO examples completed!" << std::endl;
    return 0;
}
