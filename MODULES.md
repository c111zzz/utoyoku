# C++ 协程库 (corolib) 模块说明

## 项目概述

`corolib` 是一个基于 C++20 协程特性的现代协程库，采用模块化设计，提供了完整的异步编程工具集。

## 目录结构

```
corolib/
├── CMakeLists.txt              # 主CMake配置
├── include/corolib/
│   ├── corolib.hpp             # 主头文件（包含所有模块）
│   ├── base.hpp                # 基础模块
│   ├── task.hpp                # 任务模块
│   ├── scheduler.hpp           # 调度器模块
│   ├── sync.hpp                # 同步原语模块
│   ├── timer.hpp               # 定时器模块
│   ├── channel.hpp             # 通道模块
│   └── io.hpp                  # IO模块
├── examples/                   # 示例代码
└── tests/                      # 测试代码
```

## 模块详细说明

### 1. 基础模块 (base.hpp)

**功能**：提供协程的基础组件和工具

**主要组件**：

- **CoroutineHandle**：协程句柄的包装器，管理协程的生命周期
- **PromiseBase**：协程承诺类型的基础类，处理异常和状态管理
- **RefCounted**：引用计数基类，用于资源管理
- **RefPtr**：智能指针，基于引用计数的资源管理
- **Awaiter 概念**：定义可等待对象的接口
- **NoopAwaiter**：无操作等待器
- **AlwaysSuspendAwaiter**：始终挂起的等待器

**设计特点**：
- 提供了协程的基础抽象
- 支持异常传播
- 内存安全的资源管理
- 类型安全的协程句柄操作

### 2. 任务模块 (task.hpp)

**功能**：提供异步任务的创建、组合和管理

**主要组件**：

- **Task<T>**：异步任务类型，支持协程等待
- **TaskPromise**：任务的承诺类型，处理任务的结果和异常
- **when_all**：等待多个任务完成
- **make_task**：创建简单任务的辅助函数
- **defer**：延迟执行函数

**设计特点**：
- 支持任意类型的返回值
- 内置异常处理机制
- 支持任务的链式调用
- 提供任务组合操作

### 3. 调度器模块 (scheduler.hpp)

**功能**：管理协程的执行和调度

**主要组件**：

- **Scheduler**：调度器基类
- **InlineScheduler**：内联调度器（立即执行）
- **ThreadPoolScheduler**：线程池调度器
- **SingleThreadScheduler**：单线程调度器
- **schedule_to**：切换到指定调度器的等待器
- **current_scheduler**：获取当前调度器

**设计特点**：
- 支持多种调度策略
- 线程安全的任务提交
- 灵活的线程池配置
- 支持跨调度器切换

### 4. 同步原语模块 (sync.hpp)

**功能**：提供协程友好的同步原语

**主要组件**：

- **Mutex**：协程互斥锁
- **LockGuard**：RAII锁守卫
- **Semaphore**：信号量
- **ConditionVariable**：条件变量
- **Event**：事件
- **SharedMutex**：读写锁

**设计特点**：
- 非阻塞的协程等待
- 支持协作式多任务
- 避免线程阻塞
- 提供与标准库类似的接口

### 5. 定时器模块 (timer.hpp)

**功能**：提供协程友好的定时功能

**主要组件**：

- **sleep_for**：睡眠指定时间
- **sleep_until**：睡眠到指定时间点
- **TimerManager**：定时器管理器
- **retry**：重试机制
- **retry_with_backoff**：带指数退避的重试
- **periodic**：周期性执行
- **delay**：延迟执行

**设计特点**：
- 基于协程的非阻塞等待
- 支持定时器管理
- 灵活的重试策略
- 精确的时间控制

### 6. 通道模块 (channel.hpp)

**功能**：提供协程间通信的通道

**主要组件**：

- **UnboundedChannel**：无界通道
- **BoundedChannel**：有界通道
- **Channel**：无界通道的别名
- **map**：通道值转换
- **filter**：通道值过滤
- **fan_out**：扇出（一个发送者到多个接收者）
- **fan_in**：扇入（多个发送者到一个接收者）

**设计特点**：
- 阻塞式的发送和接收
- 支持通道关闭
- 灵活的通道操作
- 支持多生产者多消费者场景

### 7. IO模块 (io.hpp)

**功能**：提供异步IO操作

**主要组件**：

- **IoScheduler**：IO操作调度器
- **async_read_file**：异步文件读取
- **async_write_file**：异步文件写入
- **async**：异步执行任意函数
- **HttpClient**：HTTP客户端（模拟）
- **DatabaseConnection**：数据库连接（模拟）
- **BufferedReader**：缓冲读取器
- **BufferedWriter**：缓冲写入器

**设计特点**：
- 基于线程池的IO操作
- 非阻塞的文件操作
- 模拟网络和数据库操作
- 支持各种IO模式

## 核心概念

### 协程基础

C++20 协程的核心概念：
- **协程**：可以暂停执行并在稍后恢复的函数
- **等待器**：决定协程何时挂起和恢复
- **承诺类型**：管理协程的状态和结果
- **协程句柄**：管理协程的生命周期

### 异步编程模型

`corolib` 采用的异步编程模型：
- **基于任务**：使用 `Task<T>` 表示异步操作
- **非阻塞**：协程挂起时不会阻塞线程
- **协作式**：任务通过 `co_await` 协作执行
- **结构化**：保持代码的线性结构

## 使用示例

### 基础任务

```cpp
Task<int> add(int a, int b) {
    co_return a + b;
}

// 使用
auto result = add(5, 3).get(); // 同步获取结果
```

### 异步文件操作

```cpp
Task<void> file_example() {
    auto content = co_await async_read_file("test.txt");
    std::cout << content << std::endl;
    co_await async_write_file("output.txt", "Hello Coroutines!");
    co_return;
}
```

### 并发任务

```cpp
Task<void> concurrent_example() {
    ThreadPoolScheduler scheduler(4);
    
    std::vector<Task<int>> tasks;
    for (int i = 0; i < 10; ++i) {
        tasks.push_back(do_work(i, 100));
    }
    
    for (auto& task : tasks) {
        scheduler.schedule(task.handle());
    }
    
    // 等待结果
    for (auto& task : tasks) {
        auto result = co_await task;
        std::cout << "Result: " << result << std::endl;
    }
    
    co_return;
}
```

### 通道通信

```cpp
Task<void> channel_example() {
    Channel<int> channel;
    
    // 生产者
    auto producer = [&channel]() -> Task<void> {
        for (int i = 0; i < 10; ++i) {
            co_await channel.send(i);
        }
        channel.close();
        co_return;
    };
    
    // 消费者
    auto consumer = [&channel]() -> Task<void> {
        while (true) {
            auto value = co_await channel.receive();
            if (!value) break;
            std::cout << "Received: " << *value << std::endl;
        }
        co_return;
    };
    
    auto prod = producer();
    auto cons = consumer();
    
    prod.start();
    cons.start();
    
    co_await prod;
    co_await cons;
    
    co_return;
}
```

## 性能特性

- **零额外开销**：协程挂起和恢复的开销很小
- **内存高效**：避免了线程创建和上下文切换的开销
- **可扩展性**：线程池调度器支持高并发场景
- **响应性**：非阻塞操作提高系统响应速度

## 适用场景

- **IO密集型应用**：网络服务器、文件处理
- **并发任务**：后台任务、批量处理
- **实时系统**：需要低延迟的应用
- **复杂异步流程**：需要清晰表达的异步逻辑

## 与其他协程库的比较

| 特性 | corolib | Boost.Asio | libuv |
|------|---------|-----------|-------|
| 基于标准 | C++20 协程 | 自定义协程 | 回调风格 |
| 易用性 | 简洁API | 复杂API | 底层API |
| 性能 | 优秀 | 优秀 | 优秀 |
| 生态 | 轻量级 | 丰富 | 丰富 |
| 跨平台 | 是 | 是 | 是 |

## 未来发展

- **网络IO**：完善网络库支持
- **定时器**：更精确的定时器实现
- **协程池**：协程重用机制
- **更多工具**：信号处理、进程管理等
- **文档完善**：更详细的使用文档

## 总结

`corolib` 是一个现代、高效、易用的C++协程库，提供了完整的异步编程工具集。它充分利用了C++20协程的特性，为开发者提供了一种简洁、直观的异步编程方式，适用于各种需要并发和异步处理的场景。

通过模块化的设计，`corolib` 使得复杂的异步逻辑变得清晰易读，同时保持了高性能和可扩展性。无论是构建网络服务器、处理文件IO，还是实现复杂的并发任务，`corolib` 都能为开发者提供强大的支持。