#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <variant>
#include <functional>
#include <cstdint>
#include <any>

namespace viu {

struct Color {
    enum class Kind { Default, Named, Rgb, Indexed };

    Kind kind = Kind::Default;
    uint8_t r = 0, g = 0, b = 0;
    uint8_t index = 0;
    int named_index = -1;

    static Color rgb(uint8_t r, uint8_t g, uint8_t b) {
        Color c;
        c.kind = Kind::Rgb;
        c.r = r; c.g = g; c.b = b;
        return c;
    }

    static Color indexed(uint8_t idx) {
        Color c;
        c.kind = Kind::Indexed;
        c.index = idx;
        return c;
    }

    bool operator==(const Color&) const = default;

    static const Color Default;
    static const Color Black;
    static const Color Red;
    static const Color Green;
    static const Color Yellow;
    static const Color Blue;
    static const Color Magenta;
    static const Color Cyan;
    static const Color White;
    static const Color BrightBlack;
    static const Color BrightRed;
    static const Color BrightGreen;
    static const Color BrightYellow;
    static const Color BrightBlue;
    static const Color BrightMagenta;
    static const Color BrightCyan;
    static const Color BrightWhite;
};

inline const Color Color::Default   = Color{};
inline const Color Color::Black      = []{ Color c; c.kind = Kind::Named; c.named_index = 30; return c; }();
inline const Color Color::Red        = []{ Color c; c.kind = Kind::Named; c.named_index = 31; return c; }();
inline const Color Color::Green      = []{ Color c; c.kind = Kind::Named; c.named_index = 32; return c; }();
inline const Color Color::Yellow     = []{ Color c; c.kind = Kind::Named; c.named_index = 33; return c; }();
inline const Color Color::Blue       = []{ Color c; c.kind = Kind::Named; c.named_index = 34; return c; }();
inline const Color Color::Magenta    = []{ Color c; c.kind = Kind::Named; c.named_index = 35; return c; }();
inline const Color Color::Cyan       = []{ Color c; c.kind = Kind::Named; c.named_index = 36; return c; }();
inline const Color Color::White      = []{ Color c; c.kind = Kind::Named; c.named_index = 37; return c; }();
inline const Color Color::BrightBlack   = []{ Color c; c.kind = Kind::Named; c.named_index = 90; return c; }();
inline const Color Color::BrightRed     = []{ Color c; c.kind = Kind::Named; c.named_index = 91; return c; }();
inline const Color Color::BrightGreen   = []{ Color c; c.kind = Kind::Named; c.named_index = 92; return c; }();
inline const Color Color::BrightYellow  = []{ Color c; c.kind = Kind::Named; c.named_index = 93; return c; }();
inline const Color Color::BrightBlue    = []{ Color c; c.kind = Kind::Named; c.named_index = 94; return c; }();
inline const Color Color::BrightMagenta = []{ Color c; c.kind = Kind::Named; c.named_index = 95; return c; }();
inline const Color Color::BrightCyan    = []{ Color c; c.kind = Kind::Named; c.named_index = 96; return c; }();
inline const Color Color::BrightWhite   = []{ Color c; c.kind = Kind::Named; c.named_index = 97; return c; }();

using Value = std::variant<
    std::monostate,
    bool,
    int,
    float,
    std::string,
    Color,
    std::function<void()>,
    std::function<void(std::string)>
>;

struct VNode {
    std::string type;
    std::unordered_map<std::string, Value> props;
    std::vector<VNode> children;
    std::string key;
    std::size_t state_hash = 0;

    struct LayoutInfo {
        int x = 0, y = 0, w = 0, h = 0;
    } layout;

    bool focusable = false;
    int focus_order = -1;
};

} // namespace viu
