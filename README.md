# ThreadPool
 
ThreadPool implementation from scratch in C++20.
 
## Build
 
```sh
mkdir -p build
clang++ -std=c++20 -O0 pool.cpp -o build/pool && ./build/pool
```
 
Check for data races with ThreadSanitizer:
 
```sh
clang++ -std=c++20 -g -O0 -fsanitize=thread pool.cpp -o build/pool && ./build/pool
```
 
## Milestones
 
- [x] M1: Basic pool: mutex-protected task queue with worker threads
- [x] M2: Condition variable: idle workers sleep instead of spinning; no data races
- [x] M3: Clean shutdown: RAII locks, drain the queue on shutdown, reject `submit()` after shutdown
- [x] M4: Robustness: exception-safe workers, non-copyable pool, default thread count
- [ ] M5: Results: `submit()` returns `std::future`
- [ ] M6: `wait_idle()`: block until all work is finished
- [ ] M7: C++20: `std::jthread` and `std::stop_token`
- [ ] M8: Benchmark: pool vs thread-per-task
 
