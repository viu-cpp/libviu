#pragma once

#include "../core/vnode.hpp"
#include "measure.hpp"
#include <vector>
#include <string>
#include <algorithm>

namespace viu {

struct Rect { int x, y, w, h; };

struct FlexProps {
    enum class Direction { Row, Column };
    enum class Align { Start, Center, End, Stretch };

    Direction direction = Direction::Column;
    Align align_items   = Align::Start;
    Align justify       = Align::Start;
    int gap             = 0;
    int padding         = 0;
};

namespace detail {

struct ChildMeasure {
    int min_w, min_h;
    bool flex_grow;
};

inline std::pair<int,int> intrinsic_size(const VNode& node, int max_w, int max_h);

inline std::pair<int,int> intrinsic_size(const VNode& node, int max_w, int max_h) {
    int pad = 0;
    if (auto it = node.props.find("padding"); it != node.props.end()) {
        if (std::holds_alternative<int>(it->second)) pad = std::get<int>(it->second);
    }

    if (node.type == "text") {
        std::string content;
        if (auto it = node.props.find("content"); it != node.props.end()) {
            if (std::holds_alternative<std::string>(it->second))
                content = std::get<std::string>(it->second);
        }
        auto [w, h] = measure_text(content);
        return {w, h};
    }

    if (node.type == "spacer") {
        int sz = 1;
        if (auto it = node.props.find("size"); it != node.props.end()) {
            if (std::holds_alternative<int>(it->second)) sz = std::get<int>(it->second);
        }
        return {sz, sz};
    }

    if (node.type == "button") {
        std::string label;
        if (auto it = node.props.find("label"); it != node.props.end()) {
            if (std::holds_alternative<std::string>(it->second))
                label = std::get<std::string>(it->second);
        }
        return {static_cast<int>(label.size()) + 2, 1};
    }

    if (node.type == "input") {
        int max_len = 20;
        if (auto it = node.props.find("max_len"); it != node.props.end()) {
            if (std::holds_alternative<int>(it->second)) {
                int ml = std::get<int>(it->second);
                if (ml > 0) max_len = ml;
            }
        }
        return {max_len, 1};
    }

    if (node.type == "border") {
        if (!node.children.empty()) {
            auto [cw, ch] = intrinsic_size(node.children[0], max_w - 2, max_h - 2);
            std::string title;
            if (auto it = node.props.find("title"); it != node.props.end()) {
                if (std::holds_alternative<std::string>(it->second))
                    title = std::get<std::string>(it->second);
            }
            int min_w = title.empty() ? 2 : static_cast<int>(title.size()) + 4;
            return {std::max(cw + 2, min_w), ch + 2};
        }
        return {2, 2};
    }

    // vbox / hbox
    FlexProps::Direction dir = FlexProps::Direction::Column;
    if (node.type == "hbox") dir = FlexProps::Direction::Row;

    int gap = 0;
    if (auto it = node.props.find("gap"); it != node.props.end()) {
        if (std::holds_alternative<int>(it->second)) gap = std::get<int>(it->second);
    }

    int total_w = 0, total_h = 0;
    bool first = true;

    for (const auto& child : node.children) {
        auto [cw, ch] = intrinsic_size(child, max_w, max_h);
        if (dir == FlexProps::Direction::Column) {
            total_w = std::max(total_w, cw);
            total_h += ch + (first ? 0 : gap);
        } else {
            total_w += cw + (first ? 0 : gap);
            total_h = std::max(total_h, ch);
        }
        first = false;
    }

    int extra = pad * 2;
    return {total_w + extra, total_h + extra};
}

inline void layout_node(VNode& node, Rect bounds) {
    node.layout.x = bounds.x;
    node.layout.y = bounds.y;
    node.layout.w = bounds.w;
    node.layout.h = bounds.h;

    if (node.type == "text" || node.type == "spacer" ||
        node.type == "button" || node.type == "input") {
        return;
    }

    if (node.type == "border") {
        if (!node.children.empty()) {
            layout_node(node.children[0], {bounds.x + 1, bounds.y + 1,
                                           std::max(0, bounds.w - 2),
                                           std::max(0, bounds.h - 2)});
        }
        return;
    }

    FlexProps::Direction dir = FlexProps::Direction::Column;
    if (node.type == "hbox") dir = FlexProps::Direction::Row;

    int pad = 0;
    if (auto it = node.props.find("padding"); it != node.props.end()) {
        if (std::holds_alternative<int>(it->second)) pad = std::get<int>(it->second);
    }
    int gap = 0;
    if (auto it = node.props.find("gap"); it != node.props.end()) {
        if (std::holds_alternative<int>(it->second)) gap = std::get<int>(it->second);
    }

    int inner_x = bounds.x + pad;
    int inner_y = bounds.y + pad;
    int inner_w = std::max(0, bounds.w - pad * 2);
    int inner_h = std::max(0, bounds.h - pad * 2);

    int n = static_cast<int>(node.children.size());
    if (n == 0) return;

    std::vector<int> sizes(n);
    int total_gap = gap * (n - 1);

    if (dir == FlexProps::Direction::Column) {
        int avail = inner_h - total_gap;
        int fixed_total = 0;
        for (const auto& child : node.children) {
            auto [cw, ch] = intrinsic_size(child, inner_w, avail);
            (void)cw;
            fixed_total += ch;
        }
        int idx = 0;
        for (const auto& child : node.children) {
            auto [cw, ch] = intrinsic_size(child, inner_w, avail);
            (void)cw;
            sizes[idx++] = ch;
        }
        (void)fixed_total;

        int cur_y = inner_y;
        for (int i = 0; i < n; ++i) {
            int child_h = sizes[i];
            layout_node(node.children[i], {inner_x, cur_y, inner_w, child_h});
            cur_y += child_h + gap;
        }
    } else {
        // Row
        int avail = inner_w - total_gap;
        int idx = 0;
        for (const auto& child : node.children) {
            auto [cw, ch] = intrinsic_size(child, avail, inner_h);
            (void)ch;
            sizes[idx++] = cw;
        }
        int cur_x = inner_x;
        for (int i = 0; i < n; ++i) {
            int child_w = sizes[i];
            layout_node(node.children[i], {cur_x, inner_y, child_w, inner_h});
            cur_x += child_w + gap;
        }
    }
}

} // namespace detail

} // namespace viu
