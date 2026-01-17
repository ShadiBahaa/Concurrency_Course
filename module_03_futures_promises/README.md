# Module 3: Futures and Promises

## 🎯 Learning Objectives

By the end of this module, you will:
- Understand the Future/Promise pattern for async programming
- Implement shared state between producers and consumers
- Build interruptible futures with cancellation support
- Master blocking and non-blocking result retrieval
- Handle exception propagation across thread boundaries
- Apply move semantics for unique futures vs shared futures
- Create type-safe async result handling

## 📚 Theory

### What are Futures and Promises?

The **Future/Promise pattern** is a synchronization mechanism that allows asynchronous operations to return results:

- **Promise**: The producer's side - sets the value or error
- **Future**: The consumer's side - retrieves the value or error
- **Shared State**: Storage connecting promise and future

```
Thread 1 (Producer)              Shared State              Thread 2 (Consumer)
┌──────────────┐                ┌────────────┐             ┌──────────────┐
│   Promise    │───writes to───▶│   Value    │◀──reads────│    Future    │
│              │                │   Error    │             │              │
│ SetValue()   │                │   Ready    │             │   Get()      │
│ SetError()   │                │   Mutex    │             │   Wait()     │
└──────────────┘                └────────────┘             └──────────────┘
```

### Why Futures and Promises?

#### Traditional Callback Approach ❌
```cpp
void ComputeAsync(std::function<void(int)> callback) {
    std::thread([callback]() {
        int result = ExpensiveComputation();
        callback(result);
    }).detach();
}

// Usage - callback hell
ComputeAsync([](int result1) {
    ComputeAsync([result1](int result2) {
        ComputeAsync([result1, result2](int result3) {
            // Finally use all results
            UseResults(result1, result2, result3);
        });
    });
});
```

**Problems**:
- Callback hell (nested callbacks)
- Error handling is complex
- Difficult to compose operations
- Lifetime management issues

#### Future/Promise Approach ✅
```cpp
std::future<int> ComputeAsync() {
    std::promise<int> promise;
    auto future = promise.get_future();
    
    std::thread([p = std::move(promise)]() mutable {
        int result = ExpensiveComputation();
        p.set_value(result);
    }).detach();
    
    return future;
}

// Usage - clean and composable
auto future1 = ComputeAsync();
auto future2 = ComputeAsync();
auto future3 = ComputeAsync();

int result1 = future1.get();
int result2 = future2.get();
int result3 = future3.get();

UseResults(result1, result2, result3);
```

**Benefits**:
- Linear, readable code
- Built-in exception propagation
- Easy composition
- Value semantics

### Core Components

#### 1. Shared State

The shared state stores:
- **Value or Exception**: The result of the async operation
- **Ready Flag**: Whether the value has been set
- **Mutex**: Protects concurrent access
- **Condition Variable**: Signals readiness
- **Reference Count**: Manages lifetime (for shared futures)

```cpp
template<typename T>
class InterruptibleState {
    std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<bool> ready_{false};
    std::optional<T> value_;
    std::exception_ptr exception_;
    amp::stop_source stop_source_;
    
public:
    void SetValue(T value);
    void SetException(std::exception_ptr ex);
    T Get(const amp::stop_token& token);
    bool IsReady() const;
    void Wait(const amp::stop_token& token);
};
```

#### 2. Promise

The promise is the write-side of the shared state:

```cpp
template<typename T>
class InterruptiblePromise {
    std::shared_ptr<InterruptibleState<T>> state_;
    
public:
    InterruptiblePromise();
    
    // Set the value (makes future ready)
    void SetValue(const T& value);
    void SetValue(T&& value);
    
    // Set an error (makes future ready)
    void SetException(std::exception_ptr ex);
    
    // Get associated future (only once!)
    InterruptibleFuture<T> GetFuture();
};
```

**Key Properties**:
- Move-only (unique ownership)
- Can only set value/exception once
- Can only create one future per promise
- Abandoned promise sets `broken_promise` exception

#### 3. Future

The future is the read-side of the shared state:

```cpp
template<typename T>
class InterruptibleFuture {
    std::shared_ptr<InterruptibleState<T>> state_;
    
public:
    // Block until ready, then return value
    T Get();
    T Get(const amp::stop_token& token); // Interruptible
    
    // Block until ready
    void Wait();
    void Wait(const amp::stop_token& token); // Interruptible
    
    // Check if ready without blocking
    bool IsReady() const;
    
    // Check if future has shared state
    bool Valid() const;
    
    // Convert to shared future (can have multiple readers)
    InterruptibleSharedFuture<T> Share();
};
```

**Key Properties**:
- Move-only (unique ownership)
- `Get()` can only be called once (moves value out)
- After `Get()`, future becomes invalid
- Can be made interruptible with stop tokens

#### 4. Shared Future

Allows multiple consumers to access the same result:

```cpp
template<typename T>
class InterruptibleSharedFuture {
    std::shared_ptr<InterruptibleState<T>> state_;
    
public:
    // Copy-constructible (unlike Future)
    InterruptibleSharedFuture(const InterruptibleSharedFuture&);
    
    // Returns copy of value (not move)
    T Get() const;
    T Get(const amp::stop_token& token) const;
    
    void Wait() const;
    bool IsReady() const;
    bool Valid() const;
};
```

### Interruptible Futures

Standard `std::future` doesn't support cancellation. Our `InterruptibleFuture` adds:

#### Cancellation via Stop Tokens
```cpp
InterruptiblePromise<int> promise;
auto future = promise.GetFuture();

// Start computation in background
std::jthread worker([p = std::move(promise)](std::stop_token token) mutable {
    for (int i = 0; i < 1000000; ++i) {
        if (token.stop_requested()) {
            p.SetException(std::make_exception_ptr(
                std::runtime_error("Cancelled")));
            return;
        }
        // Do work...
    }
    p.SetValue(42);
});

// Cancel if we don't want to wait
worker.request_stop();

try {
    auto result = future.Get(); // May throw "Cancelled"
} catch (const std::runtime_error& e) {
    // Handle cancellation
}
```

#### Interruptible Wait
```cpp
InterruptibleFuture<int> future = GetLongRunningTask();
std::stop_source stop_source;

// Start a timeout
std::thread timeout([&stop_source]() {
    std::this_thread::sleep_for(std::chrono::seconds(5));
    stop_source.request_stop(); // Cancel wait after 5 seconds
});

try {
    // Wait can be interrupted
    auto result = future.Get(stop_source.get_token());
} catch (const OperationInterrupted& e) {
    std::cout << "Timed out waiting for result\n";
}

timeout.join();
```

### Exception Propagation

Exceptions thrown in async operations are captured and rethrown in the consumer:

```cpp
// Producer throws
InterruptiblePromise<int> promise;
auto future = promise.GetFuture();

std::thread([p = std::move(promise)]() mutable {
    try {
        if (error_condition) {
            throw std::runtime_error("Computation failed!");
        }
        p.SetValue(42);
    } catch (...) {
        p.SetException(std::current_exception());
    }
}).detach();

// Consumer receives exception
try {
    int result = future.Get();
} catch (const std::runtime_error& e) {
    std::cerr << "Error: " << e.what() << '\n';
}
```

### Move Semantics

#### Unique Future (Move-Only)
```cpp
InterruptibleFuture<int> future1 = GetTask();

// Move is allowed
InterruptibleFuture<int> future2 = std::move(future1);
// future1 is now invalid

// Copy is NOT allowed (won't compile)
// InterruptibleFuture<int> future3 = future2; // Error!

int result = future2.Get(); // Moves value out
// future2 is now invalid
```

#### Shared Future (Copyable)
```cpp
InterruptibleFuture<int> future = GetTask();
InterruptibleSharedFuture<int> shared = future.Share();

// Copy is allowed
InterruptibleSharedFuture<int> shared2 = shared;
InterruptibleSharedFuture<int> shared3 = shared;

// All copies can Get() independently
int result1 = shared.Get();  // Returns copy
int result2 = shared2.Get(); // Returns copy
int result3 = shared3.Get(); // Returns copy
```

## 🔍 Reference Implementation Analysis

### State Lifecycle

```
┌─────────────┐
│   Created   │  Promise & Future created
└──────┬──────┘
       │
       │ promise.SetValue()/SetException()
       │
┌──────▼──────┐
│    Ready    │  Value is available
└──────┬──────┘
       │
       │ future.Get()
       │
┌──────▼──────┐
│  Retrieved  │  Value moved out (for unique future)
└──────┬──────┘
       │
       │ future destroyed
       │
┌──────▼──────┐
│  Destroyed  │  Shared state released
└─────────────┘
```

### Thread-Safe State Management

```cpp
template<typename T>
class InterruptibleState {
    std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<bool> ready_{false};
    std::optional<T> value_;
    std::exception_ptr exception_;
    
public:
    void SetValue(T value) {
        std::lock_guard lock(mutex_);
        if (ready_) {
            throw std::future_error(std::future_errc::promise_already_satisfied);
        }
        value_ = std::move(value);
        ready_ = true;
        cv_.notify_all(); // Wake all waiting futures
    }
    
    T Get(const std::stop_token& token) {
        std::unique_lock lock(mutex_);
        
        // Wait with interruption support
        while (!ready_) {
            if (token.stop_requested()) {
                throw OperationInterrupted();
            }
            cv_.wait_for(lock, std::chrono::milliseconds(100));
        }
        
        // Rethrow if exception was set
        if (exception_) {
            std::rethrow_exception(exception_);
        }
        
        // Move value out (for unique future)
        return std::move(*value_);
    }
};
```

### Void Specialization

Futures for `void` tasks require special handling:

```cpp
template<>
class InterruptiblePromise<void> {
public:
    void SetValue() {  // No argument!
        state_->SetValue();
    }
};

template<>
class InterruptibleFuture<void> {
public:
    void Get() {  // Returns void!
        state_->Get();
    }
};
```

## 💻 Lab Exercises

### Lab 1: Basic Promise/Future (35 minutes)
**File**: `lab_01_basic_future.cpp`

Implement:
- SharedState with value storage
- Promise with SetValue()
- Future with Get() and Wait()

**Goals**:
- Understand shared state pattern
- Practice condition variable usage
- Handle promise destruction

### Lab 2: Exception Propagation (25 minutes)
**File**: `lab_02_exception_handling.cpp`

Add:
- SetException() to promise
- Exception storage in shared state
- Rethrow in Future::Get()

**Goals**:
- Store exception_ptr
- Propagate across threads
- Test error paths

### Lab 3: Interruptible Wait (30 minutes)
**File**: `lab_03_interruptible_wait.cpp`

Implement:
- Stop token parameter
- Periodic wake for stop check
- OperationInterrupted exception

**Goals**:
- Support cancellation
- Avoid deadlocks
- Handle timeouts

### Lab 4: Shared Future (35 minutes)
**File**: `lab_04_shared_future.cpp`

Create:
- Reference-counted state
- Copyable shared future
- Value copying (not moving)

**Goals**:
- Understand copy vs move semantics
- Implement reference counting
- Support multiple readers

### Lab 5: Void Specialization (20 minutes)
**File**: `lab_05_void_future.cpp`

Specialize for void:
- Promise<void>::SetValue()
- Future<void>::Get()
- State without value storage

**Goals**:
- Template specialization
- Handle void return type
- Maintain consistency

## 🧪 Testing Strategy

### Unit Tests
- Promise → Future value transfer
- Exception propagation
- Multiple Get() calls (should fail for unique future)
- Invalid future operations
- Stop token cancellation
- Shared future copying
- Void future operations

### Concurrency Tests
- Concurrent SetValue() calls
- Multiple threads waiting on same future
- Race conditions in state access
- Deadlock scenarios

### Edge Cases
- Promise destroyed before setting value
- Future destroyed before Get()
- SetValue() called multiple times
- Get() on invalid future

## 🔒 Safety Considerations

### Memory Safety
✅ Shared state with shared_ptr  
✅ Proper mutex protection  
✅ Exception-safe promise/future destruction  
✅ No use-after-free  

### Concurrency Safety
✅ Data race freedom via mutex  
✅ No deadlocks (careful lock ordering)  
✅ Spurious wakeup handling  
✅ Stop token thread-safety  

## 🐛 Common Pitfalls

### 1. **Forgetting to Set Promise**
```cpp
// ❌ WRONG
void BadAsync() {
    Promise<int> promise;
    auto future = promise.GetFuture();
    
    std::thread([p = std::move(promise)]() {
        // Oops, forgot to set value!
    }).detach();
    
    return future; // Will throw broken_promise
}
```

### 2. **Multiple Get() Calls**
```cpp
// ❌ WRONG
auto future = GetTask();
int val1 = future.Get(); // OK
int val2 = future.Get(); // Error: future is invalid!

// ✅ CORRECT - use shared future
auto future = GetTask();
auto shared = future.Share();
int val1 = shared.Get(); // OK
int val2 = shared.Get(); // OK (returns copy)
```

### 3. **Dangling Reference**
```cpp
// ❌ WRONG
Future<int&> GetReference() {
    int local = 42;
    Promise<int&> promise;
    promise.SetValue(local); // Stores reference
    return promise.GetFuture();
} // local destroyed - dangling reference!

// ✅ CORRECT - return by value or use heap
Future<int> GetValue() {
    int local = 42;
    Promise<int> promise;
    promise.SetValue(local); // Copies value
    return promise.GetFuture();
}
```

## 📊 Performance Considerations

### Shared State Overhead
- Heap allocation for shared state
- Mutex contention on Get()
- Reference counting for shared futures

### Optimization Strategies
- Use custom allocators for state
- Consider lock-free implementations for simple types
- Minimize time holding locks
- Avoid unnecessary copies in shared futures

## 📚 Further Reading

- **C++11 Standard**: Section 30.6 (std::future)
- **Boost.Fiber**: Future extensions
- **Folly Futures**: Facebook's future library
- **C++ Concurrency in Action**: Chapter 4

## ✅ Module Checklist

Before moving to Module 4, ensure you can:

- [ ] Explain the Future/Promise pattern
- [ ] Implement shared state with synchronization
- [ ] Propagate exceptions across threads
- [ ] Create interruptible futures
- [ ] Understand move vs copy semantics
- [ ] Implement void specialization
- [ ] Handle broken promise scenarios
- [ ] Use shared futures for multiple readers

## 🚀 Next Steps

Continue to **Module 4: Synchronization Primitives** to learn advanced thread coordination!

---

**Estimated Time**: 4-5 hours  
**Difficulty**: Intermediate to Advanced  
**Prerequisites**: Module 2, understanding of std::future
