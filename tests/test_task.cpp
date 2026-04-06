#include <corolib/task.hpp>
#include <iostream>
#include <cassert>

using namespace corolib;

#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    std::cout << "Running " << #name << "... "; \
    test_##name(); \
    std::cout << "PASSED" << std::endl; \
} while(0)
#define ASSERT(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAILED: " << #cond << " at line " << __LINE__ << std::endl; \
        std::exit(1); \
    } \
} while(0)

// 基础任务
Task<int> simple_task() {
    co_return 42;
}

Task<void> void_task() {
    co_return;
}

Task<std::string> string_task(const std::string& str) {
    co_return str;
}

TEST(task_creation) {
    auto task = simple_task();
    ASSERT(task.valid());
    ASSERT(!task.done());
}

TEST(task_get_value) {
    auto task = simple_task();
    int result = task.get();
    ASSERT(result == 42);
    ASSERT(task.done());
}

TEST(void_task) {
    auto task = void_task();
    task.get(); // 不应该抛出异常
    ASSERT(task.done());
}

TEST(task_move) {
    auto task1 = simple_task();
    auto task2 = std::move(task1);
    
    ASSERT(!task1.valid());
    ASSERT(task2.valid());
    
    int result = task2.get();
    ASSERT(result == 42);
}

TEST(chained_tasks) {
    auto chained = []() -> Task<int> {
        auto t1 = simple_task();
        auto r1 = co_await t1;
        auto t2 = simple_task();
        auto r2 = co_await t2;
        co_return r1 + r2;
    };
    
    auto task = chained();
    int result = task.get();
    ASSERT(result == 84);
}

TEST(task_with_parameters) {
    auto task = string_task("Hello");
    std::string result = task.get();
    ASSERT(result == "Hello");
}

TEST(exception_handling) {
    auto throwing_task = []() -> Task<int> {
        throw std::runtime_error("Test exception");
        co_return 0;
    };
    
    auto task = throwing_task();
    bool caught = false;
    try {
        task.get();
    } catch (const std::runtime_error& e) {
        caught = true;
        ASSERT(std::string(e.what()) == "Test exception");
    }
    ASSERT(caught);
}

TEST(exception_in_chain) {
    auto inner = []() -> Task<int> {
        throw std::runtime_error("Inner exception");
        co_return 0;
    };
    
    auto outer = [&inner]() -> Task<int> {
        try {
            auto result = co_await inner();
            co_return result;
        } catch (const std::runtime_error& e) {
            co_return -1;
        }
    };
    
    auto task = outer();
    int result = task.get();
    ASSERT(result == -1);
}

TEST(make_task) {
    auto task = make_task(100);
    int result = task.get();
    ASSERT(result == 100);
}

TEST(make_void_task) {
    auto task = make_task();
    task.get();
    ASSERT(task.done());
}

TEST(task_start) {
    auto task = simple_task();
    ASSERT(!task.done());
    task.start();
    // start()会推进协程，但不一定完成
}

TEST(multiple_awaits) {
    auto multi = []() -> Task<int> {
        int sum = 0;
        for (int i = 0; i < 5; ++i) {
            auto t = simple_task();
            sum += co_await t;
        }
        co_return sum;
    };
    
    auto task = multi();
    int result = task.get();
    ASSERT(result == 42 * 5);
}

int main() {
    std::cout << "=== Task Module Tests ===" << std::endl;
    
    RUN_TEST(task_creation);
    RUN_TEST(task_get_value);
    RUN_TEST(void_task);
    RUN_TEST(task_move);
    RUN_TEST(chained_tasks);
    RUN_TEST(task_with_parameters);
    RUN_TEST(exception_handling);
    RUN_TEST(exception_in_chain);
    RUN_TEST(make_task);
    RUN_TEST(make_void_task);
    RUN_TEST(task_start);
    RUN_TEST(multiple_awaits);
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}
