# Module 6: Real-Time Systems Safety (ASIL-B)

## 🎯 Learning Objectives

By the end of this module, you will:
- Understand ASIL-B safety requirements for concurrency
- Implement destruction guards for safe cleanup
- Build thread load tracking mechanisms
- Apply deterministic resource allocation
- Master bounded execution patterns
- Create safety-critical thread pools
- Handle resource exhaustion gracefully

## 📚 Theory

### What is ASIL-B?

**ASIL** (Automotive Safety Integrity Level) is defined in ISO 26262 for automotive systems:

- **ASIL-A**: Lowest safety requirements
- **ASIL-B**: Medium safety requirements ⭐ (This course)
- **ASIL-C**: High safety requirements
- **ASIL-D**: Highest safety requirements

### Key ASIL-B Requirements for Concurrency

#### 1. **Bounded Resource Usage**
```cpp
// ❌ NOT ASIL-B compliant
ThreadPool pool; // Unbounded task queue
pool.Enqueue(task); // May allocate unbounded memory

// ✅ ASIL-B compliant
ThreadPool pool(4, bounded_allocator, "worker");
if (pool.TryEnqueue(task)) {
    // Task accepted
} else {
    // Queue full - handle gracefully
}
```

#### 2. **No Dynamic Allocation After Init**
```cpp
// ❌ NOT compliant
void ProcessData() {
    auto data = new Data(); // Runtime allocation
    thread_pool.Enqueue([data]() { 
        ProcessData(data); 
    });
}

// ✅ ASIL-B compliant
class DataProcessor {
    pmr::monotonic_buffer_resource buffer_;
    pmr::vector<Data> pre_allocated_pool_;
    
public:
    DataProcessor() 
        : buffer_(1024 * 1024) // 1MB pre-allocated
        , pre_allocated_pool_(&buffer_) {
        pre_allocated_pool_.reserve(100); // Pre-allocate
    }
    
    void ProcessData() {
        if (pre_allocated_pool_.size() < pre_allocated_pool_.capacity()) {
            pre_allocated_pool_.emplace_back();
            // Use pre-allocated memory
        }
    }
};
```

#### 3. **Deterministic Timing**
```cpp
// Bounded execution time
void Task::Execute(const stop_token& token) {
    auto start = steady_clock::now();
    
    while (!token.stop_requested()) {
        DoWork();
        
        // Enforce maximum execution time
        if (steady_clock::now() - start > max_duration) {
            LogError("Task exceeded time budget");
            return;
        }
    }
}
```

#### 4. **Graceful Degradation**
```cpp
// Handle resource exhaustion
bool ThreadPool::TryEnqueue(unique_ptr<Task> task) {
    lock_guard lock(mutex_);
    
    if (queue_.size() >= max_queue_size_) {
        // Queue full - reject task
        LogWarning("Task queue full");
        return false;
    }
    
    queue_.push_back(std::move(task));
    cv_.notify_one();
    return true;
}
```

### Destruction Guard Pattern

**Problem**: How to safely destroy objects that may be accessed by background threads?

```cpp
class DestructionGuard {
    std::atomic<int> ref_count_{0};
    
public:
    // Acquire reference before accessing protected object
    bool TryAcquire() {
        int count = ref_count_.load();
        while (count >= 0) {
            if (ref_count_.compare_exchange_weak(count, count + 1)) {
                return true;
            }
        }
        return false; // Object being destroyed
    }
    
    // Release reference after done
    void Release() {
        ref_count_--;
    }
    
    // Begin destruction - reject new acquires
    void BeginDestruction() {
        ref_count_ = -1;
    }
    
    // Wait for all references to be released
    void WaitForReferences() {
        while (ref_count_ != -1) {
            std::this_thread::yield();
        }
    }
};
```

**Usage**:
```cpp
class SafeObject {
    DestructionGuard guard_;
    Data data_;
    
public:
    ~SafeObject() {
        guard_.BeginDestruction();
        guard_.WaitForReferences();
        // Now safe to destroy data_
    }
    
    bool ProcessData() {
        if (!guard_.TryAcquire()) {
            return false; // Object being destroyed
        }
        
        // Safe to access data_
        UseData(data_);
        
        guard_.Release();
        return true;
    }
};
```

### Thread Load Tracking

Monitor resource usage for safety analysis:

```cpp
class ThreadLoadTracker {
    struct ThreadMetrics {
        uint64_t tasks_executed{0};
        duration total_cpu_time{0};
        duration peak_task_time{0};
        uint32_t queue_overflows{0};
    };
    
    std::map<thread::id, ThreadMetrics> metrics_;
    std::mutex mutex_;
    
public:
    void RecordTaskStart(thread::id id) {
        lock_guard lock(mutex_);
        // Record start time
    }
    
    void RecordTaskEnd(thread::id id, duration elapsed) {
        lock_guard lock(mutex_);
        auto& m = metrics_[id];
        m.tasks_executed++;
        m.total_cpu_time += elapsed;
        m.peak_task_time = std::max(m.peak_task_time, elapsed);
    }
    
    void RecordQueueOverflow(thread::id id) {
        lock_guard lock(mutex_);
        metrics_[id].queue_overflows++;
    }
    
    ThreadMetrics GetMetrics(thread::id id) const {
        lock_guard lock(mutex_);
        return metrics_.at(id);
    }
};
```

### Custom Memory Allocators

```cpp
class BoundedAllocator : public pmr::memory_resource {
    void* buffer_;
    size_t size_;
    size_t used_{0};
    
public:
    BoundedAllocator(void* buf, size_t sz) 
        : buffer_(buf), size_(sz) {}
    
protected:
    void* do_allocate(size_t bytes, size_t align) override {
        if (used_ + bytes > size_) {
            throw std::bad_alloc(); // Out of pre-allocated memory
        }
        
        void* ptr = static_cast<char*>(buffer_) + used_;
        used_ += bytes;
        return ptr;
    }
    
    void do_deallocate(void* ptr, size_t bytes, size_t align) override {
        // Monotonic allocator - no deallocation
    }
    
    bool do_is_equal(const memory_resource& other) const noexcept override {
        return this == &other;
    }
};
```

## 💻 Lab Exercises

### Lab 1: Destruction Guard (30 minutes)
**File**: `lab_01_destruction_guard.cpp`

Implement safe object destruction with reference counting.

### Lab 2: Bounded Thread Pool (40 minutes)
**File**: `lab_02_bounded_threadpool.cpp`

Create ASIL-B compliant thread pool with:
- Fixed capacity task queue
- Custom allocator support
- TryEnqueue (non-blocking)

### Lab 3: Thread Load Tracking (35 minutes)
**File**: `lab_03_load_tracking.cpp`

Build metrics collection for:
- Task execution counts
- CPU time tracking
- Peak latency monitoring

### Lab 4: Deterministic Execution (30 minutes)
**File**: `lab_04_deterministic_exec.cpp`

Enforce timing constraints:
- Maximum task duration
- Timeout handling
- Bounded loops

### Lab 5: Safety Analysis (25 minutes)
**File**: `lab_05_safety_analysis.cpp`

Implement:
- Resource usage reporting
- Failure mode detection
- Safety assertions

## 🔒 ASIL-B Compliance Checklist

- [ ] Fixed memory allocation at initialization
- [ ] No heap allocation after startup
- [ ] Bounded task queue with rejection policy
- [ ] Deterministic execution times
- [ ] Graceful degradation on resource exhaustion
- [ ] Thread-safe destruction with guards
- [ ] Resource monitoring and tracking
- [ ] No unbounded loops or recursion
- [ ] Exception safety (noexcept where required)
- [ ] Documented safety constraints

## 📊 Safety Patterns Summary

| Pattern | Purpose | Implementation |
|---------|---------|----------------|
| **Destruction Guard** | Safe cleanup | Reference counting + atomic flags |
| **Bounded Resources** | Prevent exhaustion | Pre-allocation + capacity limits |
| **Deterministic Timing** | Real-time guarantees | Timeouts + bounded loops |
| **Graceful Degradation** | Handle failures | Error codes + fallback logic |
| **Load Tracking** | Monitor health | Metrics collection + thresholds |

## ✅ Module Checklist

- [ ] Understand ASIL-B requirements
- [ ] Implement destruction guards
- [ ] Build bounded thread pool
- [ ] Add load tracking
- [ ] Enforce timing constraints
- [ ] Handle resource exhaustion
- [ ] Document safety properties

## 🎓 Course Complete!

Congratulations! You've mastered production-ready concurrency patterns for safety-critical systems!

---

**Estimated Time**: 4-5 hours  
**Difficulty**: Advanced  
**Prerequisites**: All previous modules
