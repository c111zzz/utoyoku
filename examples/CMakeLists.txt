add_executable(basic_example basic_example.cpp)
target_link_libraries(basic_example PRIVATE asynclog::asynclog)

add_executable(console_example console_example.cpp)
target_link_libraries(console_example PRIVATE asynclog::asynclog)

add_executable(performance_example performance_example.cpp)
target_link_libraries(performance_example PRIVATE asynclog::asynclog)

add_executable(config_example config_example.cpp)
target_link_libraries(config_example PRIVATE asynclog::asynclog)

add_executable(multithread_example multithread_example.cpp)
target_link_libraries(multithread_example PRIVATE asynclog::asynclog)
