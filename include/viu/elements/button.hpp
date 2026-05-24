#pragma once

#include "../core/vnode.hpp"
#include <string>
#include <functional>

namespace viu {

struct ButtonProps {
    std::string label;
    std::function<void()> on_press;
    Color color   = Color::Default;
    Color bg      = Color::Default;
    bool disabled = false;
};

[[nodiscard]] inline VNode button(ButtonProps props) {
    VNode node;
    node.type = "button";
    node.props["label"]    = props.label;
    node.props["color"]    = props.color;
    node.props["bg"]       = props.bg;
    node.props["disabled"] = props.disabled;
    if (props.on_press) {
        node.props["on_press"] = props.on_press;
    }
    node.focusable   = !props.disabled;
    return node;
}

} // namespace viu
