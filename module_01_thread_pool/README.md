# Module 1: Thread Pool Fundamentals

## 🎯 Learning Objectives

By the end of this module, you will:
- Understand thread pool architecture and design patterns
- Implement a production-ready thread pool from scratch
- Master worker thread lifecycle management
- Build efficient task queuing mechanisms
- Implement graceful shutdown strategies
- Apply ASIL-B safety considerations

## 📚 Theory

### What is a Thread Pool?

A **thread pool** is a software design pattern for managing multiple threads efficiently. Instead of creating and destroying threads for each task (expensive operations), a thread pool:

1. **Pre-creates** a fixed number of worker threads at startup
2. **Reuses** these threads to execute multiple tasks
3. **Queues** tasks when all threads are busy
4. **Manages** thread lifecycle and cleanup

### Why Use Thread Pools?

#### Performance Benefits
- **Reduced overhead**: Thread creation/destruction is expensive
- **Resource control**: Limit concurrent threads to prevent oversubscription
- **Cache locality**: Thread reuse improves CPU cache efficiency
- **Predictable latency**: No thread creation delays during task execution

#### Safety Benefits (ASIL-B Compliance)
- **Bounded resources**: Fixed number of threads = deterministic memory usage
- **No dynamic thread creation**: Avoids runtime allocation failures
- **Graceful degradation**: Queue overflow policies prevent system collapse
- **Controlled shutdown**: Clean resource release on termination

### Thread Pool Architecture

```
                    ┌─────────────────────────────┐
                    │      ThreadPool             │
                    ├─────────────────────────────┤
                    │  - worker_threads[]         │
                    │  - task_queue               │
                    │  - condition_variable       │
                    │  - shutdown_flag            │
                    └──────────┬──────────────────┘
                               │
                ┌──────────────┼──────────────┐
                │              │              │
         ┌──────▼─────┐ ┌─────▼──────┐ ┌────▼───────┐
         │  Worker 1  │ │  Worker 2  │ │  Worker N  │
         │            │ │            │ │            │
         │ while(!   │ │ while(!   │ │ while(!   │
         │  shutdown)│ │  shutdown)│ │  shutdown)│
         │  {        │ │  {        │ │  {        │
         │   wait()  │ │   wait()  │ │   wait()  │
         │   pop()   │ │   pop()   │ │   pop()   │
         │   exec()  │ │   exec()  │ │   exec()  │
         │  }        │ │  }        │ │  }        │
         └───────────┘ └────────────┘ └────────────┘
                               │
                               │ pull tasks from
                               │
                    ┌──────────▼──────────────────┐
                    │      Task Queue             │
                    │  [Task1][Task2][Task3]...   │
                    └─────────────────────────────┘
                               ▲
                               │ push tasks
                               │
                    ┌──────────┴──────────────────┐
                    │   Client Code (Enqueue)     │
                    └─────────────────────────────┘
```

### Key Components

#### 1. Worker Threads
- Long-lived threads created at pool initialization
- Execute a work loop: wait → fetch task → execute → repeat
- Use condition variables to sleep when no tasks are available
- Check shutdown flag to terminate gracefully

#### 2. Task Queue
- Thread-safe queue (typically `std::deque` with mutex protection)
- FIFO ordering (can be customized to priority queue)
- Bounded or unbounded (safety-critical systems use bounded)
- Supports dynamic memory or custom allocators

#### 3. Synchronization Primitives
- **Mutex**: Protects shared queue access
- **Condition Variable**: Signals workers when tasks arrive
- **Atomic Flags**: Track shutdown state
- **Stop Tokens**: Modern C++20 mechanism for cooperative cancellation

#### 4. Shutdown Mechanism
- **Graceful**: Complete all queued tasks before stopping
- **Immediate**: Stop accepting new tasks, finish in-progress work
- **Forced**: Request cancellation of all work (if tasks support it)

### Design Patterns Applied

#### 1. **Producer-Consumer Pattern**
- Clients (producers) enqueue tasks
- Workers (consumers) dequeue and execute tasks
- Queue acts as buffer between producers and consumers

#### 2. **RAII (Resource Acquisition Is Initialization)**
- Thread pool constructor starts threads
- Destructor ensures clean shutdown
- No leaked threads or resources

#### 3. **Executor Pattern**
- Abstract `Executor` interface with `Enqueue()` method
- ThreadPool is one implementation
- Enables strategy pattern for different execution policies

#### 4. **Dependency Injection**
- Constructor accepts custom memory allocator
- Allows use of pre-allocated memory pools (safety requirement)
- Decouples memory management from thread pool logic

## 🔍 Reference Implementation Analysis

### Thread Pool Interface

```cpp
class ThreadPool : public Executor {
public:
    // Constructor with default heap allocation
    ThreadPool(size_t num_threads, const std::string& name);
    
    // Constructor with custom allocator (ASIL-B safe)
    ThreadPool(size_t num_threads, 
               pmr::memory_resource* allocator,
               const std::string& name);
    
    // Virtual destructor ensures proper cleanup
    ~ThreadPool() noexcept override;
    
    // Core operations
    void Enqueue(unique_ptr<Task> task) override;
    void Shutdown() noexcept override;
    bool ShutdownRequested() const noexcept override;
    size_t MaxConcurrencyLevel() const noexcept override;
    
private:
    void InitializeThreads(size_t count, const std::string& name);
    void Work(size_t thread_id, stop_token token);
    void Execute(unique_ptr<Task> task);
    
    atomic<bool> shutdown_requested_{false};
    InterruptibleConditionalVariable condition_;
    mutex queue_mutex_;
    deque<unique_ptr<Task>> queue_;
    vector<jthread> pool_;
    vector<stop_source> active_;
};
```

### Key Design Decisions

#### 1. **Fixed-Size Pool**
- Number of threads determined at construction
- Prevents dynamic thread creation (ASIL-B requirement)
- Allows resource reservation and accounting

#### 2. **Stop Tokens (C++20)**
```cpp
jthread worker([this, thread_id](stop_token token) {
    Work(thread_id, std::move(token));
});
```
- Modern alternative to manual shutdown flags
- Cooperative cancellation mechanism
- Automatic thread joining via `jthread`

#### 3. **Interruptible Condition Variable**
```cpp
condition_.wait(lock, stop_token, [this]() {
    return !queue_.empty();
});
```
- Responds to both task availability AND shutdown requests
- Prevents deadlocks during shutdown
- Wakes threads even if queue is empty when stopping

#### 4. **Task Queue Draining**
```cpp
while ((!stop_token.stop_requested()) || (!queue_.empty())) {
    // Continue processing even during shutdown if tasks remain
}
```
- Ensures all enqueued tasks complete
- Graceful shutdown semantics
- Prevents task loss

## 💻 Lab Exercises

### Lab 1: Basic Thread Pool (30 minutes)
**File**: `lab_01_basic_pool.cpp`

Implement a simple thread pool with:
- Fixed number of worker threads
- Thread-safe task queue
- Basic enqueue/shutdown operations

**Goals**:
- Understand thread lifecycle
- Practice mutex/condition variable usage
- Implement work loop

### Lab 2: Graceful Shutdown (20 minutes)
**File**: `lab_02_graceful_shutdown.cpp`

Enhance the thread pool with:
- Proper shutdown flag handling
- Task queue draining
- Resource cleanup verification

**Goals**:
- Master shutdown patterns
- Prevent resource leaks
- Handle edge cases

### Lab 3: Stop Token Integration (25 minutes)
**File**: `lab_03_stop_tokens.cpp`

Modernize using C++20 features:
- Replace manual flags with `stop_token`
- Use `jthread` for automatic joining
- Implement interruptible waits

**Goals**:
- Learn modern C++ concurrency features
- Simplify cancellation logic
- Improve code safety

### Lab 4: Custom Memory Allocator (35 minutes)
**File**: `lab_04_custom_allocator.cpp`

Add ASIL-B compliant memory management:
- Accept `pmr::memory_resource` parameter
- Use allocator for task queue
- Implement bounded queue (optional)

**Goals**:
- Understand allocator propagation
- Practice safety-critical patterns
- Avoid heap allocation at runtime

### Lab 5: Thread Naming and Monitoring (15 minutes)
**File**: `lab_05_thread_naming.cpp`

Add observability features:
- Name worker threads
- Track active threads
- Report concurrency level

**Goals**:
- Improve debuggability
- Add runtime introspection
- Practice platform-specific APIs

## 🧪 Testing Strategy

### Unit Tests
- Thread creation and initialization
- Task enqueue and execution order
- Concurrent enqueue operations
- Shutdown with empty queue
- Shutdown with pending tasks
- Memory allocator usage

### Stress Tests
- High task volume (1M+ tasks)
- Concurrent producers (multiple threads enqueuing)
- Rapid shutdown/restart cycles
- Resource exhaustion scenarios

### Safety Tests
- No heap allocation after init (ASIL-B)
- Bounded execution time per task
- Deterministic resource usage
- No deadlocks or race conditions

## 🛠️ Build Instructions

### Using CMake
```bash
cd module_01_thread_pool
mkdir build && cd build
cmake ..
cmake --build .
ctest --output-on-failure
```

### Using Bazel
```bash
cd module_01_thread_pool
bazel test //...
```

### Running Individual Labs
```bash
# Build specific lab
bazel build :lab_01_basic_pool

# Run with tests
bazel test :lab_01_basic_pool_test
```

## 📊 Performance Considerations

### Thread Count Selection
- **CPU-bound tasks**: `num_threads = CPU cores`
- **I/O-bound tasks**: `num_threads = 2-4 × CPU cores`
- **Mixed workload**: Profile and tune empirically

### Queue Size
- **Unbounded**: Risk of memory exhaustion
- **Bounded**: Backpressure on producers
- **ASIL-B**: Must be bounded with pre-allocated buffer

### Context Switching
- Too few threads: Underutilization
- Too many threads: Excessive context switching overhead
- Measure with profiling tools (perf, vtune, instruments)

## 🔒 Safety Considerations (ASIL-B)

### Memory Safety
✅ Fixed allocation at initialization  
✅ Custom allocator support  
✅ Bounded task queue  
✅ No `new`/`delete` after startup  

### Timing Safety
✅ Deterministic thread count  
✅ Bounded queue prevents unbounded growth  
✅ Task execution timeout (application-level)  

### Concurrency Safety
✅ Data race prevention (mutex protection)  
✅ Deadlock prevention (proper lock ordering)  
✅ Exception safety (noexcept where required)  

## 🐛 Common Pitfalls

### 1. **Forgetting to Notify Condition Variable**
```cpp
// ❌ WRONG
queue_.push_back(task);
// Workers never wake up!

// ✅ CORRECT
queue_.push_back(task);
condition_.notify_one();
```

### 2. **Deadlock During Shutdown**
```cpp
// ❌ WRONG
void Shutdown() {
    lock_guard<mutex> lock(mutex_);
    shutdown_ = true;
    condition_.notify_all(); // Deadlock if workers hold lock
}

// ✅ CORRECT
void Shutdown() {
    {
        lock_guard<mutex> lock(mutex_);
        shutdown_ = true;
    } // Release lock before notify
    condition_.notify_all();
}
```

### 3. **Not Draining Queue on Shutdown**
```cpp
// ❌ WRONG
while (!stop_token.stop_requested()) {
    wait_for_task();
    execute_task();
}
// Loses tasks still in queue!

// ✅ CORRECT
while (!stop_token.stop_requested() || !queue_.empty()) {
    wait_for_task();
    execute_task();
}
```

### 4. **Spurious Wakeups**
```cpp
// ❌ WRONG
condition_.wait(lock);
auto task = queue_.front(); // Queue might be empty!

// ✅ CORRECT
condition_.wait(lock, [] { return !queue_.empty(); });
auto task = queue_.front();
```

## 📚 Further Reading

- **C++ Concurrency in Action** by Anthony Williams (Chapters 8-9)
- **Effective Modern C++** by Scott Meyers (Item 37: Make std::threads unjoinable on all paths)
- **ISO 26262** ASIL-B requirements for thread pools
- **C++20 Standard**: Section on `jthread` and `stop_token`

## ✅ Module Checklist

Before moving to Module 2, ensure you can:

- [ ] Explain why thread pools improve performance
- [ ] Implement a basic thread pool from scratch
- [ ] Use condition variables for thread synchronization
- [ ] Implement graceful shutdown with queue draining
- [ ] Integrate C++20 stop tokens
- [ ] Use custom allocators for safety-critical code
- [ ] Debug threading issues with ThreadSanitizer
- [ ] Name threads for better debuggability

## 🚀 Next Steps

Continue to **Module 2: Task-Based Concurrency Patterns** to learn how to build flexible task abstractions that work with your thread pool!

---

**Estimated Time**: 3-4 hours  
**Difficulty**: Intermediate  
**Prerequisites**: C++17, basic threading knowledge
