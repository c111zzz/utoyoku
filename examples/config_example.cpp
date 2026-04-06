#include <asynclog/asynclog.hpp>
#include <iostream>
#include <fstream>

using namespace asynclog;

void createSampleConfig() {
    std::cout << "Creating sample configuration file..." << std::endl;
    
    LogConfig config;
    config.setLevel(LogLevel::DEBUG);
    config.setTarget(LogConfig::OutputTarget::Both);
    config.setFormatterType("pattern");
    config.setPattern("%t [%L] [%T] %m (%f:%n)");
    config.setFilename("logs/configured_app.log");
    config.setRotatePolicy(LogFile::RotatePolicy::Size);
    config.setMaxFileSize(5 * 1024 * 1024);  // 5MB
    config.setMaxBackupFiles(3);
    config.setFlushInterval(2);  // 2秒
    config.setMaxBufferSize(500);
    config.setAsyncMode(true);
    config.setConsoleColor(true);
    
    config.saveToFile("sample_config.ini");
    std::cout << "Configuration saved to sample_config.ini" << std::endl;
}

void manualConfigExample() {
    std::cout << std::endl;
    std::cout << "=== Manual Configuration Example ===" << std::endl;
    
    // 手动配置日志器
    LogConfig config;
    config.setLevel(LogLevel::DEBUG);
    config.setTarget(LogConfig::OutputTarget::Both);
    config.setFilename("logs/manual_config.log");
    config.setMaxFileSize(1024 * 1024);  // 1MB
    config.setMaxBackupFiles(2);
    
    // 初始化日志器
    AsyncLogger::instance().initialize(
        config.getFilename(),
        config.getLevel(),
        config.createFormatter()
    );
    
    AsyncLogger::instance().setFlushInterval(
        std::chrono::seconds(config.getFlushInterval())
    );
    
    AsyncLogger::instance().setMaxBufferSize(config.getMaxBufferSize());
    
    // 记录日志
    LOG_DEBUG("Debug message with manual config");
    LOG_INFO("Info message with manual config");
    LOG_WARNING("Warning message with manual config");
    
    AsyncLogger::instance().stop();
    
    std::cout << "Manual configuration example completed." << std::endl;
}

void fileConfigExample() {
    std::cout << std::endl;
    std::cout << "=== File Configuration Example ===" << std::endl;
    
    // 创建配置文件
    std::ofstream configFile("test_config.ini");
    configFile << "# AsyncLog Test Configuration\n";
    configFile << "level = INFO\n";
    configFile << "target = file\n";
    configFile << "formatter = pattern\n";
    configFile << "pattern = [%L] %t - %m\n";
    configFile << "filename = logs/file_config.log\n";
    configFile << "rotate_policy = size\n";
    configFile << "max_file_size = 1048576\n";
    configFile << "max_backup_files = 2\n";
    configFile << "flush_interval = 1\n";
    configFile << "max_buffer_size = 200\n";
    configFile << "async_mode = true\n";
    configFile << "console_color = false\n";
    configFile.close();
    
    // 从文件加载配置
    LogConfig config = LogConfig::fromFile("test_config.ini");
    
    std::cout << "Loaded configuration:" << std::endl;
    std::cout << "  Level: " << LogLevelUtils::toString(config.getLevel()) << std::endl;
    std::cout << "  Target: " << (config.getTarget() == LogConfig::OutputTarget::File ? "file" : "other") << std::endl;
    std::cout << "  Filename: " << config.getFilename() << std::endl;
    std::cout << "  Max file size: " << config.getMaxFileSize() << " bytes" << std::endl;
    
    // 使用配置初始化日志器
    AsyncLogger::instance().initialize(
        config.getFilename(),
        config.getLevel(),
        config.createFormatter()
    );
    
    // 记录日志
    LOG_INFO("This message uses file-based configuration");
    LOG_WARNING("Configuration loaded successfully");
    
    AsyncLogger::instance().stop();
    
    std::cout << "File configuration example completed." << std::endl;
}

void differentFormattersExample() {
    std::cout << std::endl;
    std::cout << "=== Different Formatters Example ===" << std::endl;
    
    // Pattern formatter
    {
        std::cout << "Pattern formatter:" << std::endl;
        AsyncLogger::instance().initialize(
            "logs/pattern_format.log",
            LogLevel::INFO,
            std::make_unique<PatternFormatter>("%t [%L] %m")
        );
        
        LOG_INFO("Message with pattern formatter");
        AsyncLogger::instance().stop();
    }
    
    // JSON formatter
    {
        std::cout << "JSON formatter:" << std::endl;
        AsyncLogger::instance().initialize(
            "logs/json_format.log",
            LogLevel::INFO,
            std::make_unique<JsonFormatter>()
        );
        
        LOG_INFO("Message with JSON formatter");
        AsyncLogger::instance().stop();
    }
    
    std::cout << "Different formatters example completed." << std::endl;
}

void rotationPolicyExample() {
    std::cout << std::endl;
    std::cout << "=== Rotation Policy Example ===" << std::endl;
    
    // 按大小轮转
    {
        std::cout << "Size-based rotation:" << std::endl;
        LogFile::Config config;
        config.policy = LogFile::RotatePolicy::Size;
        config.max_size = 1024;  // 1KB for demo
        config.max_files = 3;
        
        LogFile logFile("logs/size_rotation.log", config);
        
        for (int i = 0; i < 100; ++i) {
            logFile.write("This is a test log message that will trigger rotation when the file size exceeds the limit. Message number: " 
                         + std::to_string(i) + "\n");
        }
        
        std::cout << "  Size rotation completed." << std::endl;
    }
    
    std::cout << "Rotation policy example completed." << std::endl;
}

int main() {
    std::cout << "=== AsyncLog Configuration Example ===" << std::endl;
    std::cout << std::endl;
    
    // 创建示例配置文件
    createSampleConfig();
    
    // 手动配置示例
    manualConfigExample();
    
    // 文件配置示例
    fileConfigExample();
    
    // 不同格式化器示例
    differentFormattersExample();
    
    // 轮转策略示例
    rotationPolicyExample();
    
    std::cout << std::endl;
    std::cout << "All configuration examples completed." << std::endl;
    
    return 0;
}
