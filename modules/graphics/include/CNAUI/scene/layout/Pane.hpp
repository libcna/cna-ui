// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <concepts>
#include <optional>
#include <string>

#include "CNAUI/scene/layout/Region.hpp"

namespace cnaui::scene::layout
{
    /// A node given to the static constraint functions, either by reference or as a pointer:
    /// `HBox::setHgrow(field, Priority::ALWAYS)`.
    class NodeRef
    {
    public:
        NodeRef(Node& node) : node_(node) {} // NOLINT(google-explicit-constructor)
        template <std::derived_from<Node> T>
        NodeRef(const std::shared_ptr<T>& node) : node_(*node) // NOLINT(google-explicit-constructor)
        {
        }
        [[nodiscard]] Node& operator*() const { return node_; }
        [[nodiscard]] Node* operator->() const { return &node_; }

    private:
        Node& node_;
    };

    namespace detail_layout
    {
        /// Constraints of a child are stored in its properties, as in JavaFX.
        void setConstraint(Node& node, const char* key, std::any value);
        template <typename T>
        [[nodiscard]] std::optional<T> constraint(const Node& node, const char* key)
        {
            const auto it = node.getProperties().find(key);
            const T* value = it == node.getProperties().end() ? nullptr : std::any_cast<T>(&it->second);
            return value != nullptr ? std::optional<T>(*value) : std::nullopt;
        }
    }

    /// A region with public children. It does not position them, but gives resizable ones their
    /// preferred size.
    class Pane : public Region
    {
    public:
        Pane() = default;
        explicit Pane(std::vector<NodePtr> children) { getChildren().addAll(std::move(children)); }
        template <typename... Children>
            requires(sizeof...(Children) >= 1 && (std::convertible_to<Children, NodePtr> && ...))
        explicit Pane(Children... children) : Pane(std::vector<NodePtr>{std::move(children)...})
        {
        }
        using Region::getChildren;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Pane"; }
    };

/// The usual constructors of a layout pane. The class needs a default constructor of its own.
#define CNAUI_PANE_CONSTRUCTORS(Name)                                                             \
    explicit Name(std::vector<NodePtr> children) : Name() { getChildren().addAll(std::move(children)); } \
    template <typename... Children>                                                               \
        requires(sizeof...(Children) >= 1 && (std::convertible_to<Children, NodePtr> && ...))     \
    explicit Name(Children... children) : Name(std::vector<NodePtr>{std::move(children)...})      \
    {                                                                                             \
    }                                                                                             \
    [[nodiscard]] std::string_view getTypeSelector() const override { return #Name; }
}
