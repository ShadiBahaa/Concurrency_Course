/**
 * Lab 2: Executor Pattern
 * 
 * Learning Objectives:
 * - Understand the strategy pattern for execution policies
 * - Implement Executor abstract interface
 * - Create ImmediateExecutor (synchronous) implementation
 * - Build Submit() template method
 * - Apply dependency injection for testability
 * 
 * Tasks:
 * 1. Complete the Executor abstract interface
 * 2. Implement ImmediateExecutor (runs tasks in-place)
 * 3. Create Submit() that returns a future
 * 4. Test with different execution policies
 * 
 * Time: ~30 minutes
 */

#include <functional>
#include <iostream>
#include <memory>
#include <future>
#include <cassert>

// Forward declarations
class Task;

// ============================================================================
// Executor Interface (Strategy Pattern)
// ============================================================================

/**
 * Executor: Abstract interface for task execution policies
 * 
 * Different implementations can provide different execution strategies:
 * - ImmediateExecutor: Run in caller's thread (testing)
 * - ThreadPoolExecutor: Run in worker threads (production)
 * - QueuedExecutor: Queue for later batch execution
 */
class Executor {
public:
    virtual ~Executor() = default;
    
    /**
     * Enqueue a task for execution
     * TODO: Make this pure virtual
     */
    virtual void Enqueue(std::unique_ptr<Task> task) = 0;
    
    /**
     * Submit a callable and return a future
     * This is the high-level interface that most users will call
     * 
     * TODO: Implement this template method to:
     * 1. Wrap callable in a task
     * 2. Create a promise/future pair
     * 3. Enqueue the task
     * 4. Return the future
     */
    template<typename Callable>
    auto Submit(Callable&& callable) -> std::future<typename std::invoke_result_t<Callable>> {
        using ReturnType = typename std::invoke_result_t<Callable>;
        
        // Create promise/future pair
        auto promise = std::make_shared<std::promise<ReturnType>>();
        std::future<ReturnType> future = promise->get_future();
        
        // Wrap callable with promise
        auto wrapped_callable = [promise, callable = std::forward<Callable>(callable)]() mutable {
            try {
                if constexpr (std::is_void_v<ReturnType>) {
                    callable();
                    promise->set_value();
                } else {
                    promise->set_value(callable());
                }
            } catch (...) {
                promise->set_exception(std::current_exception());
            }
        };
        
        // Create task and enqueue
        Enqueue(std::make_unique<LambdaTask>(std::move(wrapped_callable)));
        
        return future;
    }
    
    /**
     * Check if shutdown is requested
     */
    virtual bool IsShutdown() const noexcept {
        return false;
    }

protected:
    Executor() = default;
    
private:
    // Helper task wrapper for lambdas
    class LambdaTask : public Task {
        std::function<void()> callable_;
    public:
        explicit LambdaTask(std::function<void()> c) : callable_(std::move(c)) {}
        void Execute() override { callable_(); }
    };
};

// ============================================================================
// Task Interface (from Lab 1)
// ============================================================================

class Task {
public:
    virtual ~Task() = default;
    virtual void Execute() = 0;
    
protected:
    Task() = default;
};

// ============================================================================
// ImmediateExecutor Implementation
// ============================================================================

/**
 * ImmediateExecutor: Runs tasks immediately in the caller's thread
 * 
 * Use cases:
 * - Unit testing (no actual threading)
 * - Debugging (synchronous execution)
 * - Sequential processing
 * 
 * TODO: Implement the Enqueue() method
 */
class ImmediateExecutor : public Executor {
public:
    ImmediateExecutor() = default;
    ~ImmediateExecutor() override = default;
    
    /**
     * Execute task immediately (no queueing)
     * 
     * TODO: Just call task->Execute() directly
     */
    void Enqueue(std::unique_ptr<Task> task) override {
        // TODO: Execute the task in-place
        if (task) {
            task->Execute();
        }
    }
    
    size_t GetTaskCount() const { return task_count_; }
    
private:
    size_t task_count_{0};
};

// ============================================================================
// MockExecutor for Testing
// ============================================================================

/**
 * MockExecutor: Records calls but doesn't execute
 * Useful for testing code that depends on Executor
 */
class MockExecutor : public Executor {
public:
    void Enqueue(std::unique_ptr<Task> task) override {
        enqueued_count_++;
        // Store task for later verification if needed
        tasks_.push_back(std::move(task));
    }
    
    size_t GetEnqueuedCount() const { return enqueued_count_; }
    
    void ExecuteAll() {
        for (auto& task : tasks_) {
            task->Execute();
        }
        tasks_.clear();
    }
    
private:
    size_t enqueued_count_{0};
    std::vector<std::unique_ptr<Task>> tasks_;
};

// ============================================================================
// TEST CODE - Do not modify below this line
// ============================================================================

// Example class that depends on Executor (Dependency Injection)
class DataProcessor {
    Executor& executor_;
    
public:
    explicit DataProcessor(Executor& exec) : executor_(exec) {}
    
    std::future<int> ProcessData(int value) {
        // Submit task to executor
        return executor_.Submit([value]() {
            return value * 2;
        });
    }
    
    std::future<void> LogMessage(const std::string& msg) {
        return executor_.Submit([msg]() {
            std::cout << "  [LOG] " << msg << "\n";
        });
    }
};

void TestImmediateExecutor() {
    std::cout << "Test 1: ImmediateExecutor basic operation... ";
    
    ImmediateExecutor executor;
    int counter = 0;
    
    auto future = executor.Submit([&counter]() {
        counter++;
        return 42;
    });
    
    // Task should already be complete (executed immediately)
    assert(future.wait_for(std::chrono::seconds(0)) == std::future_status::ready);
    assert(future.get() == 42);
    assert(counter == 1);
    
    std::cout << "PASSED\n";
}

void TestImmediateExecutorVoid() {
    std::cout << "Test 2: ImmediateExecutor with void return... ";
    
    ImmediateExecutor executor;
    bool executed = false;
    
    auto future = executor.Submit([&executed]() {
        executed = true;
    });
    
    future.get(); // Should not throw
    assert(executed);
    
    std::cout << "PASSED\n";
}

void TestDependencyInjection() {
    std::cout << "Test 3: Dependency injection pattern... ";
    
    ImmediateExecutor executor;
    DataProcessor processor(executor);
    
    auto future = processor.ProcessData(21);
    assert(future.get() == 42);
    
    std::cout << "PASSED\n";
}

void TestMockExecutor() {
    std::cout << "Test 4: MockExecutor for testing... ";
    
    MockExecutor mock_executor;
    DataProcessor processor(mock_executor);
    
    // Submit tasks
    auto future1 = processor.ProcessData(10);
    auto future2 = processor.ProcessData(20);
    
    // Verify tasks were enqueued
    assert(mock_executor.GetEnqueuedCount() == 2);
    
    // Execute all tasks
    mock_executor.ExecuteAll();
    
    // Now futures should be ready
    assert(future1.get() == 20);
    assert(future2.get() == 40);
    
    std::cout << "PASSED\n";
}

void TestExceptionPropagation() {
    std::cout << "Test 5: Exception propagation through executor... ";
    
    ImmediateExecutor executor;
    
    auto future = executor.Submit([]() -> int {
        throw std::runtime_error("Test error");
    });
    
    try {
        future.get();
        assert(false && "Should have thrown");
    } catch (const std::runtime_error& e) {
        assert(std::string(e.what()) == "Test error");
    }
    
    std::cout << "PASSED\n";
}

void TestMultipleReturnTypes() {
    std::cout << "Test 6: Multiple return types... ";
    
    ImmediateExecutor executor;
    
    auto int_future = executor.Submit([]() { return 42; });
    auto string_future = executor.Submit([]() { return std::string("hello"); });
    auto void_future = executor.Submit([]() { /* no return */ });
    
    assert(int_future.get() == 42);
    assert(string_future.get() == "hello");
    void_future.get(); // Should not throw
    
    std::cout << "PASSED\n";
}

void TestStrategyPattern() {
    std::cout << "Test 7: Strategy pattern (swappable executors)... ";
    
    // Same DataProcessor works with different executors
    ImmediateExecutor immediate;
    MockExecutor mock;
    
    DataProcessor processor1(immediate);
    DataProcessor processor2(mock);
    
    auto future1 = processor1.ProcessData(5);
    auto future2 = processor2.ProcessData(5);
    
    // Immediate executor completes immediately
    assert(future1.wait_for(std::chrono::seconds(0)) == std::future_status::ready);
    
    // Mock executor requires explicit execution
    mock.ExecuteAll();
    
    assert(future1.get() == 10);
    assert(future2.get() == 10);
    
    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== Executor Pattern Tests ===\n\n";
    
    try {
        TestImmediateExecutor();
        TestImmediateExecutorVoid();
        TestDependencyInjection();
        TestMockExecutor();
        TestExceptionPropagation();
        TestMultipleReturnTypes();
        TestStrategyPattern();
        
        std::cout << "\n✅ All tests passed!\n";
        std::cout << "\n🎓 Key Concepts Demonstrated:\n";
        std::cout << "   • Strategy pattern for execution policies\n";
        std::cout << "   • Dependency injection for testability\n";
        std::cout << "   • Template methods with auto return type\n";
        std::cout << "   • Polymorphic behavior via abstract interface\n";
        std::cout << "   • Mock objects for unit testing\n";
        std::cout << "   • Exception propagation across executors\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
}
