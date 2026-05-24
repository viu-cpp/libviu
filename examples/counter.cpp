#include <viu/viu.hpp>
#include <format>

struct Counter : viu::Component {
    std::string title;
    int count = 0;

    explicit Counter(std::string t) : title(std::move(t)) {}

    void increment() { count++; invalidate(); }
    void decrement() { count--; invalidate(); }

    viu::VNode render() override {
        return viu::border(viu::BorderStyle::Rounded, title,
            viu::vbox({.padding = 1}, {
                viu::text(title, {.bold = true, .color = viu::Color::Green}),
                viu::hbox({.gap = 1}, {
                    viu::button({
                        .label    = "-",
                        .on_press = [this]{ decrement(); },
                    }),
                    viu::text(std::format("{}", count)),
                    viu::button({
                        .label    = "+",
                        .on_press = [this]{ increment(); },
                    }),
                }),
                count > 10
                    ? viu::text("Too many!", {.color = viu::Color::Red})
                    : viu::spacer(),
            })
        );
    }
};

int main() {
    viu::App(std::make_unique<Counter>("Counter"))
        .fps(60)
        .mouse(true)
        .alt_screen(true)
        .run();
}
