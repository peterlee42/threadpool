#include <condition_variable>
#include <exception>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

class ThreadPool {
 public:
  explicit ThreadPool(int num_threads) {
    for (int i = 0; i < num_threads; ++i) {
      workers_.emplace_back([this] { worker_loop(); });
    }
  }

  ~ThreadPool() {
    {
      std::lock_guard<std::mutex> lock(m_);
      stop_ = true;
    }
    cv_.notify_all();
    for (auto& w : workers_) {
      w.join();
    }
  }

  void submit(std::function<void()> task) {
    {
      std::lock_guard<std::mutex> lock(m_);
      if (stop_) {
        throw std::runtime_error("submit on stopped ThreadPool");
      }
      tasks_.push(task);
    }
    cv_.notify_one();
  }

 private:
  void worker_loop() {
    while (true) {
      std::unique_lock<std::mutex> lock(m_);
      cv_.wait(lock, [this] { return stop_ || !tasks_.empty(); });

      if (stop_ && tasks_.empty()) {
        return;
      }

      std::function<void()> task = tasks_.front();
      tasks_.pop();
      lock.unlock();

      try {
        task();
      } catch (std::exception& e) {
        {
          std::lock_guard<std::mutex> print_lock(print_m_);
          std::cerr << "error: " << e.what() << "\n";
        }
      } catch (...) {
        {
          std::lock_guard<std::mutex> print_lock(print_m_);
          std::cerr << "error: unknown exception\n";
        }
      }
    }
  }

  std::vector<std::thread> workers_;
  std::queue<std::function<void()>> tasks_;
  std::mutex m_;
  std::mutex print_m_;
  std::condition_variable cv_;
  bool stop_ = false;
};

int main() {
  int done = 0;
  std::mutex done_m;

  {
    ThreadPool pool(4);
    for (int i = 0; i < 1000; ++i) {
      pool.submit([&done, &done_m] {
        std::lock_guard<std::mutex> done_lock(done_m);
        ++done;
      });
    }
  }
  std::cout << "done = " << done << "\n";

  done = 0;
  {
    ThreadPool pool(4);
    pool.submit([] { throw std::runtime_error("task failed"); });
    pool.submit([] { throw 42; });
    for (int i = 0; i < 10; ++i) {
      pool.submit([&done, &done_m] {
        std::lock_guard<std::mutex> lock(done_m);
        ++done;
      });
    }
  }
  std::cout << "after throwing task: done = " << done << "\n";

  {
    std::function<void()> again;
    ThreadPool pool(4);
    again = [&] { pool.submit(again); };
    pool.submit(again);
  }
  std::cout << "exited\n";
}
