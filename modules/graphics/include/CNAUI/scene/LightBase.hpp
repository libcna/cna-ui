// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <vector>

#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::scene
{
    /// A light of a 3D scene. It lights the shapes of its scene or sub-scene, or only those within its scope and not
    /// within its exclusion scope: the nearest of a shape and its parents that is in either decides
    /// (tools/javafx-probes/LightScopeLab). It lights whether or not it is visible, and has no bounds. A shape takes
    /// every ambient light and the first three other lights that reach it, in the order of the scene graph
    /// (LightCountLab); once a scene has any light, the light from the eye of the camera is gone.
    class LightBase : public Node
    {
    public:
        CNAUI_PROPERTY(paint::Color, Color, color)
        CNAUI_BOOL_PROPERTY(LightOn, lightOn)
        [[nodiscard]] collections::ObservableList<NodePtr>& getScope() { return scope_; }
        [[nodiscard]] const collections::ObservableList<NodePtr>& getScope() const { return scope_; }
        [[nodiscard]] collections::ObservableList<NodePtr>& getExclusionScope() { return exclusionScope_; }
        [[nodiscard]] const collections::ObservableList<NodePtr>& getExclusionScope() const { return exclusionScope_; }
        /// Whether this light reaches @p node, by the scopes.
        [[nodiscard]] bool reaches(const Node& node) const;
        /// Its own bounds are empty, but in its parent it takes a box of 1 that ends at its place, as in JavaFX 21
        /// (tools/javafx-probes/TetraBoundsLab), which moves the middle of a group that holds it.
        [[nodiscard]] Bounds transformedBounds(const transform::Matrix& matrix) const override;

    protected:
        explicit LightBase(paint::Color color);
        [[nodiscard]] Bounds computeLayoutBounds() const override { return {}; }

    private:
        css::OwnedProperty<paint::Color> color_;
        css::OwnedProperty<bool> lightOn_;
        collections::ObservableList<NodePtr> scope_, exclusionScope_;
        std::vector<util::ScopedSubscription> watches_;
    };

    /// Light from everywhere: the diffuse colour of a shape times its colour, without highlights.
    class AmbientLight : public LightBase
    {
    public:
        AmbientLight() : AmbientLight(paint::Color::WHITE) {}
        explicit AmbientLight(paint::Color color) : LightBase(color) {}
        [[nodiscard]] std::string_view getTypeSelector() const override { return "AmbientLight"; }
    };

    /// Light from its origin, weaker by 1 / (constant + linear d + quadratic d²) at a distance d, and none beyond
    /// maxRange. JavaFX 21's defaults (LightLab): 1, 0, 0 and no limit.
    class PointLight : public LightBase
    {
    public:
        PointLight() : PointLight(paint::Color::WHITE) {}
        explicit PointLight(paint::Color color);
        CNAUI_PROPERTY(double, MaxRange, maxRange)
        CNAUI_PROPERTY(double, ConstantAttenuation, constantAttenuation)
        CNAUI_PROPERTY(double, LinearAttenuation, linearAttenuation)
        CNAUI_PROPERTY(double, QuadraticAttenuation, quadraticAttenuation)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "PointLight"; }

    private:
        css::OwnedProperty<double> maxRange_, constantAttenuation_, linearAttenuation_, quadraticAttenuation_;
    };

    /// A point light in a cone along its direction: full within innerAngle of it, none beyond outerAngle, and between
    /// ((cos a - cos outer) / (cos inner - cos outer)) ^ falloff, as measured (LightLab). Defaults: (0, 0, 1), 0, 30, 1.
    class SpotLight : public PointLight
    {
    public:
        SpotLight() : SpotLight(paint::Color::WHITE) {}
        explicit SpotLight(paint::Color color);
        CNAUI_PROPERTY(geometry::Point3D, Direction, direction)
        CNAUI_PROPERTY(double, InnerAngle, innerAngle)
        CNAUI_PROPERTY(double, OuterAngle, outerAngle)
        CNAUI_PROPERTY(double, Falloff, falloff)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "SpotLight"; }

    private:
        css::OwnedProperty<geometry::Point3D> direction_;
        css::OwnedProperty<double> innerAngle_, outerAngle_, falloff_;
    };

    /// Light from far away along its direction, the same everywhere. Default direction: (0, 0, 1).
    class DirectionalLight : public LightBase
    {
    public:
        DirectionalLight() : DirectionalLight(paint::Color::WHITE) {}
        explicit DirectionalLight(paint::Color color);
        CNAUI_PROPERTY(geometry::Point3D, Direction, direction)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "DirectionalLight"; }

    private:
        css::OwnedProperty<geometry::Point3D> direction_;
    };
}
