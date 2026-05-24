#pragma once

#include "core/component.hpp"
#include "core/scheduler.hpp"
#include "backend/terminal.hpp"
#include "backend/ansi.hpp"
#include "backend/input_reader.hpp"
#include "backend/renderer.hpp"
#include "layout/flexbox.hpp"

#include <memory>
#include <chrono>
#include <thread>
#include <atomic>
#include <vector>
#include <functional>

namespace viu {

class App {
public:
    explicit App(std::unique_ptr<Component> root)
        : root_(std::move(root)) {
        root_->set_invalidate_callback([this]() {
            scheduler_.mark_dirty();
        });
    }

    App& fps(int target) { target_fps_ = target; return *this; }
    App& mouse(bool enable) { mouse_enabled_ = enable; return *this; }
    App& alt_screen(bool enable) { alt_screen_ = enable; return *this; }

    void quit() {
        running_.store(false, std::memory_order_release);
    }

    void run() {
        detail::Terminal term;
        detail::AnsiBackend backend;
        InputReader input;

        if (alt_screen_) backend.enter_alt_screen();
        backend.hide_cursor();
        backend.clear();

        if (mouse_enabled_) backend.enable_mouse();

        auto frame_dur = std::chrono::microseconds(1000000 / target_fps_);

        VNode current_tree;
        int focused_index = 0;
        std::vector<int> focusable_ids;

        auto do_layout_render = [&]() {
            auto [cols, rows] = backend.size();
            VNode tree = root_->render();
            root_->mark_clean();
            detail::layout_node(tree, {0, 0, cols, rows});

            int counter = 0;
            focusable_ids.clear();
            detail::collect_focusable(tree, focusable_ids, counter);
            if (focused_index >= static_cast<int>(focusable_ids.size())) {
                focused_index = focusable_ids.empty() ? 0 : static_cast<int>(focusable_ids.size()) - 1;
            }

            int focused_id = focusable_ids.empty() ? -1 : focusable_ids[focused_index];

            backend.begin_frame();
            int nc = 0;
            detail::render_node(backend, tree, focused_id, nc);
            backend.end_frame();

            current_tree = std::move(tree);
        };

        do_layout_render();

        running_.store(true, std::memory_order_release);

        while (running_.load(std::memory_order_acquire)) {
            auto frame_start = std::chrono::steady_clock::now();

            if (term.sigterm_pending()) break;

            if (term.sigwinch_pending()) {
                backend.update_size();
                backend.resize_buffers();
                backend.clear();
                scheduler_.mark_dirty();
            }

            while (auto ev = input.poll(0)) {
                handle_event(*ev, current_tree, focused_index, focusable_ids);
                if (!running_.load(std::memory_order_acquire)) break;
            }

            if (root_->is_dirty() || scheduler_.is_dirty()) {
                scheduler_.flush();
                do_layout_render();
            }

            auto elapsed = std::chrono::steady_clock::now() - frame_start;
            if (elapsed < frame_dur) {
                std::this_thread::sleep_for(frame_dur - elapsed);
            }
        }

        if (mouse_enabled_) backend.disable_mouse();
        backend.show_cursor();
        if (alt_screen_) backend.leave_alt_screen();
    }

private:
    void handle_event(const Event& ev, VNode& tree,
                      int& focused_index,
                      const std::vector<int>& focusable_ids) {
        std::visit([&](const auto& e) {
            using T = std::decay_t<decltype(e)>;
            if constexpr (std::is_same_v<T, KeyEvent>) {
                handle_key(e, tree, focused_index, focusable_ids);
            } else if constexpr (std::is_same_v<T, MouseEvent>) {
                handle_mouse(e, tree);
            }
        }, ev);
    }

    // Find node by DFS index and return pointer
    static VNode* find_node_by_id(VNode& root, int target, int& counter) {
        int my_id = counter++;
        if (my_id == target) return &root;
        for (auto& child : root.children) {
            auto* found = find_node_by_id(child, target, counter);
            if (found) return found;
        }
        return nullptr;
    }

    void handle_key(const KeyEvent& e, VNode& tree,
                    int& focused_index,
                    const std::vector<int>& focusable_ids) {
        if (e.key == KeyEvent::Key::CtrlC || e.key == KeyEvent::Key::CtrlD) {
            quit();
            return;
        }

        if (e.key == KeyEvent::Key::Tab) {
            if (!focusable_ids.empty()) {
                if (e.shift) {
                    focused_index = (focused_index - 1 + static_cast<int>(focusable_ids.size()))
                                    % static_cast<int>(focusable_ids.size());
                } else {
                    focused_index = (focused_index + 1) % static_cast<int>(focusable_ids.size());
                }
                scheduler_.mark_dirty();
            }
            return;
        }

        if (focusable_ids.empty()) return;
        int focused_id = focusable_ids[focused_index];

        int counter = 0;
        VNode* focused_node = find_node_by_id(tree, focused_id, counter);
        if (!focused_node) return;

        if (focused_node->type == "button") {
            if (e.key == KeyEvent::Key::Enter || (e.key == KeyEvent::Key::Char && e.ch == ' ')) {
                if (auto it = focused_node->props.find("on_press"); it != focused_node->props.end()) {
                    if (std::holds_alternative<std::function<void()>>(it->second)) {
                        std::get<std::function<void()>>(it->second)();
                        return;
                    }
                }
            }
        }

        if (focused_node->type == "input") {
            handle_input_key(e, *focused_node);
        }
    }

    void handle_input_key(const KeyEvent& e, VNode& node) {
        // Recover value pointer
        int lo = 0, hi = 0;
        if (auto it = node.props.find("value_ptr_lo"); it != node.props.end())
            if (std::holds_alternative<int>(it->second)) lo = std::get<int>(it->second);
        if (auto it = node.props.find("value_ptr_hi"); it != node.props.end())
            if (std::holds_alternative<int>(it->second)) hi = std::get<int>(it->second);

        uintptr_t addr = (static_cast<uintptr_t>(static_cast<unsigned>(hi)) << 32)
                       | static_cast<uintptr_t>(static_cast<unsigned>(lo));
        if (addr == 0) return;

        std::string* value = reinterpret_cast<std::string*>(addr);
        int max_len = 0;
        if (auto it = node.props.find("max_len"); it != node.props.end())
            if (std::holds_alternative<int>(it->second)) max_len = std::get<int>(it->second);

        bool changed = false;

        if (e.key == KeyEvent::Key::Backspace) {
            if (!value->empty()) {
                // Remove last UTF-8 character
                auto it = value->end();
                --it;
                while (it != value->begin() && (*it & 0xC0) == 0x80) --it;
                value->erase(it, value->end());
                changed = true;
            }
        } else if (e.key == KeyEvent::Key::Enter) {
            if (auto it2 = node.props.find("on_submit"); it2 != node.props.end()) {
                if (std::holds_alternative<std::function<void(std::string)>>(it2->second)) {
                    std::get<std::function<void(std::string)>>(it2->second)(*value);
                }
            }
        } else if (e.key == KeyEvent::Key::Char && e.ch >= 0x20 && !e.ctrl && !e.alt) {
            if (max_len == 0 || static_cast<int>(value->size()) < max_len) {
                // Append UTF-8 encoded character
                char32_t cp = e.ch;
                if (cp < 0x80) {
                    *value += static_cast<char>(cp);
                } else if (cp < 0x800) {
                    *value += static_cast<char>(0xC0 | (cp >> 6));
                    *value += static_cast<char>(0x80 | (cp & 0x3F));
                } else if (cp < 0x10000) {
                    *value += static_cast<char>(0xE0 | (cp >> 12));
                    *value += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    *value += static_cast<char>(0x80 | (cp & 0x3F));
                } else {
                    *value += static_cast<char>(0xF0 | (cp >> 18));
                    *value += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
                    *value += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    *value += static_cast<char>(0x80 | (cp & 0x3F));
                }
                changed = true;
            }
        }

        if (changed) {
            if (auto it2 = node.props.find("on_change"); it2 != node.props.end()) {
                if (std::holds_alternative<std::function<void(std::string)>>(it2->second)) {
                    std::get<std::function<void(std::string)>>(it2->second)(*value);
                }
            }
            scheduler_.mark_dirty();
        }
    }

    void handle_mouse(const MouseEvent& e, VNode& tree) {
        if (e.action != MouseEvent::Action::Press) return;

        // Find node at (e.x, e.y) and fire on_press if button
        std::function<void(VNode&)> hit_test = [&](VNode& node) {
            if (e.x >= node.layout.x && e.x < node.layout.x + node.layout.w &&
                e.y >= node.layout.y && e.y < node.layout.y + node.layout.h) {
                if (node.type == "button") {
                    if (auto it = node.props.find("on_press"); it != node.props.end()) {
                        if (std::holds_alternative<std::function<void()>>(it->second)) {
                            std::get<std::function<void()>>(it->second)();
                            return;
                        }
                    }
                }
            }
            for (auto& child : node.children) hit_test(child);
        };
        hit_test(tree);
    }

    std::unique_ptr<Component> root_;
    detail::Scheduler scheduler_;
    std::atomic<bool> running_{false};
    int target_fps_     = 60;
    bool mouse_enabled_ = false;
    bool alt_screen_    = true;
};

} // namespace viu
