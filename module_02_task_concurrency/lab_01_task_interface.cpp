/**
 * Lab 1: Task Interface and Type Erasure
 * 
 * Learning Objectives:
 * - Understand type erasure pattern
 * - Implement polymorphic task interface
 * - Handle different callable types with templates
 * - Practice std::apply and tuple manipulation
 * 
 * Tasks:
 * 1. Complete the Task abstract base class
 * 2. Implement SimpleTask template class
 * 3. Create TaskFactory::Create() method
 * 4. Test with lambdas, function pointers, and functors
 * 
 * Time: ~35 minutes
 */

#include <functional>
#include <iostream>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>
#include <cassert>

// ============================================================================
// Task Interface (Abstract Base Class)
// ============================================================================

/**
 * Task: Abstract interface for all executable tasks
 * Provides polymorphic interface for storing different callable types
 */
class Task {
public:
    virtual ~Task() = default;
    
    /**
     * Execute the task
     * TODO: Make this a pure virtual function
     */
    virtual void Execute() = 0;
    
    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;
    
protected:
    Task() = default;
    Task(Task&&) = default;
    Task& operator=(Task&&) = default;
};

// ============================================================================
// SimpleTask Implementation (Type Erasure)
// ============================================================================

/**
 * SimpleTask: Template class that wraps any callable
 * This is where type erasure happens - we hide the specific callable type
 * behind the Task interface
 * 
 * TODO: Complete the implementation
 */
template<typename Callable, typename... Args>
class SimpleTask : public Task {
public:
    /**
     * Constructor: Store the callable and arguments
     * 
     * TODO: Initialize callable_ and args_ members
     * Hint: Use std::forward for perfect forwarding
     */
    explicit SimpleTask(Callable&& callable, Args&&... args)
        : callable_(std::forward<Callable>(callable))
        , args_(std::forward<Args>(args)...)
    {
    }
    
    /**
     * Execute: Invoke the callable with stored arguments
     * 
     * TODO: Use std::apply to call callable_ with args_
     * Hint: std::apply(callable_, args_) will unpack the tuple
     */
    void Execute() override {
        // TODO: Implement execution
        std::apply(callable_, args_);
    }

private:
    Callable callable_;           // The wrapped callable
    std::tuple<Args...> args_;    // Stored arguments
};

// ============================================================================
// Task Factory (Deduction Helper)
// ============================================================================

/**
 * TaskFactory: Creates tasks with automatic type deduction
 * Hides the template complexity from users
 */
class TaskFactory {
public:
    /**
     * Create a task from any callable and arguments
     * 
     * TODO: Return a unique_ptr<Task> wrapping a SimpleTask
     * Hint: Use std::make_unique<SimpleTask<Callable, Args...>>(...)
     */
    template<typename Callable, typename... Args>
    static std::unique_ptr<Task> Create(Callable&& callable, Args&&... args) {
        // TODO: Create and return SimpleTask
        return std::make_unique<SimpleTask<Callable, Args...>>(
            std::forward<Callable>(callable),
            std::forward<Args>(args)...
        );
    }
};

// ============================================================================
// TEST CODE - Do not modify below this line
// ============================================================================

// Test helper: Counter for tracking invocations
static int call_counter = 0;

// Test 1: Lambda with no arguments
void TestLambdaNoArgs() {
    std::cout << "Test 1: Lambda with no arguments... ";
    
    call_counter = 0;
    auto task = TaskFactory::Create([](){ call_counter++; });
    task->Execute();
    
    assert(call_counter == 1);
    std::cout << "PASSED\n";
}

// Test 2: Lambda with arguments
void TestLambdaWithArgs() {
    std::cout << "Test 2: Lambda with arguments... ";
    
    int result = 0;
    auto task = TaskFactory::Create(
        [](int& out, int a, int b) { out = a + b; },
        std::ref(result), 10, 20
    );
    task->Execute();
    
    assert(result == 30);
    std::cout << "PASSED\n";
}

// Test 3: Function pointer
void IncrementCounter() {
    call_counter++;
}

void TestFunctionPointer() {
    std::cout << "Test 3: Function pointer... ";
    
    call_counter = 0;
    auto task = TaskFactory::Create(&IncrementCounter);
    task->Execute();
    
    assert(call_counter == 1);
    std::cout << "PASSED\n";
}

// Test 4: Function with arguments
int Add(int a, int b) {
    return a + b;
}

void TestFunctionWithArgs() {
    std::cout << "Test 4: Function with arguments... ";
    
    int result = 0;
    auto task = TaskFactory::Create(
        [](int& out, int a, int b) { out = Add(a, b); },
        std::ref(result), 15, 25
    );
    task->Execute();
    
    assert(result == 40);
    std::cout << "PASSED\n";
}

// Test 5: Functor (callable object)
struct Multiplier {
    int factor;
    
    void operator()(int& out, int value) const {
        out = value * factor;
    }
};

void TestFunctor() {
    std::cout << "Test 5: Functor... ";
    
    int result = 0;
    Multiplier mult{3};
    auto task = TaskFactory::Create(mult, std::ref(result), 7);
    task->Execute();
    
    assert(result == 21);
    std::cout << "PASSED\n";
}

// Test 6: Polymorphic storage in vector
void TestPolymorphicStorage() {
    std::cout << "Test 6: Polymorphic storage... ";
    
    std::vector<std::unique_ptr<Task>> tasks;
    
    call_counter = 0;
    
    // Different types of callables stored together
    tasks.push_back(TaskFactory::Create([](){ call_counter++; }));
    tasks.push_back(TaskFactory::Create(&IncrementCounter));
    tasks.push_back(TaskFactory::Create([](){ call_counter += 2; }));
    
    // Execute all tasks
    for (auto& task : tasks) {
        task->Execute();
    }
    
    assert(call_counter == 4); // 1 + 1 + 2
    std::cout << "PASSED\n";
}

// Test 7: Move-only callable
void TestMoveOnlyCallable() {
    std::cout << "Test 7: Move-only callable... ";
    
    auto unique_data = std::make_unique<int>(42);
    
    // Lambda captures move-only unique_ptr
    auto task = TaskFactory::Create([data = std::move(unique_data)]() {
        assert(*data == 42);
    });
    
    task->Execute();
    std::cout << "PASSED\n";
}

// Test 8: Multiple arguments of different types
void TestMixedArguments() {
    std::cout << "Test 8: Mixed argument types... ";
    
    std::string result;
    auto task = TaskFactory::Create(
        [](std::string& out, int num, const char* str, double val) {
            out = std::to_string(num) + str + std::to_string(val);
        },
        std::ref(result), 42, "_test_", 3.14
    );
    task->Execute();
    
    assert(result.find("42") != std::string::npos);
    assert(result.find("_test_") != std::string::npos);
    assert(result.find("3.14") != std::string::npos);
    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== Task Interface and Type Erasure Tests ===\n\n";
    
    try {
        TestLambdaNoArgs();
        TestLambdaWithArgs();
        TestFunctionPointer();
        TestFunctionWithArgs();
        TestFunctor();
        TestPolymorphicStorage();
        TestMoveOnlyCallable();
        TestMixedArguments();
        
        std::cout << "\n✅ All tests passed!\n";
        std::cout << "\n🎓 Key Concepts Demonstrated:\n";
        std::cout << "   • Type erasure via inheritance\n";
        std::cout << "   • Template argument deduction\n";
        std::cout << "   • Perfect forwarding\n";
        std::cout << "   • std::apply for tuple unpacking\n";
        std::cout << "   • Polymorphic storage of different types\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
}
