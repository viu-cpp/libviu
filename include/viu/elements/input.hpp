#pragma once

#include "../core/vnode.hpp"
#include <string>
#include <functional>

namespace viu {

struct InputProps {
    std::string* value = nullptr;
    std::string placeholder;
    std::function<void(std::string)> on_change;
    std::function<void(std::string)> on_submit;
    bool password  = false;
    int  max_len   = 0;
    Color color    = Color::Default;
};

[[nodiscard]] inline VNode input(InputProps props) {
    VNode node;
    node.type = "input";

    std::string display = props.value ? *props.value : "";
    if (props.password && !display.empty()) {
        display = std::string(display.size(), '*');
    }

    node.props["display"]     = display;
    node.props["placeholder"] = props.placeholder;
    node.props["password"]    = props.password;
    node.props["max_len"]     = props.max_len;
    node.props["color"]       = props.color;

    if (props.on_change) node.props["on_change"] = props.on_change;
    if (props.on_submit) node.props["on_submit"] = props.on_submit;

    // Store raw pointer as int pair (low/high 32 bits)
    // We use a workaround: store value pointer address encoded as string
    if (props.value) {
        uintptr_t addr = reinterpret_cast<uintptr_t>(props.value);
        node.props["value_ptr_lo"] = static_cast<int>(addr & 0xFFFFFFFF);
        node.props["value_ptr_hi"] = static_cast<int>((addr >> 32) & 0xFFFFFFFF);
    }

    node.focusable = true;
    return node;
}

} // namespace viu
