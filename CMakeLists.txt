cmake_minimum_required(VERSION 3.20)
project(asynclog VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(MSVC)
    add_compile_options(/W4 /WX-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O3)
endif()

# 头文件库
add_library(asynclog INTERFACE)
add_library(asynclog::asynclog ALIAS asynclog)

target_include_directories(asynclog
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# 示例
option(ASYNCLOG_BUILD_EXAMPLES "Build examples" ON)
if(ASYNCLOG_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# 测试
option(ASYNCLOG_BUILD_TESTS "Build tests" ON)
if(ASYNCLOG_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
