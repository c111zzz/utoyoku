#include <asynclog/asynclog.hpp>
#include <iostream>
#include <cassert>
#include <string>
#include <filesystem>
#include <fstream>

using namespace asynclog;

#define TEST_ASSERT(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "TEST FAILED: " << #condition << " at line " << __LINE__ << std::endl; \
            return false; \
        } \
    } while(0)

#define TEST_ASSERT_EQ(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            std::cerr << "TEST FAILED: Expected " << (expected) << " but got " << (actual) \
                      << " at line " << __LINE__ << std::endl; \
            return false; \
        } \
    } while(0)

// 清理测试文件
void cleanup_test_files() {
    std::filesystem::remove_all("test_config_logs");
    std::filesystem::remove("test_config.ini");
    std::filesystem::create_directory("test_config_logs");
}

// 测试 LogConfig 默认值
bool test_config_defaults() {
    std::cout << "Testing LogConfig defaults..." << std::endl;
    
    LogConfig config;
    
    TEST_ASSERT(config.getLevel() == LogLevel::INFO);
    TEST_ASSERT(config.getTarget() == LogConfig::OutputTarget::Console);
    TEST_ASSERT_EQ(std::string("pattern"), config.getFormatterType());
    TEST_ASSERT_EQ(std::string("%t [%L] [%T] %m (%f:%n)"), config.getPattern());
    TEST_ASSERT_EQ(std::string("app.log"), config.getFilename());
    TEST_ASSERT(config.getRotatePolicy() == LogFile::RotatePolicy::Size);
    TEST_ASSERT_EQ(10 * 1024 * 1024, config.getMaxFileSize());
    TEST_ASSERT_EQ(5, config.getMaxBackupFiles());
    TEST_ASSERT_EQ(3, config.getFlushInterval());
    TEST_ASSERT_EQ(1000, config.getMaxBufferSize());
    TEST_ASSERT(config.isAsyncMode());
    TEST_ASSERT(config.isConsoleColor());
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig setter 方法
bool test_config_setters() {
    std::cout << "Testing LogConfig setters..." << std::endl;
    
    LogConfig config;
    
    config.setLevel(LogLevel::DEBUG);
    TEST_ASSERT(config.getLevel() == LogLevel::DEBUG);
    
    config.setTarget(LogConfig::OutputTarget::File);
    TEST_ASSERT(config.getTarget() == LogConfig::OutputTarget::File);
    
    config.setFormatterType("json");
    TEST_ASSERT_EQ(std::string("json"), config.getFormatterType());
    
    config.setPattern("[%L] %m");
    TEST_ASSERT_EQ(std::string("[%L] %m"), config.getPattern());
    
    config.setFilename("test.log");
    TEST_ASSERT_EQ(std::string("test.log"), config.getFilename());
    
    config.setRotatePolicy(LogFile::RotatePolicy::Daily);
    TEST_ASSERT(config.getRotatePolicy() == LogFile::RotatePolicy::Daily);
    
    config.setMaxFileSize(1024);
    TEST_ASSERT_EQ(1024, config.getMaxFileSize());
    
    config.setMaxBackupFiles(10);
    TEST_ASSERT_EQ(10, config.getMaxBackupFiles());
    
    config.setFlushInterval(5);
    TEST_ASSERT_EQ(5, config.getFlushInterval());
    
    config.setMaxBufferSize(500);
    TEST_ASSERT_EQ(500, config.getMaxBufferSize());
    
    config.setAsyncMode(false);
    TEST_ASSERT(!config.isAsyncMode());
    
    config.setConsoleColor(false);
    TEST_ASSERT(!config.isConsoleColor());
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig 保存到文件
bool test_config_save() {
    std::cout << "Testing LogConfig save..." << std::endl;
    
    cleanup_test_files();
    
    LogConfig config;
    config.setLevel(LogLevel::WARNING);
    config.setTarget(LogConfig::OutputTarget::Both);
    config.setFilename("test_config_logs/test.log");
    config.setMaxFileSize(5 * 1024 * 1024);
    
    config.saveToFile("test_config_logs/saved_config.ini");
    
    // 验证文件存在
    TEST_ASSERT(std::filesystem::exists("test_config_logs/saved_config.ini"));
    
    // 验证文件内容
    std::ifstream file("test_config_logs/saved_config.ini");
    TEST_ASSERT(file.is_open());
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    
    // 检查关键配置项
    TEST_ASSERT(content.find("level = WARNING") != std::string::npos);
    TEST_ASSERT(content.find("target = both") != std::string::npos);
    TEST_ASSERT(content.find("filename = test_config_logs/test.log") != std::string::npos);
    
    file.close();
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig 从文件加载
bool test_config_load() {
    std::cout << "Testing LogConfig load..." << std::endl;
    
    cleanup_test_files();
    
    // 创建测试配置文件
    std::ofstream file("test_config_logs/test_config.ini");
    file << "# Test Configuration\n";
    file << "level = ERROR\n";
    file << "target = file\n";
    file << "formatter = json\n";
    file << "pattern = [%L] %t - %m\n";
    file << "filename = test_config_logs/loaded.log\n";
    file << "rotate_policy = time\n";
    file << "max_file_size = 1048576\n";
    file << "max_backup_files = 3\n";
    file << "flush_interval = 2\n";
    file << "max_buffer_size = 2000\n";
    file << "async_mode = false\n";
    file << "console_color = false\n";
    file.close();
    
    // 从文件加载配置
    LogConfig config = LogConfig::fromFile("test_config_logs/test_config.ini");
    
    TEST_ASSERT(config.getLevel() == LogLevel::ERROR);
    TEST_ASSERT(config.getTarget() == LogConfig::OutputTarget::File);
    TEST_ASSERT_EQ(std::string("json"), config.getFormatterType());
    TEST_ASSERT_EQ(std::string("[%L] %t - %m"), config.getPattern());
    TEST_ASSERT_EQ(std::string("test_config_logs/loaded.log"), config.getFilename());
    TEST_ASSERT(config.getRotatePolicy() == LogFile::RotatePolicy::Time);
    TEST_ASSERT_EQ(1048576, config.getMaxFileSize());
    TEST_ASSERT_EQ(3, config.getMaxBackupFiles());
    TEST_ASSERT_EQ(2, config.getFlushInterval());
    TEST_ASSERT_EQ(2000, config.getMaxBufferSize());
    TEST_ASSERT(!config.isAsyncMode());
    TEST_ASSERT(!config.isConsoleColor());
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig 创建格式化器
bool test_config_create_formatter() {
    std::cout << "Testing LogConfig createFormatter..." << std::endl;
    
    // 测试 PatternFormatter
    {
        LogConfig config;
        config.setFormatterType("pattern");
        config.setPattern("%t [%L] %m");
        
        auto formatter = config.createFormatter();
        TEST_ASSERT(formatter != nullptr);
        
        LogMessage msg(LogLevel::INFO, "Test");
        std::string result = formatter->format(msg);
        TEST_ASSERT(result.find("INFO") != std::string::npos);
    }
    
    // 测试 JsonFormatter
    {
        LogConfig config;
        config.setFormatterType("json");
        
        auto formatter = config.createFormatter();
        TEST_ASSERT(formatter != nullptr);
        
        LogMessage msg(LogLevel::DEBUG, "Test");
        std::string result = formatter->format(msg);
        TEST_ASSERT(result.find("{\"timestamp\"") != std::string::npos);
    }
    
    // 测试 ColorFormatter
    {
        LogConfig config;
        config.setFormatterType("color");
        
        auto formatter = config.createFormatter();
        TEST_ASSERT(formatter != nullptr);
        
        LogMessage msg(LogLevel::WARNING, "Test");
        std::string result = formatter->format(msg);
        TEST_ASSERT(result.find("Test") != std::string::npos);
    }
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig 创建文件配置
bool test_config_create_file_config() {
    std::cout << "Testing LogConfig createFileConfig..." << std::endl;
    
    LogConfig config;
    config.setRotatePolicy(LogFile::RotatePolicy::Daily);
    config.setMaxFileSize(1024 * 1024);
    config.setMaxBackupFiles(10);
    
    auto fileConfig = config.createFileConfig();
    
    TEST_ASSERT(fileConfig.policy == LogFile::RotatePolicy::Daily);
    TEST_ASSERT_EQ(1024 * 1024, fileConfig.max_size);
    TEST_ASSERT_EQ(10, fileConfig.max_files);
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig 大小写不敏感
bool test_config_case_insensitive() {
    std::cout << "Testing LogConfig case insensitivity..." << std::endl;
    
    cleanup_test_files();
    
    // 创建小写配置文件
    std::ofstream file("test_config_logs/case_config.ini");
    file << "level = debug\n";
    file << "target = console\n";
    file << "rotate_policy = size\n";
    file.close();
    
    LogConfig config = LogConfig::fromFile("test_config_logs/case_config.ini");
    
    TEST_ASSERT(config.getLevel() == LogLevel::DEBUG);
    TEST_ASSERT(config.getTarget() == LogConfig::OutputTarget::Console);
    TEST_ASSERT(config.getRotatePolicy() == LogFile::RotatePolicy::Size);
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig 默认值加载
bool test_config_default_values() {
    std::cout << "Testing LogConfig default values on load..." << std::endl;
    
    cleanup_test_files();
    
    // 创建不完整的配置文件
    std::ofstream file("test_config_logs/partial_config.ini");
    file << "level = FATAL\n";
    file.close();
    
    LogConfig config = LogConfig::fromFile("test_config_logs/partial_config.ini");
    
    // 只设置了level，其他应该使用默认值
    TEST_ASSERT(config.getLevel() == LogLevel::FATAL);
    TEST_ASSERT(config.getTarget() == LogConfig::OutputTarget::Console);  // 默认值
    TEST_ASSERT_EQ(std::string("app.log"), config.getFilename());  // 默认值
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

// 测试 LogConfig 不存在的文件
bool test_config_nonexistent_file() {
    std::cout << "Testing LogConfig nonexistent file..." << std::endl;
    
    // 加载不存在的文件应该使用默认值
    LogConfig config = LogConfig::fromFile("nonexistent_config.ini");
    
    TEST_ASSERT(config.getLevel() == LogLevel::INFO);  // 默认值
    TEST_ASSERT(config.getTarget() == LogConfig::OutputTarget::Console);  // 默认值
    
    std::cout << "  PASSED" << std::endl;
    return true;
}

int main() {
    std::cout << "=== LogConfig Tests ===" << std::endl;
    std::cout << std::endl;
    
    int passed = 0;
    int failed = 0;
    
    if (test_config_defaults()) passed++; else failed++;
    if (test_config_setters()) passed++; else failed++;
    if (test_config_save()) passed++; else failed++;
    if (test_config_load()) passed++; else failed++;
    if (test_config_create_formatter()) passed++; else failed++;
    if (test_config_create_file_config()) passed++; else failed++;
    if (test_config_case_insensitive()) passed++; else failed++;
    if (test_config_default_values()) passed++; else failed++;
    if (test_config_nonexistent_file()) passed++; else failed++;
    
    cleanup_test_files();
    
    std::cout << std::endl;
    std::cout << "=== Test Summary ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}
