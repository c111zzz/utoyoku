# 简单的测试框架
add_executable(test_base test_base.cpp)
target_link_libraries(test_base PRIVATE corolib::corolib)

add_executable(test_task test_task.cpp)
target_link_libraries(test_task PRIVATE corolib::corolib)

add_executable(test_scheduler test_scheduler.cpp)
target_link_libraries(test_scheduler PRIVATE corolib::corolib)

add_executable(test_sync test_sync.cpp)
target_link_libraries(test_sync PRIVATE corolib::corolib)

add_executable(test_channel test_channel.cpp)
target_link_libraries(test_channel PRIVATE corolib::corolib)

add_executable(test_timer test_timer.cpp)
target_link_libraries(test_timer PRIVATE corolib::corolib)

# 添加测试
add_test(NAME base COMMAND test_base)
add_test(NAME task COMMAND test_task)
add_test(NAME scheduler COMMAND test_scheduler)
add_test(NAME sync COMMAND test_sync)
add_test(NAME channel COMMAND test_channel)
add_test(NAME timer COMMAND test_timer)
