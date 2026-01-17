# Module 2: Task-Based Concurrency Patterns

## 🎯 Learning Objectives

By the end of this module, you will:
- Understand task abstraction and type erasure
- Implement the Executor pattern with multiple strategies
- Build simple, delayed, and periodic task types
- Master task result handling and futures
- Create composable, reusable task components
- Apply dependency injection for execution policies

## 📚 Theory

### What is Task-Based Concurrency?

**Task-based concurrency** shifts focus from managing threads directly to defining units of work (tasks) that can be executed asynchronously. This abstraction:

1. **Decouples** what to execute from where/when it executes
2. **Simplifies** code by hiding thread management complexity
3. **Enables** composition of asynchronous operations
4. **Improves** testability through dependency injection

### Thread-Based vs Task-Based Programming

#### Traditional Thread-Based Approach ❌
```cpp
void ProcessData(const Data& data) {
    std::thread t1([&data]() { 
        ProcessChunk1(data); 
    });
    std::thread t2([&data]() { 
        ProcessChunk2(data); 
    });
    t1.join();
    t2.join();
}
```

**Problems**:
- Direct thread creation (expensive)
- Manual thread management
- No abstraction or reusability
- Hard to test without actual threads

#### Modern Task-Based Approach ✅
```cpp
void ProcessData(const Data& data, Executor& executor) {
    auto future1 = executor.Submit([&data]() { 
        return ProcessChunk1(data); 
    });
    auto future2 = executor.Submit([&data]() { 
        return ProcessChunk2(data); 
    });
    auto result1 = future1.Get();
    auto result2 = future2.Get();
}
```

**Benefits**:
- Thread pool reuse (efficient)
- Executor abstraction (flexible)
- Testable with mock executor
- Composable with futures

### Core Components

#### 1. Task Interface

The `Task` class is the abstract base for all executable units:

```cpp
class Task {
public:
    virtual ~Task() = default;
    
    // Execute the task with cancellation support
    virtual void operator()(const stop_token& token) = 0;
    
    // Get stop source for cancellation
    virtual stop_source GetStopSource() const noexcept = 0;
};
```

**Key Design Decisions**:
- **Type Erasure**: Hides callable type (function, lambda, functor)
- **Stop Token**: Enables cooperative cancellation
- **Virtual Interface**: Allows polymorphic task handling

#### 2. Executor Pattern

The `Executor` provides a uniform interface for task execution:

```cpp
class Executor {
public:
    virtual ~Executor() = default;
    
    // Enqueue task for async execution
    virtual void Enqueue(unique_ptr<Task> task) = 0;
    
    // Submit callable and return future
    template<typename Callable, typename... Args>
    auto Submit(Callable&& callable, Args&&... args) -> Future<ReturnType>;
    
    // Check if shutdown is requested
    virtual bool ShutdownRequested() const noexcept = 0;
    
    // Initiate graceful shutdown
    virtual void Shutdown() noexcept = 0;
    
    // Query concurrency level
    virtual size_t MaxConcurrencyLevel() const noexcept = 0;
};
```

**Executor Implementations**:

| Type | Description | Use Case |
|------|-------------|----------|
| **ThreadPool** | Fixed worker threads | CPU-bound tasks, bounded resources |
| **LongRunningThreadsContainer** | One thread per task | I/O-bound, blocking operations |
| **ImmediateExecutor** | Runs in caller's thread | Testing, synchronous execution |
| **MockExecutor** | Records calls for testing | Unit tests |

### Task Types

#### Simple Task

Wraps a callable for one-time execution:

```cpp
auto task = SimpleTaskFactory::Create(
    executor.GetMemoryResource(),
    []() { 
        std::cout << "Hello from task!\n"; 
    }
);
executor.Enqueue(std::move(task));
```

**Characteristics**:
- Execute once
- Optional return value via future
- Supports stop tokens
- Type-erased callable

#### Delayed Task

Executes after a specified delay:

```cpp
auto delayed_task = DelayedTaskFactory::Create(
    executor.GetMemoryResource(),
    std::chrono::seconds(5),
    []() { 
        std::cout << "Delayed execution!\n"; 
    }
);
executor.Enqueue(std::move(delayed_task));
```

**Use Cases**:
- Timeouts
- Retry logic with backoff
- Scheduled operations
- Debouncing

#### Periodic Task

Executes repeatedly at fixed intervals:

```cpp
auto periodic_task = PeriodicTaskFactory::Create(
    executor.GetMemoryResource(),
    std::chrono::milliseconds(100),
    [](const stop_token& token) {
        if (!token.stop_requested()) {
            std::cout << "Periodic tick!\n";
        }
    }
);
executor.Enqueue(std::move(periodic_task));

// Later: stop the task
periodic_task->GetStopSource().request_stop();
```

**Use Cases**:
- Polling
- Heartbeat signals
- Periodic cleanup
- Monitoring/metrics

### Type Erasure Pattern

**Challenge**: Store callables of different types in a container:

```cpp
auto lambda = []() { return 42; };
auto functor = MyFunctor();
auto function = &MyFunction;

// How to store these in the same vector?
```

**Solution**: Type erasure via virtual interface:

```cpp
template<typename Callable>
class SimpleTask : public Task {
    Callable callable_;
    
public:
    void operator()(const stop_token& token) override {
        callable_(token);
    }
};

// Factory creates appropriate type
template<typename Callable>
auto SimpleTaskFactory::Create(Callable&& c) -> unique_ptr<Task> {
    return make_unique<SimpleTask<Callable>>(std::forward<Callable>(c));
}
```

### Task Results and Futures

Tasks can return values via the Future/Promise pattern:

```cpp
// Submit task that returns a value
auto future = executor.Submit([]() { 
    return ComputeExpensiveResult(); 
});

// Do other work...

// Block until result is ready
auto result = future.Get();
```

**Key Classes**:
- `TaskResult<T>`: Base class for result storage
- `SharedTaskResult<T>`: Allows multiple futures (like std::shared_future)
- `InterruptibleFuture<T>`: Future with cancellation support
- `InterruptiblePromise<T>`: Promise with cancellation support

## 🔍 Reference Implementation Analysis

### Task Hierarchy

```
           ┌──────────┐
           │   Task   │ (abstract interface)
           └────┬─────┘
                │
      ┌─────────┴─────────┬──────────────┐
      │                   │              │
┌─────▼─────┐    ┌───────▼──────┐  ┌───▼────────┐
│SimpleTask │    │ DelayedTask  │  │PeriodicTask│
│ (generic) │    │              │  │            │
└───────────┘    └──────────────┘  └────────────┘
```

### SimpleTask Template

```cpp
template<typename CallableType, typename... ArgumentTypes>
class SimpleTask : public SimpleTaskBase {
    using ResultType = invoke_result_t<CallableType, stop_token&, ArgumentTypes...>;
    
    CallableType callable_;
    tuple<ArgumentTypes...> arguments_;
    InterruptiblePromise<ResultType> promise_;
    
public:
    void operator()(const stop_token token) override {
        try {
            if constexpr (is_void_v<ResultType>) {
                std::apply(callable_, 
                          std::tuple_cat(std::make_tuple(token), arguments_));
                promise_.SetValue();
            } else {
                auto result = std::apply(callable_, 
                                        std::tuple_cat(std::make_tuple(token), arguments_));
                promise_.SetValue(std::move(result));
            }
        } catch (...) {
            promise_.SetException(std::current_exception());
        }
    }
    
    InterruptibleFuture<ResultType> GetFuture() {
        return promise_.GetFuture();
    }
};
```

**Key Features**:
- Template accepts any callable type
- Stores callable and arguments in tuple
- Uses `std::apply` for invocation
- Handles both void and non-void return types
- Exception propagation via promise

### Executor Submit Method

```cpp
template<typename CallableType, typename... ArgumentTypes>
auto Executor::Submit(CallableType&& callable, ArgumentTypes&&... arguments) {
    // Create task with factory
    auto [task, future] = SimpleTaskFactory::CreateWithFuture(
        GetMemoryResource(),
        std::forward<CallableType>(callable),
        std::forward<ArgumentTypes>(arguments)...
    );
    
    // Enqueue for execution
    Enqueue(std::move(task));
    
    // Return future to caller
    return future;
}
```

## 💻 Lab Exercises

### Lab 1: Task Interface and Type Erasure (35 minutes)
**File**: `lab_01_task_interface.cpp`

Implement:
- Abstract `Task` base class
- `SimpleTask<Callable>` template
- `TaskFactory::Create()` method

**Goals**:
- Understand type erasure
- Practice template metaprogramming
- Handle different callable types

### Lab 2: Executor Pattern (30 minutes)
**File**: `lab_02_executor_pattern.cpp`

Implement:
- `Executor` abstract interface
- `ImmediateExecutor` (runs in-place)
- `Submit()` template method

**Goals**:
- Apply strategy pattern
- Decouple execution policy
- Enable testability

### Lab 3: Task Results and Futures (40 minutes)
**File**: `lab_03_task_results.cpp`

Implement:
- `TaskResult<T>` storage
- Return value propagation
- Exception handling

**Goals**:
- Connect tasks to futures
- Handle both value and void returns
- Propagate exceptions correctly

### Lab 4: Delayed Task (25 minutes)
**File**: `lab_04_delayed_task.cpp`

Implement:
- `DelayedTask` class
- Sleep-then-execute logic
- Interruptible delay

**Goals**:
- Work with time durations
- Support cancellation during delay
- Practice RAII with timers

### Lab 5: Periodic Task (30 minutes)
**File**: `lab_05_periodic_task.cpp`

Implement:
- `PeriodicTask` class
- Repeat-until-cancelled loop
- Jitter compensation

**Goals**:
- Build recurring execution
- Handle stop tokens properly
- Maintain timing accuracy

## 🧪 Testing Strategy

### Unit Tests
- Task creation with different callables (lambda, function pointer, functor)
- Executor interface compliance
- Return value propagation
- Exception propagation
- Stop token handling
- Delayed execution timing
- Periodic execution intervals

### Integration Tests
- Task execution in ThreadPool
- Concurrent task submission
- Shutdown during task execution
- Memory allocator usage

### Mock Tests
- MockExecutor for testing client code
- Verify task enqueue calls
- Test execution ordering

## 🔧 Design Patterns Applied

### 1. Strategy Pattern
```cpp
void ProcessData(Executor& executor) {
    // Same code works with any executor implementation
    executor.Submit([](){ /* work */ });
}
```

### 2. Template Method
```cpp
class SimpleTaskBase : public Task {
protected:
    virtual void ExecuteImpl() = 0; // Subclass implements
    
public:
    void operator()() final {
        SetupLogging();
        ExecuteImpl();      // Call subclass implementation
        CleanupResources();
    }
};
```

### 3. Factory Pattern
```cpp
class SimpleTaskFactory {
public:
    template<typename Callable>
    static auto Create(Callable&& c) -> unique_ptr<Task> {
        return make_unique<SimpleTask<Callable>>(forward<Callable>(c));
    }
};
```

### 4. Dependency Injection
```cpp
class DataProcessor {
    Executor& executor_;
    
public:
    DataProcessor(Executor& exec) : executor_(exec) {}
    
    void Process() {
        executor_.Submit([](){ /* work */ });
    }
};

// Usage
ThreadPool pool(4);
DataProcessor processor(pool); // Inject dependency
```

## 🔒 Safety Considerations

### Memory Safety
✅ Custom allocator support  
✅ No heap allocation in hot path (task creation uses allocator)  
✅ RAII for task lifecycle  
✅ Exception-safe promise handling  

### Concurrency Safety
✅ Tasks are move-only (unique ownership)  
✅ Stop tokens prevent data races  
✅ Promise/future synchronization  
✅ Thread-safe task submission  

### Type Safety
✅ Compile-time callable verification  
✅ Type-safe return value propagation  
✅ SFINAE for invalid callable signatures  

## 🐛 Common Pitfalls

### 1. **Capturing by Reference in Tasks**
```cpp
// ❌ WRONG - dangling reference
void ProcessData() {
    std::string data = "important";
    executor.Submit([&data]() {
        UseData(data); // data may be destroyed!
    });
}

// ✅ CORRECT - capture by value or use shared_ptr
void ProcessData() {
    auto data = std::make_shared<std::string>("important");
    executor.Submit([data]() {
        UseData(*data);
    });
}
```

### 2. **Forgetting to Handle Stop Token**
```cpp
// ❌ WRONG - ignores cancellation
auto task = PeriodicTask([]() {
    while (true) { // Never stops!
        DoWork();
    }
});

// ✅ CORRECT - check stop token
auto task = PeriodicTask([](const stop_token& token) {
    while (!token.stop_requested()) {
        DoWork();
    }
});
```

### 3. **Not Storing Future**
```cpp
// ❌ WRONG - future destroyed immediately
executor.Submit([]() { 
    return ExpensiveComputation(); 
}); // Result lost!

// ✅ CORRECT - store future
auto future = executor.Submit([]() { 
    return ExpensiveComputation(); 
});
auto result = future.Get();
```

## 📊 Performance Considerations

### Task Creation Overhead
- Use custom allocators for task storage
- Avoid unnecessary copies of captured variables
- Prefer move semantics for large objects

### Executor Choice
- **ThreadPool**: Best for short CPU-bound tasks
- **LongRunningThreads**: Best for blocking I/O operations
- **Immediate**: Best for testing or no-threading scenarios

### Granularity
- Too fine-grained: Overhead dominates useful work
- Too coarse-grained: Poor load balancing
- Rule of thumb: Tasks should run for at least 1ms

## 📚 Further Reading

- **C++20 Executors Proposal** (P0443)
- **Asio Executor Model**: Boost.Asio documentation
- **Type Erasure in C++**: Article by Klaus Iglberger
- **Task Parallelism**: Intel TBB documentation

## ✅ Module Checklist

Before moving to Module 3, ensure you can:

- [ ] Explain type erasure and its benefits
- [ ] Implement the Task interface
- [ ] Create an Executor implementation
- [ ] Use the Submit() method with futures
- [ ] Build delayed and periodic tasks
- [ ] Handle stop tokens for cancellation
- [ ] Propagate return values and exceptions
- [ ] Apply dependency injection with executors

## 🚀 Next Steps

Continue to **Module 3: Futures and Promises** to master asynchronous result handling!

---

**Estimated Time**: 4-5 hours  
**Difficulty**: Intermediate  
**Prerequisites**: Module 1, template metaprogramming basics
