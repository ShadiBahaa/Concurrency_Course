# Quick Start Guide

## 🚀 Get Started in 5 Minutes

### 1. Explore the Course Structure
```bash
cd udemy_course
ls -la
```

You'll see:
- `README.md` - Main course overview
- `COURSE_STRUCTURE.md` - Detailed structure and teaching guide
- `module_01_thread_pool/` - Start here!
- `module_02_task_concurrency/`
- `module_03_futures_promises/`
- `module_04_synchronization/`
- `module_05_producer_consumer/`
- `module_06_realtime_safety/`

### 2. Read the Main README
```bash
cat README.md
# or
open README.md  # macOS
xdg-open README.md  # Linux
```

### 3. Start Module 1
```bash
cd module_01_thread_pool
cat README.md  # Read the theory first
```

### 4. Try Your First Lab
```bash
# Look at the lab file
cat lab_01_basic_pool.cpp

# Build it (if you have a C++ compiler)
g++ -std=c++17 -pthread lab_01_basic_pool.cpp -o lab_01
./lab_01

# Or use Bazel (if installed)
bazel test :lab_01_basic_pool_test
```

### 5. Follow the Pattern
For each module:
1. **Read** the module README
2. **Study** the lab file comments
3. **Implement** the TODOs
4. **Test** your implementation
5. **Compare** with reference in `../concurrency/`

## 📚 What You'll Build

### Module 1: Thread Pool
```cpp
ThreadPool pool(4);
pool.Enqueue([](){ 
    std::cout << "Hello from worker!\n"; 
});
pool.Shutdown();
```

### Module 2: Task System
```cpp
Executor& executor = GetExecutor();
auto future = executor.Submit([](){ 
    return ExpensiveComputation(); 
});
auto result = future.Get();
```

### Module 3: Futures
```cpp
InterruptiblePromise<int> promise;
auto future = promise.GetFuture();
std::thread([p = std::move(promise)]() mutable {
    p.SetValue(42);
}).detach();
int value = future.Get();
```

### Module 4: Synchronization
```cpp
std::mutex mutex;
InterruptibleConditionalVariable cv;
cv.wait(lock, stop_token, [&]{ return ready; });
```

### Module 5: Producer-Consumer
```cpp
SynchronizedQueue<Data> queue(100);
queue.Push(data);  // Producer
auto item = queue.Pop();  // Consumer
```

### Module 6: ASIL-B Safety
```cpp
ThreadPool pool(4, bounded_allocator, "safe_pool");
DestructionGuard guard(ref_count);
// Safe concurrent access with bounded resources
```

## 🛠️ Build Options

### Option 1: Simple g++
```bash
cd module_01_thread_pool
g++ -std=c++17 -pthread lab_01_basic_pool.cpp -o lab_01
./lab_01
```

### Option 2: Bazel (Recommended)
```bash
cd module_01_thread_pool
bazel test //...  # Run all tests
bazel test :lab_01_basic_pool_test  # Run specific test
```

### Option 3: CMake (Create CMakeLists.txt)
```cmake
cmake_minimum_required(VERSION 3.14)
project(ConcurrencyCourse)

set(CMAKE_CXX_STANDARD 17)
find_package(Threads REQUIRED)

add_executable(lab_01 lab_01_basic_pool.cpp)
target_link_libraries(lab_01 Threads::Threads)
```

## 📖 Learning Path

### Beginner Path (20 hours)
1. Module 1: Thread Pool Fundamentals
2. Module 2: Task-Based Concurrency (labs 1-3)
3. Module 3: Futures and Promises (labs 1-2)
4. Module 4: Synchronization (labs 1-3)

### Intermediate Path (25 hours)
1. All modules, all basic labs
2. Skip advanced optimization labs
3. Focus on understanding patterns

### Advanced Path (30+ hours)
1. Complete all modules and labs
2. Study reference implementation
3. Implement performance optimizations
4. Apply to your own projects

## 🎯 First Steps Checklist

- [ ] Read main `README.md`
- [ ] Read `COURSE_STRUCTURE.md`
- [ ] Navigate to `module_01_thread_pool/`
- [ ] Read Module 1 README
- [ ] Open `lab_01_basic_pool.cpp`
- [ ] Implement the TODOs
- [ ] Compile and run
- [ ] All tests pass!
- [ ] Move to `lab_02_graceful_shutdown.cpp`

## 💡 Tips for Success

### Do:
✅ Read theory before coding  
✅ Implement TODOs incrementally  
✅ Run tests frequently  
✅ Study reference code when stuck  
✅ Experiment with variations  
✅ Use debugging tools (gdb, tsan)  

### Don't:
❌ Skip the READMEs  
❌ Copy-paste without understanding  
❌ Move ahead if tests fail  
❌ Ignore compiler warnings  
❌ Forget to handle edge cases  

## 🔧 Troubleshooting

### "Command not found: bazel"
Install Bazel from https://bazel.build or use g++ directly.

### "undefined reference to pthread"
Add `-pthread` flag: `g++ -pthread file.cpp`

### "no matching function for call"
Check C++ standard: use `-std=c++17` or `-std=c++20`

### Tests fail
1. Read error messages carefully
2. Check TODOs are implemented
3. Verify thread safety
4. Use debugger (gdb)
5. Compare with reference implementation

## 📞 Getting Help

1. **Read the README**: Most questions answered there
2. **Check Tests**: They show expected behavior
3. **Reference Code**: See `../concurrency/` folder
4. **Debug Output**: Add logging to trace execution
5. **Static Analysis**: Use clang-tidy, cppcheck

## 🎉 Ready to Start?

```bash
cd module_01_thread_pool
cat README.md
# Then open lab_01_basic_pool.cpp and start coding!
```

**Good luck and enjoy learning production-ready concurrency!** 🚀
