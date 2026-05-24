#pragma once

#include "../core/vnode.hpp"
#include <algorithm>
#include <string>

namespace viu {

namespace detail {

inline int utf8_display_width(const std::string& s) {
    int width = 0;
    std::size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        char32_t cp = 0;
        int bytes = 0;
        if (c < 0x80) { cp = c; bytes = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; bytes = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; bytes = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; bytes = 4; }
        else { ++i; ++width; continue; }

        for (int b = 1; b < bytes && i + b < s.size(); ++b) {
            cp = (cp << 6) | (static_cast<unsigned char>(s[i + b]) & 0x3F);
        }
        i += bytes;

        // Wide characters (CJK, fullwidth)
        if ((cp >= 0x1100 && cp <= 0x115F) ||
            (cp >= 0x2E80 && cp <= 0x303E) ||
            (cp >= 0x3040 && cp <= 0xA4CF) ||
            (cp >= 0xA960 && cp <= 0xA97F) ||
            (cp >= 0xAC00 && cp <= 0xD7FF) ||
            (cp >= 0xF900 && cp <= 0xFAFF) ||
            (cp >= 0xFE10 && cp <= 0xFE1F) ||
            (cp >= 0xFE30 && cp <= 0xFE6F) ||
            (cp >= 0xFF01 && cp <= 0xFF60) ||
            (cp >= 0xFFE0 && cp <= 0xFFE6)) {
            width += 2;
        } else if (cp >= 0x20) {
            width += 1;
        }
    }
    return width;
}

inline std::pair<int,int> measure_text(const std::string& content) {
    int max_w = 0, lines = 1, cur_w = 0;
    for (std::size_t i = 0; i < content.size(); ) {
        unsigned char c = static_cast<unsigned char>(content[i]);
        if (c == '\n') {
            max_w = std::max(max_w, cur_w);
            cur_w = 0;
            ++lines;
            ++i;
        } else {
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

            if ((cp >= 0x1100 && cp <= 0x115F) ||
                (cp >= 0x2E80 && cp <= 0xA4CF) ||
                (cp >= 0xAC00 && cp <= 0xD7FF) ||
                (cp >= 0xF900 && cp <= 0xFAFF) ||
                (cp >= 0xFF01 && cp <= 0xFF60)) {
                cur_w += 2;
            } else if (cp >= 0x20) {
                cur_w += 1;
            }
        }
    }
    max_w = std::max(max_w, cur_w);
    return {max_w, lines};
}

} // namespace detail

} // namespace viu
