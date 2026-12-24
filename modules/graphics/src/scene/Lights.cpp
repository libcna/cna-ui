// SPDX-License-Identifier: MIT
#include "CNAUI/scene/LightBase.hpp"
#include "CNAUI/scene/Parent.hpp"

#include <algorithm>
#include <limits>

namespace cnaui::scene
{
    LightBase::LightBase(paint::Color color) : color_(this, "color", color, [this] { requestRepaint(); }), lightOn_(this, "lightOn", true, [this] { requestRepaint(); })
    {
        watches_.emplace_back(scope_.subscribe([this] { requestRepaint(); }));
        watches_.emplace_back(exclusionScope_.subscribe([this] { requestRepaint(); }));
    }

    bool LightBase::reaches(const Node& node) const
    {
        const auto holds = [](const collections::ObservableList<NodePtr>& list, const Node* n) {
            return std::ranges::any_of(list, [n](const NodePtr& p) { return p.get() == n; });
        };
        for (const Node* at = &node; at != nullptr; at = at->getParent())
        {
            if (holds(exclusionScope_, at))
                return false;
            if (holds(scope_, at))
                return true;
        }
        return scope_.isEmpty();
    }

    Node::Bounds LightBase::transformedBounds(const transform::Matrix& matrix) const
    {
        const geometry::Point3D at = matrix.transform(geometry::Point3D(0, 0, 0));
        return {at.getX() - 1, at.getY() - 1, at.getZ() - 1, 1, 1, 1};
    }

    PointLight::PointLight(paint::Color color)
        : LightBase(color), maxRange_(this, "maxRange", std::numeric_limits<double>::infinity(), [this] { requestRepaint(); }),
          constantAttenuation_(this, "constantAttenuation", 1.0, [this] { requestRepaint(); }), linearAttenuation_(this, "linearAttenuation", 0.0, [this] { requestRepaint(); }),
          quadraticAttenuation_(this, "quadraticAttenuation", 0.0, [this] { requestRepaint(); })
    {
    }

    SpotLight::SpotLight(paint::Color color)
        : PointLight(color), direction_(this, "direction", geometry::Point3D(0, 0, 1), [this] { requestRepaint(); }), innerAngle_(this, "innerAngle", 0.0, [this] { requestRepaint(); }),
          outerAngle_(this, "outerAngle", 30.0, [this] { requestRepaint(); }), falloff_(this, "falloff", 1.0, [this] { requestRepaint(); })
    {
    }

    DirectionalLight::DirectionalLight(paint::Color color) : LightBase(color), direction_(this, "direction", geometry::Point3D(0, 0, 1), [this] { requestRepaint(); }) {}
}
