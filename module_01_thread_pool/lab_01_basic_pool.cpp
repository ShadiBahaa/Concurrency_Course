/**
 * Lab 1: Basic Thread Pool Implementation
 * 
 * Learning Objectives:
 * - Create and manage worker threads
 * - Implement thread-safe task queue
 * - Use mutex and condition variables
 * - Build basic enqueue/execute loop
 * 
 * Tasks:
 * 1. Complete the ThreadPool constructor to create worker threads
 * 2. Implement the Work() method (worker thread main loop)
 * 3. Implement Enqueue() to add tasks to the queue
 * 4. Implement Shutdown() for graceful termination
 * 
 * Time: ~30 minutes
 */

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

// Simple task type for this lab
using Task = std::function<void()>;

class BasicThreadPool {
public:
    /**
     * Constructor: Create a thread pool with specified number of workers
     * 
     * TODO: 
     * - Reserve space for worker threads
     * - Create num_threads worker threads
     * - Each thread should run the Work() method
     */
    explicit BasicThreadPool(size_t num_threads) {
        // TODO: Implement thread creation
        // Hint: Use std::thread and pass &BasicThreadPool::Work as the function
        // Example: threads_.emplace_back(&BasicThreadPool::Work, this);
    }

    /**
     * Destructor: Ensure clean shutdown
     * 
     * TODO:
     * - Call Shutdown()
     * - Join all worker threads
     */
    ~BasicThreadPool() {
        // TODO: Implement cleanup
    }

    // Delete copy/move operations
    BasicThreadPool(const BasicThreadPool&) = delete;
    BasicThreadPool& operator=(const BasicThreadPool&) = delete;

    /**
     * Enqueue a task for execution
     * 
     * TODO:
     * - Lock the queue mutex
     * - Add task to the back of the queue
     * - Notify one waiting worker thread
     * 
     * Thread Safety: Multiple threads may call this concurrently
     */
    void Enqueue(Task task) {
        // TODO: Implement task enqueueing
        // Hint: Use std::lock_guard to protect queue access
        // Don't forget to notify after adding the task!
    }

    /**
     * Request shutdown of the thread pool
     * 
     * TODO:
     * - Set the shutdown flag
     * - Wake up all sleeping worker threads
     */
    void Shutdown() {
        // TODO: Implement shutdown signaling
    }

private:
    /**
     * Worker thread main loop
     * 
     * TODO: Implement the work loop:
     * 1. Wait for tasks to be available (or shutdown requested)
     * 2. If shutdown AND queue is empty, exit loop
     * 3. Otherwise, pop a task from the front of the queue
     * 4. Release the lock
     * 5. Execute the task
     * 6. Repeat
     * 
     * Important: This runs in each worker thread!
     */
    void Work() {
        // TODO: Implement worker loop
        // Pseudocode:
        // while (true) {
        //     std::unique_lock<std::mutex> lock(queue_mutex_);
        //     
        //     // Wait for: (shutdown AND queue empty) OR queue not empty
        //     condition_.wait(lock, [this] { 
        //         return /* TODO: condition */ ; 
        //     });
        //     
        //     // Check exit condition
        //     if (shutdown_ && queue_.empty()) {
        //         return;
        //     }
        //     
        //     // Get task
        //     Task task = std::move(queue_.front());
        //     queue_.pop_front();
        //     lock.unlock();
        //     
        //     // Execute task
        //     task();
        // }
    }

    // Member variables
    std::vector<std::thread> threads_;           // Worker threads
    std::deque<Task> queue_;                     // Task queue
    std::mutex queue_mutex_;                     // Protects queue access
    std::condition_variable condition_;          // Signals task availability
    std::atomic<bool> shutdown_{false};          // Shutdown flag
};

// ============================================================================
// TEST CODE - Do not modify below this line
// ============================================================================

#include <cassert>
#include <chrono>
#include <numeric>

void TestBasicExecution() {
    std::cout << "Test 1: Basic task execution... ";
    
    BasicThreadPool pool(2);
    std::atomic<int> counter{0};
    
    // Enqueue 10 tasks
    for (int i = 0; i < 10; ++i) {
        pool.Enqueue([&counter]() {
            counter++;
        });
    }
    
    // Give tasks time to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    pool.Shutdown();
    
    assert(counter == 10);
    std::cout << "PASSED\n";
}

void TestConcurrentEnqueue() {
    std::cout << "Test 2: Concurrent enqueue from multiple threads... ";
    
    BasicThreadPool pool(4);
    std::atomic<int> counter{0};
    
    // Multiple threads enqueuing tasks
    std::vector<std::thread> producers;
    for (int t = 0; t < 3; ++t) {
        producers.emplace_back([&pool, &counter]() {
            for (int i = 0; i < 100; ++i) {
                pool.Enqueue([&counter]() {
                    counter++;
                });
            }
        });
    }
    
    for (auto& producer : producers) {
        producer.join();
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    pool.Shutdown();
    
    assert(counter == 300);
    std::cout << "PASSED\n";
}

void TestTaskOrdering() {
    std::cout << "Test 3: FIFO task ordering... ";
    
    BasicThreadPool pool(1); // Single thread for deterministic ordering
    std::vector<int> results;
    std::mutex results_mutex;
    
    for (int i = 0; i < 5; ++i) {
        pool.Enqueue([&results, &results_mutex, i]() {
            std::lock_guard<std::mutex> lock(results_mutex);
            results.push_back(i);
        });
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    pool.Shutdown();
    
    assert(results.size() == 5);
    for (size_t i = 0; i < results.size(); ++i) {
        assert(results[i] == static_cast<int>(i));
    }
    
    std::cout << "PASSED\n";
}

void TestShutdownWithPendingTasks() {
    std::cout << "Test 4: Shutdown completes pending tasks... ";
    
    BasicThreadPool pool(2);
    std::atomic<int> counter{0};
    
    // Enqueue many tasks
    for (int i = 0; i < 100; ++i) {
        pool.Enqueue([&counter]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            counter++;
        });
    }
    
    pool.Shutdown(); // Should wait for all tasks to complete
    
    assert(counter == 100);
    std::cout << "PASSED\n";
}

void TestMultipleShutdowns() {
    std::cout << "Test 5: Multiple shutdown calls are safe... ";
    
    BasicThreadPool pool(2);
    
    pool.Shutdown();
    pool.Shutdown(); // Should be safe
    pool.Shutdown(); // Should be safe
    
    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== Basic Thread Pool Tests ===\n\n";
    
    try {
        TestBasicExecution();
        TestConcurrentEnqueue();
        TestTaskOrdering();
        TestShutdownWithPendingTasks();
        TestMultipleShutdowns();
        
        std::cout << "\n✅ All tests passed!\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
}
