#include <corolib/base.hpp>
#include <iostream>
#include <cassert>

using namespace corolib;

// 简单的测试宏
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

TEST(coroutine_handle_default) {
    CoroutineHandle<> handle;
    ASSERT(!handle.valid());
    ASSERT(!handle);
    ASSERT(handle.done());
}

TEST(ref_counted) {
    struct TestRef : RefCounted {
        int value = 42;
    };
    
    auto* ptr = new TestRef();
    ASSERT(ptr->use_count() == 1);
    
    {
        RefPtr<TestRef> ref1(ptr);
        ASSERT(ref1->value == 42);
        ASSERT(ptr->use_count() == 1);
        
        {
            RefPtr<TestRef> ref2 = ref1;
            ASSERT(ref2->value == 42);
            ASSERT(ptr->use_count() == 2);
        }
        
        ASSERT(ptr->use_count() == 1);
    }
    
    // ptr应该已经被释放
}

TEST(ref_ptr_move) {
    struct TestRef : RefCounted {
        int value = 100;
    };
    
    auto* ptr = new TestRef();
    RefPtr<TestRef> ref1(ptr);
    ASSERT(ptr->use_count() == 1);
    
    RefPtr<TestRef> ref2 = std::move(ref1);
    ASSERT(!ref1);
    ASSERT(ref2->value == 100);
    ASSERT(ptr->use_count() == 1);
}

TEST(noop_awaiter) {
    NoopAwaiter awaiter;
    ASSERT(awaiter.await_ready());
    // await_suspend和await_resume是no-op
}

TEST(always_suspend_awaiter) {
    AlwaysSuspendAwaiter awaiter;
    ASSERT(!awaiter.await_ready());
    // await_suspend会立即恢复
}

TEST(coro_state_enum) {
    ASSERT(static_cast<int>(CoroState::Created) >= 0);
    ASSERT(static_cast<int>(CoroState::Running) >= 0);
    ASSERT(static_cast<int>(CoroState::Suspended) >= 0);
    ASSERT(static_cast<int>(CoroState::Completed) >= 0);
    ASSERT(static_cast<int>(CoroState::Cancelled) >= 0);
}

int main() {
    std::cout << "=== Base Module Tests ===" << std::endl;
    
    RUN_TEST(coroutine_handle_default);
    RUN_TEST(ref_counted);
    RUN_TEST(ref_ptr_move);
    RUN_TEST(noop_awaiter);
    RUN_TEST(always_suspend_awaiter);
    RUN_TEST(coro_state_enum);
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}
