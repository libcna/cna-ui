// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>

#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/paint/Color.hpp"
#include "CNAUI/scene/paint/Material.hpp"

namespace cnaui::scene::paint
{
    /// A material lit by Phong's model: a diffuse colour, an optional specular colour and power, and maps that vary them
    /// over the surface. The defaults of JavaFX 21 (tools/javafx-probes/MaterialLab): white, no specular colour, a
    /// specular power of 32, no maps.
    class PhongMaterial : public Material
    {
    public:
        PhongMaterial() : PhongMaterial(Color::WHITE) {}
        explicit PhongMaterial(std::optional<Color> diffuseColor);
        PhongMaterial(std::optional<Color> diffuseColor, std::shared_ptr<image::Image> diffuseMap, std::shared_ptr<image::Image> specularMap,
                      std::shared_ptr<image::Image> bumpMap, std::shared_ptr<image::Image> selfIlluminationMap);

        /// No colour (null in JavaFX) is allowed.
        CNAUI_PROPERTY(std::optional<Color>, DiffuseColor, diffuseColor)
        CNAUI_PROPERTY(std::optional<Color>, SpecularColor, specularColor)
        CNAUI_PROPERTY(double, SpecularPower, specularPower)
        CNAUI_PROPERTY(std::shared_ptr<image::Image>, DiffuseMap, diffuseMap)
        CNAUI_PROPERTY(std::shared_ptr<image::Image>, SpecularMap, specularMap)
        CNAUI_PROPERTY(std::shared_ptr<image::Image>, BumpMap, bumpMap)
        CNAUI_PROPERTY(std::shared_ptr<image::Image>, SelfIlluminationMap, selfIlluminationMap)
        /// As JavaFX writes it: PhongMaterial[diffuseColor=0xffffffff, specularColor=null, specularPower=32.0, ...].
        [[nodiscard]] std::string toString() const;

    private:
        void changed();
        css::OwnedProperty<std::optional<Color>> diffuseColor_, specularColor_;
        css::OwnedProperty<double> specularPower_;
        css::OwnedProperty<std::shared_ptr<image::Image>> diffuseMap_, specularMap_, bumpMap_, selfIlluminationMap_;
    };
}
