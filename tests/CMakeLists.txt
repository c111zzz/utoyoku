# 简单的测试框架
add_executable(test_log_level test_log_level.cpp)
target_link_libraries(test_log_level PRIVATE asynclog::asynclog)

add_executable(test_formatter test_formatter.cpp)
target_link_libraries(test_formatter PRIVATE asynclog::asynclog)

add_executable(test_log_file test_log_file.cpp)
target_link_libraries(test_log_file PRIVATE asynclog::asynclog)

add_executable(test_async_logger test_async_logger.cpp)
target_link_libraries(test_async_logger PRIVATE asynclog::asynclog)

add_executable(test_lockfree_queue test_lockfree_queue.cpp)
target_link_libraries(test_lockfree_queue PRIVATE asynclog::asynclog)

add_executable(test_config test_config.cpp)
target_link_libraries(test_config PRIVATE asynclog::asynclog)

# 添加测试
add_test(NAME log_level COMMAND test_log_level)
add_test(NAME formatter COMMAND test_formatter)
add_test(NAME log_file COMMAND test_log_file)
add_test(NAME async_logger COMMAND test_async_logger)
add_test(NAME lockfree_queue COMMAND test_lockfree_queue)
add_test(NAME config COMMAND test_config)
