#pragma once

#include <algorithm>
#include <condition_variable>
#include <future>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

template<typename T>
class ThreadPool {
  public:
    explicit ThreadPool(size_t threadsNum = std::max(1u, std::thread::hardware_concurrency()));

    template<typename Call>
    std::future<T> addTask(Call&& object);

    bool stop();

    ~ThreadPool();

  private:
    void work(std::stop_token stop_token);

    std::mutex mtx_;
    std::condition_variable cv_;
    std::stop_source stopSource_;
    std::queue<std::packaged_task<T()>> tasks_;
    std::vector<std::jthread> threads_;
};

template<typename T>
ThreadPool<T>::ThreadPool(size_t threadsNum) {
    if (threadsNum == 0) {
        throw std::invalid_argument("Thread pool size must be greater than zero");
    }
    try {
        threads_.reserve(threadsNum);
        for (size_t i = 0; i < threadsNum; ++i) {
            threads_.emplace_back([this]() {
                work(stopSource_.get_token());
            });
        }
    } catch (...) {
        stop();
        throw;
    }
}

template<typename T>
void ThreadPool<T>::work(std::stop_token stop_token) {
    std::packaged_task<T()> p_task;
    while (true) {
        {
            std::unique_lock<std::mutex> lock(mtx_);
            cv_.wait(lock, [this, &stop_token] {
                return !tasks_.empty() || stop_token.stop_requested();
            });
            if (stop_token.stop_requested() && tasks_.empty()) {
                return;
            }
            p_task = std::move(tasks_.front());
            tasks_.pop();
        }
        p_task();
    }
}

template<typename T>
template<typename Call>
std::future<T> ThreadPool<T>::addTask(Call&& object) {
    std::future<T> future;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        if (stopSource_.stop_requested()) {
            throw std::runtime_error("Cannot add a task to a stopped thread pool");
        }
        tasks_.emplace(std::forward<Call>(object));
        future = tasks_.back().get_future();
    }
    cv_.notify_one();
    return future;
}

template<typename T>
bool ThreadPool<T>::stop() {
    bool result;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        result = stopSource_.request_stop();
    }
    cv_.notify_all();
    return result;
}

template<typename T>
ThreadPool<T>::~ThreadPool() {
    stop();
}
