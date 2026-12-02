#include <chrono>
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
        m_.lock();
        stop_ = true;
        m_.unlock();
        for (auto& w : workers_) {
            w.join();
        }
    }

    void submit(std::function<void()> task) {
        m_.lock();
        tasks_.push(task);
        m_.unlock();
    }

private:
    void worker_loop() {
        while (true) {
            m_.lock();
            if (stop_) {
                m_.unlock();
                return;
            }

            if (tasks_.empty()) {
                m_.unlock();
                continue;
            }
            
            std::function<void()> task = tasks_.front(); tasks_.pop();
            m_.unlock();

            task();
        }
    }

    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex m_;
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
    std::this_thread::sleep_for(std::chrono::seconds(1));
}
