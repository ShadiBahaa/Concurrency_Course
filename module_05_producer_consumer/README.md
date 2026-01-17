# Module 5: Producer-Consumer Patterns

## 🎯 Learning Objectives

By the end of this module, you will:
- Implement thread-safe queue data structures
- Master the producer-consumer pattern
- Build bounded and unbounded queues
- Understand blocking vs non-blocking operations
- Apply backpressure mechanisms
- Optimize for high-throughput scenarios
- Handle shutdown and cleanup gracefully

## 📚 Theory

### The Producer-Consumer Problem

The **producer-consumer problem** is a classic concurrency challenge:

- **Producers**: Generate data and add to queue
- **Consumers**: Remove data from queue and process
- **Queue**: Shared buffer between producers and consumers

```
Producers                  Queue                    Consumers
┌─────────┐              ┌─────┐                  ┌─────────┐
│ Thread 1│─── Push ───▶│ [A] │◀─── Pop ────────│ Thread 4│
└─────────┘              │ [B] │                  └─────────┘
┌─────────┐              │ [C] │                  ┌─────────┐
│ Thread 2│─── Push ───▶│ [D] │◀─── Pop ────────│ Thread 5│
└─────────┘              └─────┘                  └─────────┘
┌─────────┐                 ▲                     ┌─────────┐
│ Thread 3│─── Push ────────┘                     │ Thread 6│
└─────────┘                                       └─────────┘
```

### Synchronized Queue Interface

```cpp
template<typename T>
class SynchronizedQueue {
public:
    // Blocking operations
    void Push(T item);           // Blocks if full (bounded)
    T Pop();                     // Blocks if empty
    
    // Non-blocking operations
    bool TryPush(T item);        // Returns false if full
    bool TryPop(T& item);        // Returns false if empty
    
    // Timed operations
    bool TryPushFor(T item, duration timeout);
    bool TryPopFor(T& item, duration timeout);
    
    // Query operations
    size_t Size() const;
    bool Empty() const;
    bool Full() const;          // Only for bounded queues
    
    // Lifecycle
    void Shutdown();            // Stop accepting items
    bool IsShutdown() const;
};
```

### Bounded vs Unbounded Queues

#### Unbounded Queue
```cpp
template<typename T>
class UnboundedQueue {
    std::deque<T> queue_;
    std::mutex mutex_;
    std::condition_variable cv_;
    
public:
    void Push(T item) {
        {
            std::lock_guard lock(mutex_);
            queue_.push_back(std::move(item));
        }
        cv_.notify_one();
    }
    
    T Pop() {
        std::unique_lock lock(mutex_);
        cv_.wait(lock, [this]{ return !queue_.empty(); });
        T item = std::move(queue_.front());
        queue_.pop_front();
        return item;
    }
};
```

**Pros**: Simple, never blocks producers  
**Cons**: Unbounded memory usage, not ASIL-B compliant

#### Bounded Queue
```cpp
template<typename T>
class BoundedQueue {
    std::deque<T> queue_;
    size_t capacity_;
    std::mutex mutex_;
    std::condition_variable not_full_;
    std::condition_variable not_empty_;
    
public:
    void Push(T item) {
        std::unique_lock lock(mutex_);
        not_full_.wait(lock, [this]{ return queue_.size() < capacity_; });
        queue_.push_back(std::move(item));
        not_empty_.notify_one();
    }
    
    T Pop() {
        std::unique_lock lock(mutex_);
        not_empty_.wait(lock, [this]{ return !queue_.empty(); });
        T item = std::move(queue_.front());
        queue_.pop_front();
        not_full_.notify_one();
        return item;
    }
};
```

**Pros**: Bounded memory, backpressure on producers  
**Cons**: Producers may block

### Shutdown Semantics

```cpp
class SynchronizedQueue {
    std::atomic<bool> shutdown_{false};
    
public:
    void Shutdown() {
        {
            std::lock_guard lock(mutex_);
            shutdown_ = true;
        }
        cv_not_empty_.notify_all();
        cv_not_full_.notify_all();
    }
    
    bool TryPop(T& item) {
        std::unique_lock lock(mutex_);
        cv_not_empty_.wait(lock, [this]{ 
            return !queue_.empty() || shutdown_; 
        });
        
        if (shutdown_ && queue_.empty()) {
            return false; // Queue is drained
        }
        
        item = std::move(queue_.front());
        queue_.pop_front();
        return true;
    }
};
```

## 💻 Lab Exercises

### Lab 1: Unbounded Queue (30 minutes)
**File**: `lab_01_unbounded_queue.cpp`

Implement thread-safe unbounded queue with:
- Push/Pop operations
- Condition variable synchronization
- Thread-safe size query

### Lab 2: Bounded Queue (35 minutes)
**File**: `lab_02_bounded_queue.cpp`

Add capacity limits:
- Maximum size enforcement
- Producer backpressure
- Two condition variables

### Lab 3: Timed Operations (25 minutes)
**File**: `lab_03_timed_operations.cpp`

Implement:
- TryPushFor with timeout
- TryPopFor with timeout
- Non-blocking TryPush/TryPop

### Lab 4: Graceful Shutdown (30 minutes)
**File**: `lab_04_shutdown.cpp`

Handle termination:
- Reject new items after shutdown
- Drain existing items
- Wake all blocked threads

### Lab 5: Performance Optimization (30 minutes)
**File**: `lab_05_performance.cpp`

Optimize for throughput:
- Batch operations
- Reduce lock contention
- Benchmark results

## ✅ Module Checklist

- [ ] Implement unbounded queue
- [ ] Add capacity bounds
- [ ] Support timed operations
- [ ] Handle graceful shutdown
- [ ] Optimize performance

## 🚀 Next Steps

Continue to **Module 6: Real-Time Systems Safety**!

---

**Estimated Time**: 4-5 hours  
**Difficulty**: Intermediate  
**Prerequisites**: Module 4
