#include <corolib/channel.hpp>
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

TEST(unbounded_channel_basic) {
    Channel<int> channel;
    
    ASSERT(channel.empty());
    ASSERT(channel.size() == 0);
    ASSERT(!channel.is_closed());
}

TEST(unbounded_channel_send_receive) {
    Channel<int> channel;
    
    auto producer = [&channel]() -> Task<void> {
        co_await channel.send(42);
        co_return;
    };
    
    auto consumer = [&channel]() -> Task<int> {
        auto value = co_await channel.receive();
        co_return value.value_or(-1);
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    int result = cons.get();
    ASSERT(result == 42);
}

TEST(unbounded_channel_close) {
    Channel<int> channel;
    
    channel.close();
    ASSERT(channel.is_closed());
    
    // 关闭后发送应该失败
    auto send_task = [&channel]() -> Task<void> {
        try {
            co_await channel.send(1);
            ASSERT(false); // 不应该到达这里
        } catch (const ChannelClosedException&) {
            // 预期异常
        }
        co_return;
    };
    
    auto task = send_task();
    task.start();
    
    while (!task.done()) {
        std::this_thread::yield();
    }
}

TEST(unbounded_channel_multiple_values) {
    Channel<int> channel;
    const int num_values = 100;
    
    auto producer = [&channel, num_values]() -> Task<void> {
        for (int i = 0; i < num_values; ++i) {
            co_await channel.send(i);
        }
        channel.close();
        co_return;
    };
    
    auto consumer = [&channel]() -> Task<int> {
        int sum = 0;
        while (true) {
            auto value = co_await channel.receive();
            if (!value) break;
            sum += *value;
        }
        co_return sum;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    int result = cons.get();
    int expected = (num_values - 1) * num_values / 2;
    ASSERT(result == expected);
}

TEST(bounded_channel_basic) {
    BoundedChannel<int> channel(3);
    
    ASSERT(channel.capacity() == 3);
    ASSERT(channel.empty());
    ASSERT(!channel.full());
}

TEST(bounded_channel_capacity) {
    BoundedChannel<int> channel(2);
    
    ASSERT(channel.try_send(1));
    ASSERT(channel.try_send(2));
    ASSERT(!channel.try_send(3)); // 已满
    
    ASSERT(channel.size() == 2);
    ASSERT(channel.full());
}

TEST(bounded_channel_blocking_send) {
    BoundedChannel<int> channel(1);
    
    auto producer = [&channel]() -> Task<void> {
        co_await channel.send(1);
        co_await channel.send(2); // 应该阻塞直到有空间
        co_return;
    };
    
    auto consumer = [&channel]() -> Task<void> {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        auto value = co_await channel.receive();
        ASSERT(value == 1);
        co_return;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    while (!prod.done()) {
        std::this_thread::yield();
    }
}

TEST(try_send_try_receive) {
    Channel<std::string> channel;
    
    ASSERT(channel.try_send("hello"));
    ASSERT(channel.size() == 1);
    
    auto value = channel.try_receive();
    ASSERT(value.has_value());
    ASSERT(*value == "hello");
    ASSERT(channel.empty());
    
    auto empty = channel.try_receive();
    ASSERT(!empty.has_value());
}

TEST(multi_producer_single_consumer) {
    Channel<int> channel;
    const int num_producers = 3;
    const int values_per_producer = 10;
    
    auto producer = [&channel](int id) -> Task<void> {
        for (int i = 0; i < values_per_producer; ++i) {
            co_await channel.send(id * 100 + i);
        }
        co_return;
    };
    
    auto consumer = [&channel, num_producers, values_per_producer]() -> Task<int> {
        int count = 0;
        int producer_done = 0;
        while (producer_done < num_producers) {
            auto value = co_await channel.receive();
            if (!value) {
                ++producer_done;
                continue;
            }
            ++count;
        }
        co_return count;
    };
    
    std::vector<Task<void>> producers;
    for (int i = 0; i < num_producers; ++i) {
        producers.push_back(producer(i));
    }
    
    auto cons = consumer();
    
    for (auto& prod : producers) {
        prod.start();
    }
    cons.start();
    
    // 等待所有生产者完成
    for (auto& prod : producers) {
        while (!prod.done()) {
            std::this_thread::yield();
        }
    }
    
    channel.close();
    
    int result = cons.get();
    ASSERT(result == num_producers * values_per_producer);
}

TEST(channel_map) {
    Channel<int> input;
    Channel<int> output;
    
    auto mapper = [&input, &output]() -> Task<void> {
        co_await map(input, output, [](int x) { return x * x; });
        co_return;
    };
    
    auto producer = [&input]() -> Task<void> {
        for (int i = 1; i <= 5; ++i) {
            co_await input.send(i);
        }
        input.close();
        co_return;
    };
    
    auto consumer = [&output]() -> Task<int> {
        int sum = 0;
        while (true) {
            auto value = co_await output.receive();
            if (!value) break;
            sum += *value;
        }
        co_return sum;
    };
    
    auto map_task = mapper();
    auto prod = producer();
    auto cons = consumer();
    
    map_task.start();
    prod.start();
    cons.start();
    
    int result = cons.get();
    // 1^2 + 2^2 + 3^2 + 4^2 + 5^2 = 55
    ASSERT(result == 55);
}

TEST(channel_filter) {
    Channel<int> input;
    Channel<int> output;
    
    auto filter_task = [&input, &output]() -> Task<void> {
        co_await filter(input, output, [](int x) { return x % 2 == 0; });
        co_return;
    };
    
    auto producer = [&input]() -> Task<void> {
        for (int i = 1; i <= 10; ++i) {
            co_await input.send(i);
        }
        input.close();
        co_return;
    };
    
    auto consumer = [&output]() -> Task<int> {
        int count = 0;
        while (true) {
            auto value = co_await output.receive();
            if (!value) break;
            ++count;
        }
        co_return count;
    };
    
    auto filt = filter_task();
    auto prod = producer();
    auto cons = consumer();
    
    filt.start();
    prod.start();
    cons.start();
    
    int result = cons.get();
    // 1-10中有5个偶数
    ASSERT(result == 5);
}

int main() {
    std::cout << "=== Channel Module Tests ===" << std::endl;
    
    RUN_TEST(unbounded_channel_basic);
    RUN_TEST(unbounded_channel_send_receive);
    RUN_TEST(unbounded_channel_close);
    RUN_TEST(unbounded_channel_multiple_values);
    RUN_TEST(bounded_channel_basic);
    RUN_TEST(bounded_channel_capacity);
    RUN_TEST(bounded_channel_blocking_send);
    RUN_TEST(try_send_try_receive);
    RUN_TEST(multi_producer_single_consumer);
    RUN_TEST(channel_map);
    RUN_TEST(channel_filter);
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}
