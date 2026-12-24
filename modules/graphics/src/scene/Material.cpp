// SPDX-License-Identifier: MIT
#include "CNAUI/scene/paint/PhongMaterial.hpp"

#include <format>

#include "CNAUI/detail/JavaFormat.hpp"

namespace cnaui::scene::paint
{
    PhongMaterial::PhongMaterial(std::optional<Color> diffuseColor) : PhongMaterial(diffuseColor, nullptr, nullptr, nullptr, nullptr) {}

    PhongMaterial::PhongMaterial(std::optional<Color> diffuseColor, std::shared_ptr<image::Image> diffuseMap, std::shared_ptr<image::Image> specularMap,
                                 std::shared_ptr<image::Image> bumpMap, std::shared_ptr<image::Image> selfIlluminationMap)
        : diffuseColor_(this, "diffuseColor", diffuseColor, [this] { changed(); }), specularColor_(this, "specularColor", std::nullopt, [this] { changed(); }),
          specularPower_(this, "specularPower", 32.0, [this] { changed(); }), diffuseMap_(this, "diffuseMap", std::move(diffuseMap), [this] { changed(); }),
          specularMap_(this, "specularMap", std::move(specularMap), [this] { changed(); }), bumpMap_(this, "bumpMap", std::move(bumpMap), [this] { changed(); }),
          selfIlluminationMap_(this, "selfIlluminationMap", std::move(selfIlluminationMap), [this] { changed(); })
    {
    }

    void PhongMaterial::changed() { fireInvalidation(); }

    std::string PhongMaterial::toString() const
    {
        const auto color = [](const std::optional<Color>& c) { return c ? c->toString() : std::string("null"); };
        const auto image = [](const std::shared_ptr<image::Image>& i) { return i ? std::format("Image@{}", static_cast<const void*>(i.get())) : std::string("null"); };
        return "PhongMaterial[diffuseColor=" + color(getDiffuseColor()) + ", specularColor=" + color(getSpecularColor()) + ", specularPower=" + cnaui::detail::javaText(getSpecularPower()) +
               ", diffuseMap=" + image(getDiffuseMap()) + ", specularMap=" + image(getSpecularMap()) + ", bumpMap=" + image(getBumpMap()) +
               ", selfIlluminationMap=" + image(getSelfIlluminationMap()) + "]";
    }
}
