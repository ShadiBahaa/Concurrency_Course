# Module 4: Synchronization Primitives

## 🎯 Learning Objectives

By the end of this module, you will:
- Master condition variables and spurious wakeups
- Implement interruptible wait operations
- Build custom notification mechanisms
- Understand deadlock prevention techniques
- Create timeout-based synchronization
- Apply wait predicates correctly
- Handle thread cancellation gracefully

## 📚 Theory

### Synchronization Primitives Overview

**Synchronization primitives** are low-level building blocks for coordinating threads:

| Primitive | Purpose | Key Operations |
|-----------|---------|----------------|
| **Mutex** | Mutual exclusion | lock(), unlock() |
| **Condition Variable** | Wait for condition | wait(), notify() |
| **Semaphore** | Resource counting | acquire(), release() |
| **Barrier** | Synchronize N threads | arrive_and_wait() |
| **Latch** | One-time countdown | count_down(), wait() |

### Condition Variables

#### Basic Pattern
```cpp
std::mutex mutex;
std::condition_variable cv;
bool ready = false;

// Producer thread
{
    std::lock_guard lock(mutex);
    ready = true;
}
cv.notify_one();

// Consumer thread
std::unique_lock lock(mutex);
cv.wait(lock, []{ return ready; });
// ready is now true
```

#### Why Predicates Matter
```cpp
// ❌ WRONG - susceptible to spurious wakeups
cv.wait(lock);
if (ready) { /* use data */ }

// ✅ CORRECT - predicate protects against spurious wakeups
cv.wait(lock, []{ return ready; });
// Equivalent to:
// while (!ready) { cv.wait(lock); }
```

### Interruptible Condition Variables

Standard condition variables can't be interrupted. Our implementation adds cancellation:

```cpp
class InterruptibleConditionalVariable {
    std::condition_variable cv_;
    
public:
    template<typename Predicate>
    bool wait(std::unique_lock<std::mutex>& lock,
              const stop_token& token,
              Predicate pred) {
        while (!pred()) {
            if (token.stop_requested()) {
                return false; // Interrupted
            }
            cv_.wait_for(lock, std::chrono::milliseconds(100));
        }
        return true; // Predicate satisfied
    }
};
```

### Notification Pattern

A **notification** is a one-time synchronization primitive:

```cpp
class Notification {
    std::mutex mutex_;
    std::condition_variable cv_;
    bool notified_{false};
    
public:
    void Notify() {
        {
            std::lock_guard lock(mutex_);
            notified_ = true;
        }
        cv_.notify_all();
    }
    
    void Wait() {
        std::unique_lock lock(mutex_);
        cv_.wait(lock, [this]{ return notified_; });
    }
    
    bool WaitFor(std::chrono::duration timeout) {
        std::unique_lock lock(mutex_);
        return cv_.wait_for(lock, timeout, [this]{ return notified_; });
    }
};
```

**Use Cases**:
- One-time events (initialization complete, shutdown requested)
- Simple futures without values
- Barrier-like synchronization for two threads

## 💻 Lab Exercises

### Lab 1: Condition Variable Basics (25 minutes)
**File**: `lab_01_condition_variable.cpp`

Implement:
- Producer-consumer with condition variable
- Proper predicate usage
- Spurious wakeup handling

### Lab 2: Interruptible Wait (30 minutes)
**File**: `lab_02_interruptible_wait.cpp`

Build:
- Wait with stop token support
- Periodic check for cancellation
- Timeout with interruption

### Lab 3: Notification (20 minutes)
**File**: `lab_03_notification.cpp`

Create:
- One-time notification primitive
- Wait with timeout
- Multiple waiters support

### Lab 4: Deadlock Prevention (30 minutes)
**File**: `lab_04_deadlock_prevention.cpp`

Implement:
- std::scoped_lock for multiple mutexes
- Lock ordering strategies
- Deadlock detection

### Lab 5: Wait Predicates (25 minutes)
**File**: `lab_05_wait_predicates.cpp`

Practice:
- Complex predicate conditions
- Spurious wakeup scenarios
- Predicate performance

## ✅ Module Checklist

- [ ] Understand condition variable semantics
- [ ] Handle spurious wakeups correctly
- [ ] Implement interruptible waits
- [ ] Build notification primitives
- [ ] Prevent deadlocks
- [ ] Use wait predicates properly

## 🚀 Next Steps

Continue to **Module 5: Producer-Consumer Patterns**!

---

**Estimated Time**: 3-4 hours  
**Difficulty**: Intermediate  
**Prerequisites**: Module 3, mutex basics
