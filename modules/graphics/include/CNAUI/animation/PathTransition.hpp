// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Transition.hpp"
#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::animation
{
    /// Moves the center of a node along the outline of a shape, through translateX and translateY.
    class PathTransition final : public Transition
    {
    public:
        enum class OrientationType
        {
            NONE,
            ORTHOGONAL_TO_TANGENT ///< the node turns with the path
        };
        using ShapePtr = std::shared_ptr<scene::shape::Shape>;
        explicit PathTransition(util::Duration duration = util::Duration(400), ShapePtr path = nullptr, scene::NodePtr node = nullptr);
        /// Without one, the node of the transition around this one is used.
        CNAUI_PROPERTY(scene::NodePtr, Node, node)
        CNAUI_PROPERTY(util::Duration, Duration, duration)
        /// It need not be in a scene.
        CNAUI_PROPERTY(ShapePtr, Path, path)
        CNAUI_PROPERTY(OrientationType, Orientation, orientation)

    protected:
        void prepare() override;
        void interpolate(double fraction) override;

    private:
        struct Segment
        {
            geometry::Point2D from, to;
            double end; ///< length of the path up to here
        };
        css::OwnedProperty<scene::NodePtr> node_;
        css::OwnedProperty<util::Duration> duration_;
        css::OwnedProperty<ShapePtr> path_;
        css::OwnedProperty<OrientationType> orientation_;
        scene::NodePtr target_;
        std::vector<Segment> segments_;
    };
}
