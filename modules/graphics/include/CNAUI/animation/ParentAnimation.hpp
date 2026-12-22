// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Transition.hpp"
#include "CNAUI/collections/ObservableList.hpp"

namespace cnaui::animation
{
    /// @internal What SequentialTransition and ParallelTransition have in common.
    class ParentAnimation : public Transition
    {
    public:
        using AnimationPtr = std::shared_ptr<Animation>;
        ~ParentAnimation() override;
        /// The node of children that have none of their own.
        CNAUI_PROPERTY(scene::NodePtr, Node, node)
        /// They cannot be played on their own. An animation inside itself throws std::invalid_argument.
        [[nodiscard]] collections::ObservableList<AnimationPtr>& getChildren() { return children_; }

    protected:
        ParentAnimation(bool sequential, scene::NodePtr node, std::vector<AnimationPtr> children);
        void prepare() override;
        void interpolate(double) override {}
        void showTime(double time) override;
        void passTime(double from, double to, Edge edge) override;
        void statusChanged() override;

    private:
        /// A child and the time in which it runs.
        struct Part
        {
            AnimationPtr child;
            double begin, end;
            bool prepared = false;
            bool ended = false; ///< at its end in this cycle, and not yet reported
        };
        void childrenChanged();
        void updateDuration();
        void updateParts();
        void startChild(Part& part, bool atEnd);
        [[nodiscard]] bool contains(const Animation& other) const;

        bool sequential_;
        css::OwnedProperty<scene::NodePtr> node_;
        collections::ObservableList<AnimationPtr> children_;
        std::vector<AnimationPtr> adopted_;
        std::vector<Part> parts_;
        std::vector<util::ScopedSubscription> watches_;
        util::ScopedSubscription changes_;
    };
}
