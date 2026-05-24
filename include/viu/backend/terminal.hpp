#pragma once

#include "ansi.hpp"
#include "input_reader.hpp"
#include <termios.h>
#include <unistd.h>
#include <csignal>
#include <stdexcept>
#include <atomic>

namespace viu {

namespace detail {

inline std::atomic<bool> g_sigwinch_received{false};
inline std::atomic<bool> g_sigterm_received{false};

inline void sigwinch_handler(int) {
    g_sigwinch_received.store(true, std::memory_order_release);
}

inline void sigterm_handler(int) {
    g_sigterm_received.store(true, std::memory_order_release);
}

class Terminal {
public:
    Terminal() {
        if (!isatty(STDIN_FILENO)) throw std::runtime_error("stdin is not a tty");

        if (tcgetattr(STDIN_FILENO, &saved_termios_) != 0)
            throw std::runtime_error("tcgetattr failed");

        struct termios raw = saved_termios_;
        raw.c_iflag &= ~static_cast<tcflag_t>(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
        raw.c_oflag &= ~static_cast<tcflag_t>(OPOST);
        raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
        raw.c_cflag &= ~static_cast<tcflag_t>(CSIZE | PARENB);
        raw.c_cflag |= CS8;
        raw.c_cc[VMIN]  = 0;
        raw.c_cc[VTIME] = 1;

        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0)
            throw std::runtime_error("tcsetattr failed");

        struct sigaction sa{};
        sa.sa_handler = sigwinch_handler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = SA_RESTART;
        sigaction(SIGWINCH, &sa, nullptr);

        sa.sa_handler = sigterm_handler;
        sigaction(SIGTERM, &sa, nullptr);
        sigaction(SIGINT, &sa, nullptr);

        initialized_ = true;
    }

    ~Terminal() {
        restore();
    }

    void restore() {
        if (!initialized_) return;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved_termios_);
        initialized_ = false;
    }

    bool sigwinch_pending() {
        return g_sigwinch_received.exchange(false, std::memory_order_acq_rel);
    }

    bool sigterm_pending() {
        return g_sigterm_received.load(std::memory_order_acquire);
    }

private:
    struct termios saved_termios_{};
    bool initialized_ = false;
};

} // namespace detail

} // namespace viu
