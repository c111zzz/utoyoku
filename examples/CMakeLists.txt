add_executable(basic_example basic_example.cpp)
target_link_libraries(basic_example PRIVATE corolib::corolib)

add_executable(scheduler_example scheduler_example.cpp)
target_link_libraries(scheduler_example PRIVATE corolib::corolib)

add_executable(sync_example sync_example.cpp)
target_link_libraries(sync_example PRIVATE corolib::corolib)

add_executable(channel_example channel_example.cpp)
target_link_libraries(channel_example PRIVATE corolib::corolib)

add_executable(timer_example timer_example.cpp)
target_link_libraries(timer_example PRIVATE corolib::corolib)

add_executable(io_example io_example.cpp)
target_link_libraries(io_example PRIVATE corolib::corolib)
