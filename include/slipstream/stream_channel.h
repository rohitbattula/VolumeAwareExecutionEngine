#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>

template <typename T>
class StreamChannel {
public:
    void push(T value)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            queue_.push_back(std::move(value));
        }

        cv_.notify_one();
    }

    std::optional<T> front() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (queue_.empty()) {
            return std::nullopt;
        }

        return queue_.front();
    }

    bool pop()
    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (queue_.empty()) {
            return false;
        }

        queue_.pop_front();
        return true;
    }

    void mark_done()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            done_ = true;
        }

        cv_.notify_all();
    }

    bool done() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return done_;
    }

    bool empty() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    void wait_until_ready()
    {
        std::unique_lock<std::mutex> lock(mutex_);

        cv_.wait(lock, [this]() {
            return !queue_.empty() || done_;
        });
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::deque<T> queue_;
    bool done_{false};
};