#pragma once

#include <functional>
#include <vector>
#include <cstddef>
#include <atomic>

namespace viu {

namespace detail {

class StateBase {
public:
    virtual ~StateBase() = default;
    virtual std::size_t hash() const = 0;
};

} // namespace detail

template<typename T>
class State : public detail::StateBase {
public:
    explicit State(T initial) : value_(std::move(initial)) {}

    const T& get() const { return value_; }

    template<typename Fn>
    void set(Fn&& fn) {
        fn(value_);
        version_++;
        if (on_change_) on_change_();
    }

    void set_value(T val) {
        value_ = std::move(val);
        version_++;
        if (on_change_) on_change_();
    }

    std::size_t hash() const override {
        return version_.load(std::memory_order_relaxed);
    }

    void on_change(std::function<void()> cb) {
        on_change_ = std::move(cb);
    }

private:
    T value_;
    std::atomic<std::size_t> version_{0};
    std::function<void()> on_change_;
};

} // namespace viu
