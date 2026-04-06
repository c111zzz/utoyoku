#include <corolib/corolib.hpp>
#include <iostream>
#include <string>

using namespace corolib;

// 基础Task示例
Task<int> add(int a, int b) {
    std::cout << "Calculating " << a << " + " << b << std::endl;
    co_return a + b;
}

Task<void> print_message(const std::string& msg) {
    std::cout << "Message: " << msg << std::endl;
    co_return;
}

// 链式调用示例
Task<int> calculate() {
    auto result1 = co_await add(10, 20);
    auto result2 = co_await add(result1, 30);
    co_return result2;
}

// 异常处理示例
Task<int> may_throw(bool should_throw) {
    if (should_throw) {
        throw std::runtime_error("Something went wrong!");
    }
    co_return 42;
}

Task<void> handle_exceptions() {
    try {
        auto result = co_await may_throw(true);
        std::cout << "Result: " << result << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Caught exception: " << e.what() << std::endl;
    }
    
    try {
        auto result = co_await may_throw(false);
        std::cout << "Result: " << result << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Caught exception: " << e.what() << std::endl;
    }
    
    co_return;
}

// 组合多个Task
Task<std::tuple<int, int, int>> parallel_computation() {
    auto task1 = add(1, 2);
    auto task2 = add(3, 4);
    auto task3 = add(5, 6);
    
    // 启动所有任务
    task1.start();
    task2.start();
    task3.start();
    
    // 等待所有结果
    auto r1 = co_await task1;
    auto r2 = co_await task2;
    auto r3 = co_await task3;
    
    co_return std::make_tuple(r1, r2, r3);
}

int main() {
    std::cout << "=== Basic Task Example ===" << std::endl;
    
    // 简单任务
    auto task1 = add(5, 3);
    std::cout << "5 + 3 = " << task1.get() << std::endl;
    
    std::cout << "\n=== Void Task Example ===" << std::endl;
    auto task2 = print_message("Hello, Coroutines!");
    task2.get();
    
    std::cout << "\n=== Chained Tasks Example ===" << std::endl;
    auto task3 = calculate();
    std::cout << "Chained result: " << task3.get() << std::endl;
    
    std::cout << "\n=== Exception Handling Example ===" << std::endl;
    auto task4 = handle_exceptions();
    task4.get();
    
    std::cout << "\n=== Parallel Computation Example ===" << std::endl;
    auto task5 = parallel_computation();
    auto [r1, r2, r3] = task5.get();
    std::cout << "Results: " << r1 << ", " << r2 << ", " << r3 << std::endl;
    
    std::cout << "\n=== Using make_task ===" << std::endl;
    auto task6 = make_task(100);
    std::cout << "make_task result: " << task6.get() << std::endl;
    
    std::cout << "\nAll examples completed!" << std::endl;
    return 0;
}
