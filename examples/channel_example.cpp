#include <corolib/corolib.hpp>
#include <iostream>
#include <vector>

using namespace corolib;

// 基础通道示例
Task<void> basic_channel_example() {
    std::cout << "\n=== Basic Channel Example ===" << std::endl;
    
    Channel<int> channel;
    
    auto producer = [&channel]() -> Task<void> {
        for (int i = 0; i < 5; ++i) {
            std::cout << "Producing: " << i << std::endl;
            co_await channel.send(i);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        channel.close();
        std::cout << "Producer closed channel" << std::endl;
        co_return;
    };
    
    auto consumer = [&channel]() -> Task<void> {
        while (true) {
            auto value = co_await channel.receive();
            if (!value) {
                std::cout << "Consumer: channel closed" << std::endl;
                break;
            }
            std::cout << "Consumed: " << *value << std::endl;
        }
        co_return;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    // 等待完成
    while (!cons.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

// 有界通道示例
Task<void> bounded_channel_example() {
    std::cout << "\n=== Bounded Channel Example ===" << std::endl;
    
    BoundedChannel<int> channel(2); // 容量为2
    
    auto producer = [&channel]() -> Task<void> {
        for (int i = 0; i < 5; ++i) {
            std::cout << "Trying to send: " << i << std::endl;
            co_await channel.send(i);
            std::cout << "Sent: " << i << " (channel size: " << channel.size() << ")" << std::endl;
        }
        channel.close();
        co_return;
    };
    
    auto consumer = [&channel]() -> Task<void> {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        
        while (true) {
            auto value = co_await channel.receive();
            if (!value) break;
            std::cout << "Received: " << *value << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
        co_return;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    while (!cons.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

// 多生产者单消费者示例
Task<void> multi_producer_example() {
    std::cout << "\n=== Multi-Producer Single-Consumer Example ===" << std::endl;
    
    Channel<std::string> channel;
    const int num_producers = 3;
    
    auto producer = [&channel](int id) -> Task<void> {
        for (int i = 0; i < 3; ++i) {
            std::string msg = "Producer " + std::to_string(id) + " - Message " + std::to_string(i);
            co_await channel.send(msg);
        }
        co_return;
    };
    
    auto consumer = [&channel, num_producers]() -> Task<void> {
        int closed_count = 0;
        while (closed_count < num_producers) {
            auto value = co_await channel.receive();
            if (!value) {
                ++closed_count;
                continue;
            }
            std::cout << "Consumed: " << *value << std::endl;
        }
        co_return;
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
    
    while (!cons.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

// 通道映射和过滤示例
Task<void> transform_example() {
    std::cout << "\n=== Channel Transform Example ===" << std::endl;
    
    Channel<int> input;
    Channel<int> output;
    
    // 映射：平方
    auto mapper = [&input, &output]() -> Task<void> {
        co_await map(input, output, [](int x) { return x * x; });
        co_return;
    };
    
    // 过滤：偶数
    Channel<int> filtered;
    auto filter_task = [&output, &filtered]() -> Task<void> {
        co_await filter(output, filtered, [](int x) { return x % 2 == 0; });
        co_return;
    };
    
    // 生产者
    auto producer = [&input]() -> Task<void> {
        for (int i = 1; i <= 10; ++i) {
            co_await input.send(i);
        }
        input.close();
        co_return;
    };
    
    // 消费者
    auto consumer = [&filtered]() -> Task<void> {
        while (true) {
            auto value = co_await filtered.receive();
            if (!value) break;
            std::cout << "Filtered result: " << *value << std::endl;
        }
        co_return;
    };
    
    auto prod = producer();
    auto map_task = mapper();
    auto filt_task = filter_task();
    auto cons = consumer();
    
    prod.start();
    map_task.start();
    filt_task.start();
    cons.start();
    
    while (!cons.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

// 扇出示例
Task<void> fan_out_example() {
    std::cout << "\n=== Fan-Out Example ===" << std::endl;
    
    Channel<int> input;
    Channel<int> output1;
    Channel<int> output2;
    
    std::vector<Channel<int>*> outputs = {&output1, &output2};
    
    auto fanout_task = [&input, &outputs]() -> Task<void> {
        co_await fan_out(input, outputs);
        co_return;
    };
    
    auto producer = [&input]() -> Task<void> {
        for (int i = 0; i < 5; ++i) {
            co_await input.send(i);
            std::cout << "Produced: " << i << std::endl;
        }
        input.close();
        co_return;
    };
    
    auto consumer1 = [&output1]() -> Task<void> {
        while (true) {
            auto value = co_await output1.receive();
            if (!value) break;
            std::cout << "Consumer 1 received: " << *value << std::endl;
        }
        co_return;
    };
    
    auto consumer2 = [&output2]() -> Task<void> {
        while (true) {
            auto value = co_await output2.receive();
            if (!value) break;
            std::cout << "Consumer 2 received: " << *value << std::endl;
        }
        co_return;
    };
    
    auto prod = producer();
    auto fan = fanout_task();
    auto cons1 = consumer1();
    auto cons2 = consumer2();
    
    prod.start();
    fan.start();
    cons1.start();
    cons2.start();
    
    while (!cons1.done() || !cons2.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

// 通道性能测试
Task<void> channel_performance_test() {
    std::cout << "\n=== Channel Performance Test ===" << std::endl;
    
    const int num_messages = 10000;
    Channel<int> channel;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    auto producer = [&channel, num_messages]() -> Task<void> {
        for (int i = 0; i < num_messages; ++i) {
            co_await channel.send(i);
        }
        channel.close();
        co_return;
    };
    
    auto consumer = [&channel, num_messages]() -> Task<int> {
        int count = 0;
        while (true) {
            auto value = co_await channel.receive();
            if (!value) break;
            ++count;
        }
        co_return count;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    int received = cons.get();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Sent " << num_messages << " messages, received " << received << std::endl;
    std::cout << "Time: " << duration.count() << " ms" << std::endl;
    std::cout << "Throughput: " << (num_messages * 1000.0 / duration.count()) << " msg/s" << std::endl;
    
    co_return;
}

// 错误处理示例
Task<void> error_handling_example() {
    std::cout << "\n=== Error Handling Example ===" << std::endl;
    
    Channel<int> channel;
    
    auto producer = [&channel]() -> Task<void> {
        for (int i = 0; i < 3; ++i) {
            co_await channel.send(i);
        }
        channel.close();
        co_return;
    };
    
    auto consumer = [&channel]() -> Task<void> {
        try {
            while (true) {
                auto value = co_await channel.receive();
                if (!value) {
                    std::cout << "Channel closed normally" << std::endl;
                    break;
                }
                std::cout << "Received: " << *value << std::endl;
                
                if (*value == 1) {
                    throw std::runtime_error("Simulated error");
                }
            }
        } catch (const std::exception& e) {
            std::cout << "Caught exception: " << e.what() << std::endl;
        }
        co_return;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    while (!cons.done()) {
        std::this_thread::yield();
    }
    
    co_return;
}

int main() {
    std::cout << "=== Channel Examples ===" << std::endl;
    
    auto task1 = basic_channel_example();
    task1.get();
    
    auto task2 = bounded_channel_example();
    task2.get();
    
    auto task3 = multi_producer_example();
    task3.get();
    
    auto task4 = transform_example();
    task4.get();
    
    auto task5 = fan_out_example();
    task5.get();
    
    auto task6 = channel_performance_test();
    task6.get();
    
    auto task7 = error_handling_example();
    task7.get();
    
    std::cout << "\nAll channel examples completed!" << std::endl;
    return 0;
}
