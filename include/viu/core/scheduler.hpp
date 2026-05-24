#pragma once

#include <functional>
#include <vector>
#include <mutex>
#include <atomic>

namespace viu {

namespace detail {

class Scheduler {
public:
    void request_frame(std::function<void()> callback) {
        std::lock_guard lock(mutex_);
        pending_.push_back(std::move(callback));
        dirty_.store(true, std::memory_order_release);
    }

    bool is_dirty() const {
        return dirty_.load(std::memory_order_acquire);
    }

    void flush() {
        std::vector<std::function<void()>> callbacks;
        {
            std::lock_guard lock(mutex_);
            callbacks.swap(pending_);
            dirty_.store(false, std::memory_order_release);
        }
        for (auto& cb : callbacks) {
            cb();
        }
    }

    void mark_dirty() {
        dirty_.store(true, std::memory_order_release);
    }

private:
    std::mutex mutex_;
    std::vector<std::function<void()>> pending_;
    std::atomic<bool> dirty_{true};
};

} // namespace detail

} // namespace viu
