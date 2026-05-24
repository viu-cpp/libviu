#pragma once

#include "ansi.hpp"
#include "../core/vnode.hpp"
#include "../layout/measure.hpp"
#include <string>
#include <vector>

namespace viu {

namespace detail {

inline void render_text_at(AnsiBackend& backend, int x, int y, int max_w,
                           const std::string& content,
                           Color fg, Color bg,
                           bool bold, bool italic, bool underline, bool dim) {
    int cx = x;
    std::size_t i = 0;
    while (i < content.size() && (cx - x) < max_w) {
        unsigned char c = static_cast<unsigned char>(content[i]);
        if (c == '\n') { ++i; break; }

        char32_t cp = 0;
        int bytes = 1;
        if (c < 0x80) { cp = c; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; bytes = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; bytes = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; bytes = 4; }

        for (int b = 1; b < bytes && i + b < content.size(); ++b) {
            cp = (cp << 6) | (static_cast<unsigned char>(content[i + b]) & 0x3F);
        }
        i += bytes;

        bool wide = (cp >= 0x1100 && cp <= 0x115F) ||
                    (cp >= 0x2E80 && cp <= 0xA4CF) ||
                    (cp >= 0xAC00 && cp <= 0xD7FF) ||
                    (cp >= 0xF900 && cp <= 0xFAFF) ||
                    (cp >= 0xFF01 && cp <= 0xFF60);

        if ((cx - x) + (wide ? 2 : 1) > max_w) break;

        Cell cell;
        cell.ch        = cp;
        cell.fg        = fg;
        cell.bg        = bg;
        cell.bold      = bold;
        cell.italic    = italic;
        cell.underline = underline;
        cell.dim       = dim;

        backend.set_cell(cx, y, cell);
        ++cx;
        if (wide) {
            Cell wide_cell = cell;
            wide_cell.ch = 0;
            backend.set_cell(cx, y, wide_cell);
            ++cx;
        }
    }
}

inline Color prop_color(const VNode& node, const std::string& key) {
    if (auto it = node.props.find(key); it != node.props.end()) {
        if (std::holds_alternative<Color>(it->second))
            return std::get<Color>(it->second);
    }
    return Color::Default;
}

inline bool prop_bool(const VNode& node, const std::string& key) {
    if (auto it = node.props.find(key); it != node.props.end()) {
        if (std::holds_alternative<bool>(it->second))
            return std::get<bool>(it->second);
    }
    return false;
}

inline std::string prop_string(const VNode& node, const std::string& key) {
    if (auto it = node.props.find(key); it != node.props.end()) {
        if (std::holds_alternative<std::string>(it->second))
            return std::get<std::string>(it->second);
    }
    return "";
}

inline int prop_int(const VNode& node, const std::string& key, int def = 0) {
    if (auto it = node.props.find(key); it != node.props.end()) {
        if (std::holds_alternative<int>(it->second))
            return std::get<int>(it->second);
    }
    return def;
}

inline void render_border(AnsiBackend& backend, const VNode& node) {
    int x = node.layout.x, y = node.layout.y;
    int w = node.layout.w, h = node.layout.h;
    if (w < 2 || h < 2) return;

    char32_t tl = static_cast<char32_t>(prop_int(node, "tl", '+'));
    char32_t tr = static_cast<char32_t>(prop_int(node, "tr", '+'));
    char32_t bl = static_cast<char32_t>(prop_int(node, "bl", '+'));
    char32_t br = static_cast<char32_t>(prop_int(node, "br", '+'));
    char32_t hc = static_cast<char32_t>(prop_int(node, "h", '-'));
    char32_t vc = static_cast<char32_t>(prop_int(node, "v", '|'));

    std::string title = prop_string(node, "title");

    auto set = [&](int cx, int cy, char32_t ch) {
        Cell cell; cell.ch = ch;
        backend.set_cell(cx, cy, cell);
    };

    set(x, y, tl);
    set(x + w - 1, y, tr);
    set(x, y + h - 1, bl);
    set(x + w - 1, y + h - 1, br);

    for (int i = 1; i < w - 1; ++i) {
        set(x + i, y, hc);
        set(x + i, y + h - 1, hc);
    }

    for (int i = 1; i < h - 1; ++i) {
        set(x, y + i, vc);
        set(x + w - 1, y + i, vc);
    }

    if (!title.empty()) {
        int title_x = x + 2;
        int max_title = w - 4;
        if (max_title > 0) {
            render_text_at(backend, title_x, y, max_title,
                           title, Color::Default, Color::Default,
                           true, false, false, false);
        }
    }
}

inline void render_button(AnsiBackend& backend, const VNode& node, int focused_node_id, int node_id) {
    int x = node.layout.x, y = node.layout.y, w = node.layout.w;
    std::string label = prop_string(node, "label");
    Color fg = prop_color(node, "color");
    Color bg = prop_color(node, "bg");
    bool disabled = prop_bool(node, "disabled");

    bool focused = (node_id == focused_node_id && node.focusable && !disabled);

    if (focused) {
        fg = Color::Black;
        bg = Color::White;
    } else if (disabled) {
        fg = Color::BrightBlack;
    }

    std::string display = "[" + label + "]";
    render_text_at(backend, x, y, w, display, fg, bg, false, false, false, disabled);
}

inline void render_input_node(AnsiBackend& backend, const VNode& node, int focused_node_id, int node_id) {
    int x = node.layout.x, y = node.layout.y, w = node.layout.w;
    std::string display = prop_string(node, "display");
    std::string placeholder = prop_string(node, "placeholder");
    Color fg = prop_color(node, "color");

    bool focused = (node_id == focused_node_id && node.focusable);

    std::string text_to_show = display.empty() ? placeholder : display;
    bool is_placeholder = display.empty();

    Color text_fg = is_placeholder ? Color::BrightBlack : fg;

    // Fill background
    for (int i = 0; i < w; ++i) {
        Cell cell;
        cell.ch = ' ';
        cell.bg = focused ? Color::BrightBlack : Color::Default;
        backend.set_cell(x + i, y, cell);
    }

    render_text_at(backend, x, y, w, text_to_show, text_fg,
                   focused ? Color::BrightBlack : Color::Default,
                   false, false, false, false);

    if (focused) {
        // Draw cursor at end of text
        int cursor_x = x + static_cast<int>(detail::utf8_display_width(display));
        if (cursor_x < x + w) {
            Cell cursor_cell = backend.get_cell(cursor_x, y);
            cursor_cell.bg = Color::White;
            cursor_cell.fg = Color::Black;
            if (cursor_cell.ch == 0) cursor_cell.ch = ' ';
            backend.set_cell(cursor_x, y, cursor_cell);
        }
    }
}

inline void render_node(AnsiBackend& backend, const VNode& node,
                        int focused_node_id, int& node_counter) {
    int my_id = node_counter++;

    if (node.type == "text") {
        std::string content = prop_string(node, "content");
        Color fg = prop_color(node, "color");
        Color bg = prop_color(node, "bg");
        bool bold      = prop_bool(node, "bold");
        bool italic    = prop_bool(node, "italic");
        bool underline = prop_bool(node, "underline");
        bool dim       = prop_bool(node, "dim");

        // Multi-line text support
        int line_y = node.layout.y;
        std::size_t pos = 0;
        while (pos <= content.size()) {
            std::size_t newline = content.find('\n', pos);
            std::string line = (newline == std::string::npos)
                ? content.substr(pos)
                : content.substr(pos, newline - pos);
            render_text_at(backend, node.layout.x, line_y, node.layout.w,
                           line, fg, bg, bold, italic, underline, dim);
            if (newline == std::string::npos) break;
            pos = newline + 1;
            ++line_y;
        }
        return;
    }

    if (node.type == "border") {
        render_border(backend, node);
        for (const auto& child : node.children) {
            render_node(backend, child, focused_node_id, node_counter);
        }
        return;
    }

    if (node.type == "button") {
        render_button(backend, node, focused_node_id, my_id);
        return;
    }

    if (node.type == "input") {
        render_input_node(backend, node, focused_node_id, my_id);
        return;
    }

    // vbox / hbox / spacer — just recurse
    for (const auto& child : node.children) {
        render_node(backend, child, focused_node_id, node_counter);
    }
}

// Collect focusable node indices in DFS order
inline void collect_focusable(const VNode& node, std::vector<int>& result, int& counter) {
    int my_id = counter++;
    if (node.focusable) result.push_back(my_id);
    for (const auto& child : node.children) {
        collect_focusable(child, result, counter);
    }
}

} // namespace detail

} // namespace viu
