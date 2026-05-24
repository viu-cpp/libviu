#pragma once

#include <optional>
#include <variant>
#include <cstdint>
#include <unistd.h>
#include <sys/select.h>
#include <cerrno>
#include <cstring>
#include <string>

namespace viu {

struct KeyEvent {
    enum class Key {
        Char, Enter, Backspace, Delete,
        Up, Down, Left, Right,
        Tab, Escape, CtrlC, CtrlD,
        F1, F2, F3, F4,
        PageUp, PageDown, Home, End,
        Unknown
    };

    Key key = Key::Unknown;
    char32_t ch = 0;
    bool ctrl  = false;
    bool shift = false;
    bool alt   = false;
};

struct MouseEvent {
    enum class Action { Press, Release, Move, Scroll };

    Action action = Action::Press;
    int x = 0, y = 0;
    int button = 0;
    int scroll_delta = 0;
};

using Event = std::variant<KeyEvent, MouseEvent>;

namespace detail {

inline char32_t read_utf8_char(const unsigned char* buf, int len, int& consumed) {
    if (len <= 0) { consumed = 0; return 0; }
    unsigned char c = buf[0];
    char32_t cp = 0;
    int bytes = 1;

    if (c < 0x80) { cp = c; bytes = 1; }
    else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; bytes = 2; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; bytes = 3; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; bytes = 4; }
    else { consumed = 1; return U'?'; }

    if (len < bytes) { consumed = 1; return U'?'; }

    for (int i = 1; i < bytes; ++i) {
        cp = (cp << 6) | (buf[i] & 0x3F);
    }
    consumed = bytes;
    return cp;
}

inline std::optional<MouseEvent> parse_sgr_mouse(const unsigned char* buf, int len, int& consumed) {
    // SGR: \033[<Pb;Px;PyM or m
    if (len < 4) return std::nullopt;
    if (buf[0] != '\033' || buf[1] != '[' || buf[2] != '<') return std::nullopt;

    std::string seq;
    int i = 3;
    char terminator = 0;
    while (i < len) {
        char c = static_cast<char>(buf[i]);
        if (c == 'M' || c == 'm') {
            terminator = c;
            ++i;
            break;
        }
        seq += c;
        ++i;
    }
    if (!terminator) return std::nullopt;

    int pb = 0, px = 0, py = 0;
    if (sscanf(seq.c_str(), "%d;%d;%d", &pb, &px, &py) != 3) return std::nullopt;

    consumed = i;
    MouseEvent ev;
    ev.x = px - 1;
    ev.y = py - 1;

    int btn = pb & 3;
    bool motion = (pb & 32) != 0;
    bool scroll = (pb & 64) != 0;

    if (scroll) {
        ev.action = MouseEvent::Action::Scroll;
        ev.scroll_delta = (btn == 0) ? -1 : 1;
    } else if (motion) {
        ev.action = MouseEvent::Action::Move;
        ev.button = btn;
    } else if (terminator == 'M') {
        ev.action = MouseEvent::Action::Press;
        ev.button = btn;
    } else {
        ev.action = MouseEvent::Action::Release;
        ev.button = btn;
    }

    return ev;
}

inline std::optional<Event> parse_escape_sequence(const unsigned char* buf, int len, int& consumed) {
    if (len < 2) { consumed = 1; KeyEvent e; e.key = KeyEvent::Key::Escape; return e; }

    if (buf[1] == '[') {
        if (len < 3) { consumed = 1; KeyEvent e; e.key = KeyEvent::Key::Escape; return e; }

        // SGR mouse
        if (buf[2] == '<') {
            int sgr_consumed = 0;
            auto mev = parse_sgr_mouse(buf, len, sgr_consumed);
            if (mev) { consumed = sgr_consumed; return *mev; }
        }

        // CSI sequences
        if (buf[2] == 'A') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::Up; return e; }
        if (buf[2] == 'B') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::Down; return e; }
        if (buf[2] == 'C') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::Right; return e; }
        if (buf[2] == 'D') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::Left; return e; }
        if (buf[2] == 'H') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::Home; return e; }
        if (buf[2] == 'F') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::End; return e; }
        if (buf[2] == 'Z') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::Tab; e.shift = true; return e; }

        if (len >= 4 && buf[2] == '3' && buf[3] == '~') { consumed = 4; KeyEvent e; e.key = KeyEvent::Key::Delete; return e; }
        if (len >= 4 && buf[2] == '5' && buf[3] == '~') { consumed = 4; KeyEvent e; e.key = KeyEvent::Key::PageUp; return e; }
        if (len >= 4 && buf[2] == '6' && buf[3] == '~') { consumed = 4; KeyEvent e; e.key = KeyEvent::Key::PageDown; return e; }
        if (len >= 4 && buf[2] == '1' && buf[3] == '~') { consumed = 4; KeyEvent e; e.key = KeyEvent::Key::Home; return e; }
        if (len >= 4 && buf[2] == '4' && buf[3] == '~') { consumed = 4; KeyEvent e; e.key = KeyEvent::Key::End; return e; }

        // F keys
        if (len >= 5 && buf[2] == '1' && buf[3] == '1' && buf[4] == '~') { consumed = 5; KeyEvent e; e.key = KeyEvent::Key::F1; return e; }
        if (len >= 5 && buf[2] == '1' && buf[3] == '2' && buf[4] == '~') { consumed = 5; KeyEvent e; e.key = KeyEvent::Key::F2; return e; }
        if (len >= 5 && buf[2] == '1' && buf[3] == '3' && buf[4] == '~') { consumed = 5; KeyEvent e; e.key = KeyEvent::Key::F3; return e; }
        if (len >= 5 && buf[2] == '1' && buf[3] == '4' && buf[4] == '~') { consumed = 5; KeyEvent e; e.key = KeyEvent::Key::F4; return e; }

        consumed = 2; KeyEvent e; e.key = KeyEvent::Key::Unknown; return e;
    }

    if (buf[1] == 'O') {
        if (len < 3) { consumed = 1; KeyEvent e; e.key = KeyEvent::Key::Escape; return e; }
        if (buf[2] == 'P') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::F1; return e; }
        if (buf[2] == 'Q') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::F2; return e; }
        if (buf[2] == 'R') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::F3; return e; }
        if (buf[2] == 'S') { consumed = 3; KeyEvent e; e.key = KeyEvent::Key::F4; return e; }
        consumed = 2; KeyEvent e; e.key = KeyEvent::Key::Unknown; return e;
    }

    // Alt+key
    {
        int ch_consumed = 0;
        char32_t cp = read_utf8_char(buf + 1, len - 1, ch_consumed);
        if (cp >= 0x20) {
            consumed = 1 + ch_consumed;
            KeyEvent e;
            e.key = KeyEvent::Key::Char;
            e.ch = cp;
            e.alt = true;
            return e;
        }
    }

    consumed = 1;
    KeyEvent e;
    e.key = KeyEvent::Key::Escape;
    return e;
}

inline std::optional<Event> parse_input(const unsigned char* buf, int len, int& consumed) {
    if (len == 0) { consumed = 0; return std::nullopt; }

    unsigned char c = buf[0];

    if (c == '\033') {
        return parse_escape_sequence(buf, len, consumed);
    }

    if (c == '\r' || c == '\n') {
        consumed = 1;
        KeyEvent e; e.key = KeyEvent::Key::Enter;
        return e;
    }

    if (c == 127 || c == 8) {
        consumed = 1;
        KeyEvent e; e.key = KeyEvent::Key::Backspace;
        return e;
    }

    if (c == '\t') {
        consumed = 1;
        KeyEvent e; e.key = KeyEvent::Key::Tab;
        return e;
    }

    if (c == 3) {
        consumed = 1;
        KeyEvent e; e.key = KeyEvent::Key::CtrlC; e.ctrl = true;
        return e;
    }

    if (c == 4) {
        consumed = 1;
        KeyEvent e; e.key = KeyEvent::Key::CtrlD; e.ctrl = true;
        return e;
    }

    if (c < 0x20) {
        consumed = 1;
        KeyEvent e; e.key = KeyEvent::Key::Unknown; e.ctrl = true; e.ch = c + '@';
        return e;
    }

    int ch_consumed = 0;
    char32_t cp = read_utf8_char(buf, len, ch_consumed);
    consumed = ch_consumed;
    KeyEvent e;
    e.key = KeyEvent::Key::Char;
    e.ch = cp;
    return e;
}

} // namespace detail

class InputReader {
public:
    InputReader() = default;

    std::optional<Event> poll(int timeout_ms = 0) {
        if (buf_pos_ < buf_len_) {
            int consumed = 0;
            auto ev = detail::parse_input(buf_ + buf_pos_, buf_len_ - buf_pos_, consumed);
            buf_pos_ += consumed;
            return ev;
        }
        buf_pos_ = 0; buf_len_ = 0;

        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);

        timeval tv{};
        tv.tv_sec  = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;

        int ret = select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv);
        if (ret <= 0) return std::nullopt;

        ssize_t n = read(STDIN_FILENO, buf_, sizeof(buf_));
        if (n <= 0) return std::nullopt;
        buf_len_ = static_cast<int>(n);

        int consumed = 0;
        auto ev = detail::parse_input(buf_, buf_len_, consumed);
        buf_pos_ = consumed;
        return ev;
    }

    Event read_event() {
        while (true) {
            auto ev = poll(50);
            if (ev) return *ev;
        }
    }

private:
    unsigned char buf_[256] = {};
    int buf_pos_ = 0;
    int buf_len_ = 0;
};

} // namespace viu
