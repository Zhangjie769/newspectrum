#pragma once
#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>


class ThreadPool {
public:
    explicit ThreadPool(size_t n = std::thread::hardware_concurrency())
        : stopping_(false), active_(0) {
        if (n == 0) n = 1;
        workers_.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            workers_.emplace_back([this]{ worker_loop_(); });
        }
    }

    ~ThreadPool() { shutdown(); }

    template <class F, class... Args>
    void post(F&& f, Args&&... args) {
        {
            std::lock_guard<std::mutex> lk(m_);
            if (stopping_) return;
            tasks_.emplace(std::bind(std::forward<F>(f), std::forward<Args>(args)...));
        }
        cv_.notify_one();
    }

    template <class F, class... Args>
    void enqueue(F&& f, Args&&... args) {
        post(std::forward<F>(f), std::forward<Args>(args)...);
    }

    // 等待队列清空且所有任务完成
    void wait_idle() {
        std::unique_lock<std::mutex> lk(m_);
        done_cv_.wait(lk, [this]{ return tasks_.empty() && active_ == 0; });
    }

    // 关闭
    void shutdown() {
        {
            std::lock_guard<std::mutex> lk(m_);
            //if (stopping_) return;
            stopping_ = true;
        }
        cv_.notify_all();
        for (auto& t : workers_) if (t.joinable()) t.join();
        workers_.clear();
        // 清空未执行的任务
        std::queue<std::function<void()>> empty;
        std::swap(tasks_, empty);
    }

private:
    void worker_loop_() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lk(m_);
                cv_.wait(lk, [this]{ return stopping_ || !tasks_.empty(); });
                if (stopping_ && tasks_.empty()) return;
                job = std::move(tasks_.front());
                tasks_.pop();
                ++active_;
            }
            try { job(); } catch (...) {}
            {
                std::lock_guard<std::mutex> lk(m_);
                --active_;
                if (tasks_.empty() && active_ == 0) done_cv_.notify_all();
            }
        }
    }

    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex m_;
    std::condition_variable cv_;
    std::condition_variable done_cv_;
    std::atomic<bool> stopping_;
    std::atomic<size_t> active_;
};