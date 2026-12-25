// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Node.hpp"

namespace cnaui::scene
{
    /// Base class of all nodes with children.
    ///
    /// A node has at most one parent. Adding it to another one removes it from the first; adding it
    /// twice to the same one, or below itself, throws std::invalid_argument.
    class Parent : public Node
    {
    public:
        ~Parent() override;

        [[nodiscard]] const collections::ObservableList<NodePtr>& getChildrenUnmodifiable() const { return children_; }
        /// Adds CHILDREN, a std::vector<NodePtr>.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;
        /// Style sheets for this node and everything below: file paths, `file:` URLs or
        /// `data:text/css,...` with the text itself.
        [[nodiscard]] collections::ObservableList<std::string>& getStylesheets() { return stylesheets_; }
        [[nodiscard]] const collections::ObservableList<std::string>& getStylesheets() const { return stylesheets_; }

        /// A style sheet with the default look of this kind of node, below all others; empty: none.
        [[nodiscard]] virtual std::string getUserAgentStylesheet() const { return {}; }

        /// Asks for a new layout of this node and its ancestors before the next frame.
        virtual void requestLayout();
        CNAUI_READ_ONLY_BOOL_PROPERTY(NeedsLayout, needsLayout)
        /// Performs the pending layout of this subtree.
        void layout();

        [[nodiscard]] double minWidth(double height) const override { return cached(minWidth_, height, [&] { return computeMinWidth(height); }); }
        [[nodiscard]] double minHeight(double width) const override { return cached(minHeight_, width, [&] { return computeMinHeight(width); }); }
        [[nodiscard]] double prefWidth(double height) const override { return cached(prefWidth_, height, [&] { return computePrefWidth(height); }); }
        [[nodiscard]] double prefHeight(double width) const override { return cached(prefHeight_, width, [&] { return computePrefHeight(width); }); }
        [[nodiscard]] double getBaselineOffset() const override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Parent"; }

        [[nodiscard]] bool blocksMouse() const override { return isFocusTraversable(); }
        using Node::contains;
        /// True on any child.
        [[nodiscard]] bool contains(double x, double y) const override;
        [[nodiscard]] Node* pickLocal(Point2D local) override;
        [[nodiscard]] const std::vector<NodePtr>& childNodes() const override { return children_.asVector(); }

    protected:
        Parent();
        [[nodiscard]] collections::ObservableList<NodePtr>& getChildren() { return children_; }
        [[nodiscard]] const collections::ObservableList<NodePtr>& getChildren() const { return children_; }
        /// The children that take part in the layout.
        [[nodiscard]] std::vector<Node*> getManagedChildren() const;

        /// Asks for a new layout of the parent only.
        void requestParentLayout()
        {
            if (auto* parent = getParent(); parent != nullptr && !parent->isPerformingLayout())
                parent->requestLayout();
        }
        void setNeedsLayout(bool value) { needsLayout_.set(value); }
        /// Places the children. The base class gives resizable ones their preferred size.
        virtual void layoutChildren();
        [[nodiscard]] virtual double computeMinWidth(double height) const { return prefWidth(height); }
        [[nodiscard]] virtual double computeMinHeight(double width) const { return prefHeight(width); }
        [[nodiscard]] virtual double computePrefWidth(double height) const;
        [[nodiscard]] virtual double computePrefHeight(double width) const;
        [[nodiscard]] Bounds computeLayoutBounds() const override { return childBounds(); }
        [[nodiscard]] Bounds computeContentBounds() const override { return childBounds(); }

    public:
        /// Around the children as they are seen, not around the box of all of them.
        [[nodiscard]] Bounds transformedBounds(const transform::Matrix& matrix) const override;
        /// @internal The SubScene whose root this is; nullptr for any other parent.
        [[nodiscard]] Node* getSubSceneHost() const { return subSceneHost_; }
        /// @internal What the parent paints itself under its children (a region its background and border).
        virtual void paintUnder(detail::Painter& painter) const { (void)painter; }
        /// @internal What the parent paints itself over its children (the grid lines of a grid pane).
        virtual void paintOver(detail::Painter& painter) const { (void)painter; }
        /// @internal Whether paintUnder() or paintOver() paints anything.
        [[nodiscard]] virtual bool paintsItself() const { return false; }

    protected:
        [[nodiscard]] Bounds childBounds() const;
        [[nodiscard]] bool isPerformingLayout() const { return performingLayout_; }
        /// Called after children were added or removed.
        virtual void childrenChanged() {}
        /// Called when a child changed its size by itself.
        virtual void childLayoutBoundsChanged() { requestLayout(); }

        void paint(detail::Painter& painter) const override
        {
            paintUnder(painter);
            paintChildren(painter);
            paintOver(painter);
        }
        void paintChildren(detail::Painter& painter) const;
        [[nodiscard]] bool paintsOverlapping() const override;
        void setSceneInternal(Scene* scene) override;
        void updateDisabled() override;

    private:
        friend class Node;
        friend class Scene;
        friend class SubScene;
        friend class SpaceRenderer;
        class ChildList final : public collections::ObservableList<NodePtr>
        {
        public:
            explicit ChildList(Parent& owner) : owner_(owner) {}

        protected:
            void onProposedChange(const std::vector<NodePtr>& items, int from, int to) override;
            void onChanged(Change& change) override;

        private:
            Parent& owner_;
        };
        struct Size
        {
            double argument = 0, value = 0;
            bool valid = false;
        };
        template <typename Compute>
        double cached(Size& size, double argument, Compute compute) const
        {
            if (!size.valid || size.argument != argument)
            {
                const double value = compute();
                size = {argument, value, true};
            }
            return size.value;
        }
        [[nodiscard]] std::vector<Node*> paintOrder() const;
        void markBranchForLayout();

        ChildList children_;
        collections::ObservableList<std::string> stylesheets_;
        css::OwnedProperty<bool> needsLayout_;
        bool layoutBelow_ = false;
        bool performingLayout_ = false;
        Node* subSceneHost_ = nullptr;
        mutable Size minWidth_, minHeight_, prefWidth_, prefHeight_;
    };
}
