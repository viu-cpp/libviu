# libviu

Header-only C++23 runtime for the Viu declarative TUI framework.

## Requirements

- C++23 compiler (GCC 13+ or Clang 17+)
- CMake 3.25+
- POSIX-compatible OS (Linux, macOS)
- No external dependencies — only STL and POSIX

## Integration

### FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(libviu
    GIT_REPOSITORY https://github.com/viu-cpp/libviu
    GIT_TAG        main
)
FetchContent_MakeAvailable(libviu)
target_link_libraries(myapp PRIVATE viu::viu)
```

### System install

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --install build
```

```cmake
find_package(viu REQUIRED)
target_link_libraries(myapp PRIVATE viu::viu)
```

## Hello World

```cpp
#include <viu/viu.hpp>

struct Hello : viu::Component {
    viu::VNode render() override {
        return viu::border(viu::BorderStyle::Rounded,
            viu::vbox({.padding = 1}, {
                viu::text("Hello, Viu!", {.bold = true, .color = viu::Color::Green}),
                viu::text("Press Ctrl+C to exit"),
            })
        );
    }
};

int main() {
    viu::App(std::make_unique<Hello>())
        .fps(60)
        .alt_screen(true)
        .run();
}
```

## Counter example

```cpp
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
                    viu::button({.label = "-", .on_press = [this]{ decrement(); }}),
                    viu::text(std::format("{}", count)),
                    viu::button({.label = "+", .on_press = [this]{ increment(); }}),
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
```

## License

GNU AGPL 3.0
