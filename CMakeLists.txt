cmake_minimum_required(VERSION 3.20)
project(corolib VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(MSVC)
    add_compile_options(/W4 /WX-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 头文件库
add_library(corolib INTERFACE)
add_library(corolib::corolib ALIAS corolib)

target_include_directories(corolib
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# 示例
option(COROLIB_BUILD_EXAMPLES "Build examples" ON)
if(COROLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# 测试
option(COROLIB_BUILD_TESTS "Build tests" ON)
if(COROLIB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
