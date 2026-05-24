#pragma once

#include "vnode.hpp"
#include "state.hpp"
#include <atomic>
#include <functional>

namespace viu {

class App;

class Component {
public:
    virtual ~Component() = default;

    virtual VNode render() = 0;

    void invalidate() {
        dirty_.store(true, std::memory_order_release);
        if (on_invalidate_) on_invalidate_();
    }

    bool is_dirty() const {
        return dirty_.load(std::memory_order_acquire);
    }

    void mark_clean() {
        dirty_.store(false, std::memory_order_release);
    }

    void set_invalidate_callback(std::function<void()> cb) {
        on_invalidate_ = std::move(cb);
    }

protected:
    template<typename Fn>
    void set_state(Fn&& fn) {
        fn();
        invalidate();
    }

private:
    std::atomic<bool> dirty_{true};
    std::function<void()> on_invalidate_;
};

} // namespace viu
