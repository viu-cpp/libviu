#pragma once

#include "../core/vnode.hpp"
#include "../layout/flexbox.hpp"
#include <string>
#include <vector>

namespace viu {

struct TextProps {
    bool bold        = false;
    bool italic      = false;
    bool underline   = false;
    bool dim         = false;
    Color color      = Color::Default;
    Color bg         = Color::Default;
};

[[nodiscard]] inline VNode vbox(FlexProps props, std::vector<VNode> children) {
    VNode node;
    node.type = "vbox";
    node.props["direction"] = 1; // Column
    node.props["gap"]       = props.gap;
    node.props["padding"]   = props.padding;
    node.props["align"]     = static_cast<int>(props.align_items);
    node.props["justify"]   = static_cast<int>(props.justify);
    node.children = std::move(children);
    return node;
}

[[nodiscard]] inline VNode hbox(FlexProps props, std::vector<VNode> children) {
    VNode node;
    node.type = "hbox";
    node.props["direction"] = 0; // Row
    node.props["gap"]       = props.gap;
    node.props["padding"]   = props.padding;
    node.props["align"]     = static_cast<int>(props.align_items);
    node.props["justify"]   = static_cast<int>(props.justify);
    node.children = std::move(children);
    return node;
}

[[nodiscard]] inline VNode text(std::string content, TextProps props = {}) {
    VNode node;
    node.type = "text";
    node.props["content"]   = std::move(content);
    node.props["color"]     = props.color;
    node.props["bg"]        = props.bg;
    node.props["bold"]      = props.bold;
    node.props["italic"]    = props.italic;
    node.props["underline"] = props.underline;
    node.props["dim"]       = props.dim;
    return node;
}

[[nodiscard]] inline VNode spacer(int size = 1) {
    VNode node;
    node.type = "spacer";
    node.props["size"] = size;
    return node;
}

} // namespace viu
