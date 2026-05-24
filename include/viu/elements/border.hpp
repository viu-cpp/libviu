#pragma once

#include "../core/vnode.hpp"
#include <string>

namespace viu {

struct BorderStyle {
    char32_t top_left     = U'+';
    char32_t top_right    = U'+';
    char32_t bottom_left  = U'+';
    char32_t bottom_right = U'+';
    char32_t horizontal   = U'-';
    char32_t vertical     = U'|';
    char32_t left         = U'|';
    char32_t right        = U'|';
    char32_t top          = U'-';
    char32_t bottom       = U'-';

    static BorderStyle None;
    static BorderStyle Single;
    static BorderStyle Double;
    static BorderStyle Rounded;
    static BorderStyle Heavy;
    static BorderStyle Dashed;
};

inline BorderStyle BorderStyle::None = {
    U' ', U' ', U' ', U' ',
    U' ', U' ', U' ', U' ', U' ', U' '
};

inline BorderStyle BorderStyle::Single = {
    U'┌', U'┐', U'└', U'┘',
    U'─', U'│',
    U'│', U'│', U'─', U'─'
};

inline BorderStyle BorderStyle::Double = {
    U'╔', U'╗', U'╚', U'╝',
    U'═', U'║',
    U'║', U'║', U'═', U'═'
};

inline BorderStyle BorderStyle::Rounded = {
    U'╭', U'╮', U'╰', U'╯',
    U'─', U'│',
    U'│', U'│', U'─', U'─'
};

inline BorderStyle BorderStyle::Heavy = {
    U'┏', U'┓', U'┗', U'┛',
    U'━', U'┃',
    U'┃', U'┃', U'━', U'━'
};

inline BorderStyle BorderStyle::Dashed = {
    U'+', U'+', U'+', U'+',
    U'╌', U'╎',
    U'╎', U'╎', U'╌', U'╌'
};

[[nodiscard]] inline VNode border(BorderStyle style, VNode child) {
    VNode node;
    node.type = "border";
    node.props["tl"]  = static_cast<int>(style.top_left);
    node.props["tr"]  = static_cast<int>(style.top_right);
    node.props["bl"]  = static_cast<int>(style.bottom_left);
    node.props["br"]  = static_cast<int>(style.bottom_right);
    node.props["h"]   = static_cast<int>(style.horizontal);
    node.props["v"]   = static_cast<int>(style.vertical);
    node.children.push_back(std::move(child));
    return node;
}

[[nodiscard]] inline VNode border(BorderStyle style, std::string title, VNode child) {
    VNode node = border(style, std::move(child));
    node.props["title"] = std::move(title);
    return node;
}

} // namespace viu
