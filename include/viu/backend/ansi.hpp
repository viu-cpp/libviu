#pragma once

#include "../core/vnode.hpp"
#include <vector>
#include <string>
#include <cstdio>
#include <cstring>
#include <sys/ioctl.h>
#include <unistd.h>
#include <format>

namespace viu {

namespace detail {

struct Cell {
    char32_t ch = ' ';
    Color fg    = Color::Default;
    Color bg    = Color::Default;
    bool bold       = false;
    bool italic     = false;
    bool underline  = false;
    bool dim        = false;

    bool operator==(const Cell&) const = default;
};

inline std::string color_fg_seq(const Color& c) {
    switch (c.kind) {
        case Color::Kind::Default: return "\033[39m";
        case Color::Kind::Named:   return std::format("\033[{}m", c.named_index);
        case Color::Kind::Rgb:     return std::format("\033[38;2;{};{};{}m", c.r, c.g, c.b);
        case Color::Kind::Indexed: return std::format("\033[38;5;{}m", c.index);
    }
    return "";
}

inline std::string color_bg_seq(const Color& c) {
    switch (c.kind) {
        case Color::Kind::Default: return "\033[49m";
        case Color::Kind::Named:   return std::format("\033[{}m", c.named_index + 10);
        case Color::Kind::Rgb:     return std::format("\033[48;2;{};{};{}m", c.r, c.g, c.b);
        case Color::Kind::Indexed: return std::format("\033[48;5;{}m", c.index);
    }
    return "";
}

inline std::string char32_to_utf8(char32_t cp) {
    std::string result;
    if (cp < 0x80) {
        result += static_cast<char>(cp);
    } else if (cp < 0x800) {
        result += static_cast<char>(0xC0 | (cp >> 6));
        result += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        result += static_cast<char>(0xE0 | (cp >> 12));
        result += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        result += static_cast<char>(0xF0 | (cp >> 18));
        result += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        result += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (cp & 0x3F));
    }
    return result;
}

class AnsiBackend {
public:
    AnsiBackend() {
        update_size();
        resize_buffers();
    }

    void update_size() {
        struct winsize ws;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
            cols_ = ws.ws_col;
            rows_ = ws.ws_row;
        } else {
            cols_ = 80;
            rows_ = 24;
        }
    }

    std::pair<int,int> size() const { return {cols_, rows_}; }

    void resize_buffers() {
        Cell empty;
        front_buf_.assign(rows_, std::vector<Cell>(cols_, empty));
        back_buf_.assign(rows_, std::vector<Cell>(cols_, empty));
        // Force full redraw
        for (auto& row : front_buf_) {
            for (auto& cell : row) {
                cell.ch = 0; // mark as different from space
            }
        }
    }

    void begin_frame() {
        for (auto& row : back_buf_) {
            std::fill(row.begin(), row.end(), Cell{});
        }
    }

    void set_cell(int x, int y, Cell cell) {
        if (x < 0 || y < 0 || x >= cols_ || y >= rows_) return;
        back_buf_[y][x] = cell;
    }

    Cell get_cell(int x, int y) const {
        if (x < 0 || y < 0 || x >= cols_ || y >= rows_) return {};
        return back_buf_[y][x];
    }

    void end_frame() {
        std::string out;
        out.reserve(cols_ * rows_ * 4);

        Cell last_cell;
        last_cell.fg = Color{Color::Kind::Named, 0, 0, 0, 255}; // sentinel
        bool last_bold = false, last_italic = false, last_underline = false, last_dim = false;
        bool need_reset = false;

        for (int y = 0; y < rows_; ++y) {
            for (int x = 0; x < cols_; ++x) {
                const Cell& nc = back_buf_[y][x];
                const Cell& oc = front_buf_[y][x];

                if (nc == oc) continue;

                // Move cursor
                out += std::format("\033[{};{}H", y + 1, x + 1);

                // Reset if needed
                if (need_reset || nc.bold != last_bold || nc.italic != last_italic ||
                    nc.underline != last_underline || nc.dim != last_dim) {
                    out += "\033[0m";
                    last_bold = false; last_italic = false;
                    last_underline = false; last_dim = false;
                    need_reset = false;
                    last_cell.fg = Color{};
                    last_cell.bg = Color{};
                }

                if (nc.bold && !last_bold) { out += "\033[1m"; last_bold = true; }
                if (nc.dim && !last_dim) { out += "\033[2m"; last_dim = true; }
                if (nc.italic && !last_italic) { out += "\033[3m"; last_italic = true; }
                if (nc.underline && !last_underline) { out += "\033[4m"; last_underline = true; }

                if (!(nc.fg == last_cell.fg)) {
                    out += color_fg_seq(nc.fg);
                    last_cell.fg = nc.fg;
                }
                if (!(nc.bg == last_cell.bg)) {
                    out += color_bg_seq(nc.bg);
                    last_cell.bg = nc.bg;
                }

                if (!last_bold && !last_dim && !last_italic && !last_underline
                    && nc.bg.kind == Color::Kind::Default && nc.fg.kind == Color::Kind::Default) {
                    // nothing changed, just write char
                } else {
                    need_reset = true;
                }

                out += char32_to_utf8(nc.ch == 0 ? ' ' : nc.ch);
                front_buf_[y][x] = nc;
            }
        }

        out += "\033[0m";
        fwrite(out.data(), 1, out.size(), stdout);
        fflush(stdout);
    }

    void clear() {
        Cell empty;
        for (auto& row : front_buf_) {
            for (auto& c : row) c.ch = 0; // force redraw
        }
        for (auto& row : back_buf_) std::fill(row.begin(), row.end(), empty);
        fputs("\033[2J\033[H", stdout);
        fflush(stdout);
    }

    void hide_cursor() { fputs("\033[?25l", stdout); fflush(stdout); }
    void show_cursor() { fputs("\033[?25h", stdout); fflush(stdout); }

    void enter_alt_screen() { fputs("\033[?1049h", stdout); fflush(stdout); }
    void leave_alt_screen() { fputs("\033[?1049l", stdout); fflush(stdout); }

    void enable_mouse() {
        fputs("\033[?1000h\033[?1006h", stdout);
        fflush(stdout);
    }

    void disable_mouse() {
        fputs("\033[?1006l\033[?1000l", stdout);
        fflush(stdout);
    }

    void move_cursor(int x, int y) {
        auto s = std::format("\033[{};{}H", y + 1, x + 1);
        fputs(s.c_str(), stdout);
        fflush(stdout);
    }

private:
    int cols_ = 80, rows_ = 24;
    std::vector<std::vector<Cell>> front_buf_;
    std::vector<std::vector<Cell>> back_buf_;
};

} // namespace detail

} // namespace viu
