#pragma once

#include "vnode.hpp"
#include <vector>
#include <string>
#include <functional>

namespace viu {

namespace detail {

enum class PatchKind { Insert, Update, Remove, Replace };

struct Patch {
    PatchKind kind;
    std::vector<int> path;
    VNode node;
};

inline bool props_equal(const std::unordered_map<std::string, Value>& a,
                        const std::unordered_map<std::string, Value>& b) {
    if (a.size() != b.size()) return false;
    for (const auto& [k, v] : a) {
        auto it = b.find(k);
        if (it == b.end()) return false;
        // functions are never equal (always re-apply)
        if (std::holds_alternative<std::function<void()>>(v)) continue;
        if (std::holds_alternative<std::function<void(std::string)>>(v)) continue;
        if (v.index() != it->second.index()) return false;
        if (std::holds_alternative<bool>(v) && std::get<bool>(v) != std::get<bool>(it->second)) return false;
        if (std::holds_alternative<int>(v) && std::get<int>(v) != std::get<int>(it->second)) return false;
        if (std::holds_alternative<float>(v) && std::get<float>(v) != std::get<float>(it->second)) return false;
        if (std::holds_alternative<std::string>(v) && std::get<std::string>(v) != std::get<std::string>(it->second)) return false;
        if (std::holds_alternative<Color>(v) && std::get<Color>(v) != std::get<Color>(it->second)) return false;
    }
    return true;
}

inline void diff_impl(const VNode& old_node, const VNode& new_node,
                      std::vector<Patch>& patches,
                      std::vector<int> path) {
    if (old_node.type != new_node.type || old_node.key != new_node.key) {
        patches.push_back({PatchKind::Replace, path, new_node});
        return;
    }

    if (!props_equal(old_node.props, new_node.props) || old_node.state_hash != new_node.state_hash) {
        VNode update_node = new_node;
        update_node.children = {};
        patches.push_back({PatchKind::Update, path, update_node});
    }

    std::size_t old_count = old_node.children.size();
    std::size_t new_count = new_node.children.size();
    std::size_t common = std::min(old_count, new_count);

    for (std::size_t i = 0; i < common; ++i) {
        auto child_path = path;
        child_path.push_back(static_cast<int>(i));
        diff_impl(old_node.children[i], new_node.children[i], patches, child_path);
    }

    for (std::size_t i = common; i < new_count; ++i) {
        auto child_path = path;
        child_path.push_back(static_cast<int>(i));
        patches.push_back({PatchKind::Insert, child_path, new_node.children[i]});
    }

    for (std::size_t i = common; i < old_count; ++i) {
        auto child_path = path;
        child_path.push_back(static_cast<int>(i));
        patches.push_back({PatchKind::Remove, child_path, {}});
    }
}

[[nodiscard]] inline std::vector<Patch> diff(const VNode& old_tree, const VNode& new_tree) {
    std::vector<Patch> patches;
    diff_impl(old_tree, new_tree, patches, {});
    return patches;
}

} // namespace detail

} // namespace viu
