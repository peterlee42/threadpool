#include <chrono>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <condition_variable>

class ThreadPool {
public:
    explicit ThreadPool(int num_threads) {
        for (int i = 0; i < num_threads; ++i) {
            workers_.emplace_back([this] { worker_loop(); });
        }
    }

    ~ThreadPool() {
        m_.lock();
        stop_ = true;
        m_.unlock();
        cv_.notify_all();
        for (auto& w : workers_) {
            w.join();
        }
    }

    void submit(std::function<void()> task) {
        m_.lock();
        tasks_.push(task);
        m_.unlock();
        cv_.notify_one();
    }

private:
    void worker_loop() {
        while (true) {
            std::unique_lock<std::mutex> lock(m_);
            cv_.wait(lock, [this]
                     { return stop_ || !tasks_.empty(); });

            if (stop_)
            {
                return;
            }

            std::function<void()> task = tasks_.front();
            tasks_.pop();
            lock.unlock();

            task();
        }
    }

    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex m_;
    std::condition_variable cv_;
    bool stop_ = false;
};

std::mutex print_m;

int main() {
    ThreadPool pool(4);
    for (int i = 0; i < 8; ++i) {
        pool.submit([i] {
            print_m.lock();
            std::cout << "task " << i << " ran on thread "
                      << std::this_thread::get_id() << "\n";
            print_m.unlock();
        });
    }
    std::this_thread::sleep_for(std::chrono::seconds(10));
}
