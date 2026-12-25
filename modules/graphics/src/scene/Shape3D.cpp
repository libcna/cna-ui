// SPDX-License-Identifier: MIT
#include "CNAUI/scene/shape/Shape3D.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <cmath>
#include <limits>
#include <optional>
#include <numbers>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/detail/render/Projection.hpp"
#include "CNAUI/scene/LightBase.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/SubScene.hpp"
#include "CNAUI/scene/paint/PhongMaterial.hpp"
#include "CNAUI/scene/shape/Box.hpp"
#include "CNAUI/scene/shape/Cylinder.hpp"
#include "CNAUI/scene/shape/MeshView.hpp"
#include "CNAUI/scene/shape/Sphere.hpp"

namespace cnaui::scene::shape
{
    namespace
    {
        using transform::Matrix;

        struct Vec
        {
            double x = 0, y = 0, z = 0;
            Vec operator+(const Vec& o) const { return {x + o.x, y + o.y, z + o.z}; }
            Vec operator-(const Vec& o) const { return {x - o.x, y - o.y, z - o.z}; }
            Vec operator*(double f) const { return {x * f, y * f, z * f}; }
            [[nodiscard]] double dot(const Vec& o) const { return x * o.x + y * o.y + z * o.z; }
            [[nodiscard]] Vec cross(const Vec& o) const { return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x}; }
            [[nodiscard]] double length() const { return std::hypot(x, y, z); }
            [[nodiscard]] Vec unit() const
            {
                const double l = length();
                return l > 0 ? *this * (1 / l) : Vec{};
            }
        };

        Vec of(const geometry::Point3D& p) { return {p.getX(), p.getY(), p.getZ()}; }
        Vec transformed(const Matrix& m, const Vec& p) { return of(m.transform(geometry::Point3D(p.x, p.y, p.z))); }

        /// Turns normals as the inverse transpose of the matrix does, up to their length.
        /// The 3×3 part of a shape's transform to the scene, which turns and stretches the frame JavaFX lights a face in.
        struct Frame
        {
            std::array<double, 9> m{};
            explicit Frame(const Matrix& t) : m{t.getMxx(), t.getMxy(), t.getMxz(), t.getMyx(), t.getMyy(), t.getMyz(), t.getMzx(), t.getMzy(), t.getMzz()} {}
            [[nodiscard]] Vec transposed(const Vec& v) const
            {
                return {m[0] * v.x + m[3] * v.y + m[6] * v.z, m[1] * v.x + m[4] * v.y + m[7] * v.z, m[2] * v.x + m[5] * v.y + m[8] * v.z};
            }
        };

        const detail::TexturePtr& white()
        {
            static const detail::TexturePtr texture = std::make_shared<detail::TextureSource>(1, 1, std::vector<detail::Pixel>{0xffffffffU});
            return texture;
        }

        std::uint32_t byte(double v) { return static_cast<std::uint32_t>(std::lround(std::clamp(v, 0.0, 1.0) * 255)); }

        /// Appends a triangle so that it faces @p outward: counter-clockwise on the screen when seen from there.
        void addTriangle(detail::MeshGeometry& g, const detail::MeshVertex& a, detail::MeshVertex b, detail::MeshVertex c, const Vec& outward)
        {
            const Vec pa{a.x, a.y, a.z}, pb{b.x, b.y, b.z}, pc{c.x, c.y, c.z};
            const Vec face = (pb - pa).cross(pc - pa);
            if (face.length() == 0)
                return;
            if (face.dot(outward) < 0)
                std::swap(b, c);
            for (const auto& v : {a, b, c})
            {
                g.vertices.push_back(v);
                g.triangles.push_back(static_cast<std::uint32_t>(g.vertices.size() - 1));
            }
        }

        detail::MeshVertex vertex(const Vec& p, const Vec& n, double u, double v)
        {
            return {static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z), static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z),
                    static_cast<float>(u), static_cast<float>(v)};
        }
    }

    // ---- Shape3D --------------------------------------------------------------------------------

    Shape3D::Shape3D()
        : material_(this, "material", nullptr,
                    [this] {
                        materialWatch_ = getMaterial() ? util::ScopedSubscription(getMaterial()->subscribe([this] { requestRepaint(); })) : util::ScopedSubscription();
                        requestRepaint();
                    }),
          drawMode_(this, "drawMode", shape::DrawMode::FILL, [this] { requestRepaint(); }), cullFace_(this, "cullFace", shape::CullFace::BACK, [this] { requestRepaint(); })
    {
    }

    std::vector<const LightBase*> Shape3D::lightsBelow(const Node& root)
    {
        std::vector<const LightBase*> lights;
        const auto walk = [&](const auto& self, const Node& node) -> void {
            if (const auto* light = dynamic_cast<const LightBase*>(&node))
                lights.push_back(light);
            if (const auto* parent = dynamic_cast<const Parent*>(&node))
                for (const auto& child : parent->getChildrenUnmodifiable())
                    self(self, *child);
        };
        walk(walk, root);
        return lights;
    }

    void Shape3D::meshChanged()
    {
        geometryChanged();
        requestRepaint();
    }

    void Shape3D::paint(detail::Painter& painter) const
    {
        // Through the camera of the scene or sub-scene it is in, whose depth runs from -max / 2 to max / 2.
        const Node* top = this;
        while (top->getParent() != nullptr)
            top = top->getParent();
        double width = 0, height = 0;
        const Camera* camera = nullptr;
        const auto* root = dynamic_cast<const Parent*>(top);
        if (const auto* sub = root != nullptr ? dynamic_cast<const SubScene*>(root->getSubSceneHost()) : nullptr)
        {
            width = sub->getWidth();
            height = sub->getHeight();
            camera = sub->getCamera().get();
        }
        else if (const Scene* scene = getScene())
        {
            width = scene->getWidth();
            height = scene->getHeight();
            camera = scene->getCamera().get();
        }
        const auto eye = detail::eyeOf(camera, width, height);
        SpaceTarget target;
        target.view = painter.addFlatView(std::max(width, height) / 2);
        target.toScene = getLocalToSceneTransform();
        target.eye = eye.position;
        target.lookDirection = eye.look;
        const auto lights = lightsBelow(*top);
        target.lights = &lights;
        drawInSpace(painter, target);
    }

    void Shape3D::drawInSpace(detail::Painter& painter, const SpaceTarget& target) const
    {
        const detail::MeshGeometry* geometry = meshGeometry();
        if (geometry == nullptr || geometry->triangles.empty() || target.view < 0)
            return;
        static const paint::PhongMaterial standard; // what a shape without a material is drawn with: white
        const auto* phong = dynamic_cast<const paint::PhongMaterial*>(getMaterial().get());
        const paint::PhongMaterial& material = phong != nullptr ? *phong : standard;
        // No diffuse colour: nothing is drawn, as in JavaFX (DefaultLightLab).
        const paint::Color diffuse = material.getDiffuseColor().value_or(paint::Color::TRANSPARENT);
        const auto textureOf = [](const std::shared_ptr<image::Image>& image) { return image && image->texture() ? image->texture() : detail::TexturePtr(); };
        const detail::TexturePtr diffuseMap = textureOf(material.getDiffuseMap()), specularMap = textureOf(material.getSpecularMap()),
                                 glowMap = textureOf(material.getSelfIlluminationMap()), bumpMap = textureOf(material.getBumpMap());
        const detail::TexturePtr& texture = diffuseMap ? diffuseMap : white();
        // A highlight needs a specular colour or map; with only a map, the map is the colour.
        const std::optional<paint::Color> specular = material.getSpecularColor() ? material.getSpecularColor()
                                                     : specularMap ? std::optional<paint::Color>(paint::Color::WHITE)
                                                                   : std::nullopt;
        const double power = material.getSpecularPower();
        const Frame frame(target.toScene);
        const Vec eye = of(target.eye), look = of(target.lookDirection);
        const bool lines = getDrawMode() == shape::DrawMode::LINE;

        // The lights that reach this shape: every ambient one and the first three others (LightCountLab); without any
        // light in the scene a white point light at the eye (DefaultLightLab).
        struct Lamp
        {
            enum Kind { Ambient, Point, Spot, Directional } kind = Point;
            Vec color{1, 1, 1}, position, direction;
            double constant = 1, linear = 0, quadratic = 0, range = std::numeric_limits<double>::infinity(), cosInner = 1, cosOuter = -1, falloff = 1;
        };
        std::vector<Lamp> lamps;
        if (target.lights == nullptr || target.lights->empty())
            lamps.push_back({Lamp::Point, {1, 1, 1}, eye, {}});
        else
        {
            int others = 0;
            for (const LightBase* light : *target.lights)
            {
                if (!light->isLightOn() || !light->reaches(*this))
                    continue;
                Lamp lamp;
                const paint::Color c = light->getColor();
                lamp.color = {c.getRed(), c.getGreen(), c.getBlue()};
                const Matrix where = light->getLocalToSceneTransform();
                lamp.position = of(where.transform(geometry::Point3D(0, 0, 0)));
                if (dynamic_cast<const AmbientLight*>(light) != nullptr)
                    lamp.kind = Lamp::Ambient;
                else if (others == 3)
                    continue;
                else
                {
                    ++others;
                    if (const auto* d = dynamic_cast<const DirectionalLight*>(light))
                    {
                        lamp.kind = Lamp::Directional;
                        lamp.direction = of(where.deltaTransform(d->getDirection())).unit();
                    }
                    else if (const auto* p = dynamic_cast<const PointLight*>(light))
                    {
                        lamp.constant = p->getConstantAttenuation();
                        lamp.linear = p->getLinearAttenuation();
                        lamp.quadratic = p->getQuadraticAttenuation();
                        lamp.range = p->getMaxRange();
                        if (const auto* spot = dynamic_cast<const SpotLight*>(light))
                        {
                            lamp.kind = Lamp::Spot;
                            lamp.direction = of(where.deltaTransform(spot->getDirection())).unit();
                            lamp.cosInner = std::cos(spot->getInnerAngle() * std::numbers::pi / 180);
                            lamp.cosOuter = std::cos(spot->getOuterAngle() * std::numbers::pi / 180);
                            lamp.falloff = spot->getFalloff();
                        }
                    }
                }
                lamps.push_back(lamp);
            }
        }

        // Where the renderer lights shapes itself, per pixel by the same formulas, the shape goes to it whole (decision 19).
        if (painter.litMeshes() && !lines)
        {
            detail::MeshDraw draw;
            if (auto owner = geometryOwner())
                draw.mesh = std::shared_ptr<const detail::MeshGeometry>(std::move(owner), geometry);
            else
                draw.mesh = std::make_shared<const detail::MeshGeometry>(*geometry);
            const auto matrix4 = [](const Matrix& m) {
                return detail::Matrix4{{m.getMxx(), m.getMxy(), m.getMxz(), m.getTx(), m.getMyx(), m.getMyy(), m.getMyz(), m.getTy(), m.getMzx(), m.getMzy(), m.getMzz(),
                                        m.getTz(), 0, 0, 0, 1}};
            };
            const auto floats = [](const Vec& v) { return std::array<float, 3>{static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)}; };
            draw.toView = matrix4(target.toView);
            draw.toScene = matrix4(target.toScene);
            draw.diffuse = {static_cast<float>(diffuse.getRed()), static_cast<float>(diffuse.getGreen()), static_cast<float>(diffuse.getBlue()),
                            static_cast<float>(diffuse.getOpacity())};
            if (specular)
                draw.specular = {static_cast<float>(specular->getRed()), static_cast<float>(specular->getGreen()), static_cast<float>(specular->getBlue())};
            draw.power = static_cast<float>(power);
            draw.diffuseMap = diffuseMap;
            draw.specularMap = specularMap;
            draw.glowMap = glowMap;
            draw.bumpMap = bumpMap;
            Vec ambient;
            for (const Lamp& lamp : lamps)
            {
                if (lamp.kind == Lamp::Ambient)
                {
                    ambient = ambient + lamp.color;
                    continue;
                }
                detail::MeshLamp m;
                m.kind = lamp.kind == Lamp::Directional ? detail::MeshLamp::Kind::Directional
                         : lamp.kind == Lamp::Spot      ? detail::MeshLamp::Kind::Spot
                                                        : detail::MeshLamp::Kind::Point;
                m.color = floats(lamp.color);
                m.position = floats(lamp.position);
                m.direction = floats(lamp.direction);
                m.constant = static_cast<float>(lamp.constant);
                m.linear = static_cast<float>(lamp.linear);
                m.quadratic = static_cast<float>(lamp.quadratic);
                m.range = std::isfinite(lamp.range) ? static_cast<float>(lamp.range) : -1.0f;
                m.cosInner = static_cast<float>(lamp.cosInner);
                m.cosOuter = static_cast<float>(lamp.cosOuter);
                m.falloff = static_cast<float>(lamp.falloff);
                draw.lamps.push_back(m);
            }
            draw.ambient = floats(ambient);
            draw.eye = floats(eye);
            draw.cull = getCullFace() == shape::CullFace::NONE    ? detail::MeshDraw::Cull::None
                        : getCullFace() == shape::CullFace::FRONT ? detail::MeshDraw::Cull::Front
                                                                  : detail::MeshDraw::Cull::Back;
            painter.drawMesh(std::move(draw), target.view, target.depthTest);
            return;
        }

        struct Lit
        {
            detail::Vertex3D base, highlight, glow;
        };
        struct Terms
        {
            Vec diffuse, shine;
        };
        // JavaFX's formulas (LightLab): Lambert's diffuse light and Phong's (R·V)^power highlight, weaker by the
        // attenuation of point and spot lights, none beyond their range, and within the cone of a spot light.
        // A specular map raises the power by the brightness of its texel (SpecularMapLab: power × (0.299 r + 0.587 g
        // + 0.114 b) of the premultiplied texel); per corner, the texel at the corner. Its colour is applied per pixel.
        const auto powerAt = [&](const detail::MeshVertex& v) {
            if (!specularMap || specularMap->width() <= 0 || specularMap->height() <= 0)
                return power;
            const auto wrap = [](double t, int size) {
                const int i = static_cast<int>(std::floor(t * size));
                return ((i % size) + size) % size;
            };
            const detail::Pixel texel = specularMap->pixels()[static_cast<std::size_t>(wrap(v.v, specularMap->height())) * static_cast<std::size_t>(specularMap->width()) +
                                                               static_cast<std::size_t>(wrap(v.u, specularMap->width()))];
            return power * (0.299 * (texel & 255) + 0.587 * ((texel >> 8) & 255) + 0.114 * ((texel >> 16) & 255)) / 255;
        };
        const auto terms = [&](const detail::MeshVertex& v) {
            // As measured in JavaFX 21 (ScaledNormalLab, ScaledNormal2Lab, ScaledNormal3Lab): a face is lit in its frame (its
            // normal and two directions in its plane) taken to the scene by the shape's transform M. The vectors to the eye
            // and to a point or spot light are taken into that frame, by M^T, and made unit there; the direction of a
            // directional light is taken in by M^T and not made unit again, so that a shape scaled by 2 is twice as bright
            // under it, also when scaled evenly. Then Phong's terms in the frame: n.l, and (2 (n.l) n - l).e. Turned or moved
            // alone, a shape is lit as usual.
            const Vec p = transformed(target.toScene, {v.x, v.y, v.z}), n = Vec{v.nx, v.ny, v.nz}.unit();
            const Vec toEye = frame.transposed((eye - p).unit()).unit();
            const double alongEye = n.dot(toEye);
            const double shininess = powerAt(v);
            Terms t;
            for (const Lamp& lamp : lamps)
            {
                if (lamp.kind == Lamp::Ambient)
                {
                    t.diffuse = t.diffuse + lamp.color;
                    continue;
                }
                Vec toLight;
                double strength = 1;
                if (lamp.kind == Lamp::Directional)
                    toLight = lamp.direction * -1;
                else
                {
                    const Vec apart = lamp.position - p;
                    const double distance = apart.length();
                    if (distance > lamp.range)
                        continue;
                    toLight = apart.unit();
                    const double weakening = lamp.constant + lamp.linear * distance + lamp.quadratic * distance * distance;
                    strength = weakening > 0 ? 1 / weakening : 0;
                    if (lamp.kind == Lamp::Spot)
                    {
                        const double cosA = (toLight * -1).dot(lamp.direction);
                        const double cone = lamp.cosInner > lamp.cosOuter ? std::clamp((cosA - lamp.cosOuter) / (lamp.cosInner - lamp.cosOuter), 0.0, 1.0) : (cosA >= lamp.cosOuter ? 1.0 : 0.0);
                        strength *= std::pow(cone, lamp.falloff);
                    }
                }
                toLight = lamp.kind == Lamp::Directional ? frame.transposed(toLight) : frame.transposed(toLight).unit();
                const double lambert = n.dot(toLight);
                if (lambert <= 0 || strength <= 0)
                    continue;
                t.diffuse = t.diffuse + lamp.color * (lambert * strength);
                if (specular)
                {
                    const double reflected = 2 * lambert * alongEye - toLight.dot(toEye);
                    t.shine = t.shine + lamp.color * (strength * std::pow(std::max(0.0, reflected), shininess));
                }
            }
            return t;
        };
        const auto light = [&](const detail::MeshVertex& v) {
            const Vec local{v.x, v.y, v.z};
            const Terms t = terms(v);
            const Vec at = transformed(target.toView, local);
            const double alpha = diffuse.getOpacity();
            const Vec lit{std::min(1.0, diffuse.getRed() * t.diffuse.x), std::min(1.0, diffuse.getGreen() * t.diffuse.y), std::min(1.0, diffuse.getBlue() * t.diffuse.z)};
            const Vec shine = specular ? Vec{specular->getRed() * t.shine.x, specular->getGreen() * t.shine.y, specular->getBlue() * t.shine.z} : Vec{};
            Lit result;
            result.base = {static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z), v.u, v.v,
                           detail::packPixel(byte(lit.x * alpha), byte(lit.y * alpha), byte(lit.z * alpha), byte(alpha))};
            result.highlight = result.base;
            result.highlight.color = detail::packPixel(byte(shine.x), byte(shine.y), byte(shine.z), 255);
            if (!specularMap)
                result.highlight.u = result.highlight.v = 0.5f;
            result.glow = result.base;
            result.glow.color = 0xffffffffU;
            if (lines) // lines have no further passes
                result.base.color = detail::packPixel(byte((lit.x + shine.x) * alpha), byte((lit.y + shine.y) * alpha), byte((lit.z + shine.z) * alpha), byte(alpha));
            return result;
        };
        const auto highlightOf = [](const Terms& t) { return std::max({t.shine.x, t.shine.y, t.shine.z}); };

        const auto& vertices = geometry->vertices;
        const auto& triangles = geometry->triangles;
        std::vector<Lit> grid;
        // The added passes come after all faces of the shape, so that the shape costs one batch per pass (the audit of
        // 2026-12-25 counted 4097 for a cube while they alternated per part). Each passes the depth test only where its
        // own face is the nearest, whatever was drawn in between.
        std::vector<detail::Vertex3D> shines, glows;
        // Neighbours divided into different numbers of parts meet in T-junctions, where rounding can leave a pixel
        // uncovered. Each triangle is therefore also drawn whole beneath its parts, a little farther from the eye, so
        // that its parts win the depth test and it shows only in such a pixel. Not under transparent faces, where it
        // would be seen through them.
        // Nor under a shape that is drawn see-through by its opacity or its parents' (the device draws it once: two layers
        // of half opacity were three quarters).
        const bool underlay = diffuse.getOpacity() >= 1 && painter.opacity() >= 1;
        const std::optional<Matrix> sceneToView = target.toScene.determinant() != 0 ? std::optional<Matrix>(target.toView * target.toScene.createInverse()) : std::nullopt;
        const auto behind = [&](detail::Vertex3D corner, const detail::MeshVertex& v) {
            if (!sceneToView)
                return corner;
            const Vec p = transformed(target.toScene, {v.x, v.y, v.z});
            const Vec away = target.perspective ? (p - eye) : look * (eye - p).length();
            const Vec farther = transformed(*sceneToView, p + away * 1e-3);
            corner.x = static_cast<float>(farther.x);
            corner.y = static_cast<float>(farther.y);
            corner.z = static_cast<float>(farther.z);
            return corner;
        };
        // The bump map, as JavaFX 21 reads it (BumpLab): a normal in the plane of the face, normalize(rgb / 255 * 2 - 1), whose x
        // runs where u grows and y where v grows. Here it bends the normal of each corner of the divided faces, by the texel
        // at the corner.
        const bool bumped = bumpMap && bumpMap->width() > 0 && bumpMap->height() > 0;
        const auto bend = [&](detail::MeshVertex v, const Vec& alongU, const Vec& alongV) {
            const auto wrap = [](double c, int size) {
                const int i = static_cast<int>(std::floor(c * size));
                return ((i % size) + size) % size;
            };
            const detail::Pixel texel = bumpMap->pixels()[static_cast<std::size_t>(wrap(v.v, bumpMap->height())) * static_cast<std::size_t>(bumpMap->width()) +
                                                          static_cast<std::size_t>(wrap(v.u, bumpMap->width()))];
            const Vec bump{(texel & 255) / 255.0 * 2 - 1, ((texel >> 8) & 255) / 255.0 * 2 - 1, ((texel >> 16) & 255) / 255.0 * 2 - 1};
            const Vec bent = alongU * bump.x + alongV * bump.y + Vec{v.nx, v.ny, v.nz} * bump.z;
            if (bent.length() > 0)
            {
                const Vec n = bent.unit();
                v.nx = static_cast<float>(n.x);
                v.ny = static_cast<float>(n.y);
                v.nz = static_cast<float>(n.z);
            }
            return v;
        };
        for (std::size_t t = 0; t + 2 < triangles.size(); t += 3)
        {
            detail::MeshVertex a = vertices[triangles[t]], b = vertices[triangles[t + 1]], c = vertices[triangles[t + 2]];
            Vec alongU, alongV;
            if (bumped)
            {
                const Vec e1{b.x - a.x, b.y - a.y, b.z - a.z}, e2{c.x - a.x, c.y - a.y, c.z - a.z};
                const double du1 = b.u - a.u, dv1 = b.v - a.v, du2 = c.u - a.u, dv2 = c.v - a.v, det = du1 * dv2 - du2 * dv1;
                if (det != 0)
                {
                    alongU = ((e1 * dv2 - e2 * dv1) * (1 / det)).unit();
                    alongV = ((e2 * du1 - e1 * du2) * (1 / det)).unit();
                }
            }
            const Vec sa = transformed(target.toScene, {a.x, a.y, a.z}), sb = transformed(target.toScene, {b.x, b.y, b.z}), sc = transformed(target.toScene, {c.x, c.y, c.z});
            const Vec face = (sb - sa).cross(sc - sa);
            if (face.length() == 0)
                continue;
            // Turned to the camera: counter-clockwise on the screen (WindingLab).
            const bool front = target.perspective ? (eye - sa).dot(face) > 0 : look.dot(face) < 0;
            if ((getCullFace() == shape::CullFace::BACK && !front) || (getCullFace() == shape::CullFace::FRONT && front))
                continue;
            if (lines)
            {
                const Lit la = light(a), lb = light(b), lc = light(c);
                painter.drawLine3D(texture, la.base, lb.base, target.view, target.depthTest);
                painter.drawLine3D(texture, lb.base, lc.base, target.view, target.depthTest);
                painter.drawLine3D(texture, lc.base, la.base, target.view, target.depthTest);
                continue;
            }
            const auto inside = [&](double wb, double wc) {
                const double wa = 1 - wb - wc;
                const auto mix = [&](float va, float vb, float vc) { return static_cast<float>(wa * va + wb * vb + wc * vc); };
                const detail::MeshVertex v{mix(a.x, b.x, c.x),    mix(a.y, b.y, c.y),    mix(a.z, b.z, c.z), mix(a.nx, b.nx, c.nx),
                                           mix(a.ny, b.ny, c.ny), mix(a.nz, b.nz, c.nz), mix(a.u, b.u, c.u), mix(a.v, b.v, c.v)};
                return bumped && alongU.length() > 0 ? bend(v, alongU, alongV) : v;
            };
            // Divided so that light per corner comes close to JavaFX's light per pixel: about every 10 units; every
            // unit where a highlight is, which changes much faster; and as finely as the light between the corners
            // strays from a straight line (the cone of a spot light), which shrinks with the square of the division.
            const std::array<Terms, 3> corners{terms(a), terms(b), terms(c)};
            const auto value = [](const Terms& lit, int k) {
                const double d = k == 0 ? lit.diffuse.x : k == 1 ? lit.diffuse.y : k == 2 ? lit.diffuse.z : 0;
                const double h = k == 0 ? lit.shine.x : k == 1 ? lit.shine.y : k == 2 ? lit.shine.z : 0;
                return std::min(1.0, d) + std::min(1.0, h);
            };
            bool highlighted = false;
            double strays = 0;
            for (const auto& [wb, wc] : {std::pair(0.5, 0.0), std::pair(0.5, 0.5), std::pair(0.0, 0.5), std::pair(1.0 / 3, 1.0 / 3)})
            {
                const Terms middle = terms(inside(wb, wc));
                highlighted = highlighted || highlightOf(middle) > 0.01;
                const double wa = 1 - wb - wc;
                for (int k = 0; k < 3; ++k)
                    strays = std::max(strays, std::abs(value(middle, k) - (wa * value(corners[0], k) + wb * value(corners[1], k) + wc * value(corners[2], k))));
            }
            for (const Terms& corner : corners)
                highlighted = highlighted || highlightOf(corner) > 0.01;
            const double longest = std::max({(sb - sa).length(), (sc - sb).length(), (sa - sc).length()});
            int parts = std::clamp(static_cast<int>(std::ceil(longest / 10)), 1, 12);
            parts = std::max(parts, std::min(32, static_cast<int>(std::ceil(std::sqrt(strays * 510)))));
            if (highlighted)
                parts = std::max(parts, std::clamp(static_cast<int>(std::ceil(longest)), 1, 32));
            // The range of a point or spot light ends sharply: where it ends within the triangle, the edge is only
            // as sharp as the division.
            for (const Lamp& lamp : lamps)
                if (lamp.kind != Lamp::Ambient && lamp.kind != Lamp::Directional && std::isfinite(lamp.range))
                {
                    double nearest = std::numeric_limits<double>::infinity(), farthest = 0;
                    for (const auto& [wb, wc] : {std::pair(0.0, 0.0), std::pair(1.0, 0.0), std::pair(0.0, 1.0), std::pair(0.5, 0.0), std::pair(0.5, 0.5), std::pair(0.0, 0.5),
                                                 std::pair(1.0 / 3, 1.0 / 3)})
                    {
                        const Vec p = sa * (1 - wb - wc) + sb * wb + sc * wc;
                        const double d = (lamp.position - p).length();
                        nearest = std::min(nearest, d);
                        farthest = std::max(farthest, d);
                    }
                    if (nearest <= lamp.range && lamp.range < farthest)
                        parts = std::max(parts, std::clamp(static_cast<int>(std::ceil(longest / 2)), 1, 128));
                }
            if (parts > 1 && underlay)
            {
                const detail::Vertex3D whole[] = {behind(light(a).base, a), behind(light(b).base, b), behind(light(c).base, c)};
                painter.drawPolygon3D(texture, whole, 3, target.view, target.depthTest);
            }
            const auto at = [&](int i, int j) { return static_cast<std::size_t>(i * (parts + 1) + j); };
            grid.assign(static_cast<std::size_t>((parts + 1) * (parts + 1)), Lit{});
            for (int i = 0; i <= parts; ++i)
                for (int j = 0; i + j <= parts; ++j)
                    grid[at(i, j)] = light(inside(static_cast<double>(i) / parts, static_cast<double>(j) / parts));
            const auto emit = [&](std::size_t p, std::size_t q, std::size_t r) {
                const detail::Vertex3D base[] = {grid[p].base, grid[q].base, grid[r].base};
                painter.drawPolygon3D(texture, base, 3, target.view, target.depthTest);
                if (specular)
                    shines.insert(shines.end(), {grid[p].highlight, grid[q].highlight, grid[r].highlight});
                if (glowMap)
                    glows.insert(glows.end(), {grid[p].glow, grid[q].glow, grid[r].glow});
            };
            for (int i = 0; i < parts; ++i)
                for (int j = 0; i + j < parts; ++j)
                {
                    emit(at(i, j), at(i + 1, j), at(i, j + 1));
                    if (i + j < parts - 1)
                        emit(at(i + 1, j), at(i + 1, j + 1), at(i, j + 1));
                }
        }
        for (std::size_t k = 0; k + 2 < shines.size(); k += 3)
            painter.drawPolygon3D(specularMap ? specularMap : white(), &shines[k], 3, target.view, target.depthTest, true, detail::BlendMode::ADD);
        for (std::size_t k = 0; k + 2 < glows.size(); k += 3)
            painter.drawPolygon3D(glowMap, &glows[k], 3, target.view, target.depthTest, true, detail::BlendMode::ADD);
    }

    std::optional<Shape3D::Intersection> Shape3D::intersect(geometry::Point3D origin, geometry::Point3D direction) const
    {
        const detail::MeshGeometry* geometry = meshGeometry();
        if (geometry == nullptr)
            return std::nullopt;
        const Vec o = of(origin), d = of(direction);
        std::optional<Intersection> best;
        const auto& v = geometry->vertices;
        for (std::size_t i = 0; i + 2 < geometry->triangles.size(); i += 3)
        {
            const detail::MeshVertex &a = v[geometry->triangles[i]], &b = v[geometry->triangles[i + 1]], &c = v[geometry->triangles[i + 2]];
            const Vec pa{a.x, a.y, a.z}, e1 = Vec{b.x, b.y, b.z} - pa, e2 = Vec{c.x, c.y, c.z} - pa;
            const bool front = e1.cross(e2).dot(d) < 0;
            if ((getCullFace() == shape::CullFace::BACK && !front) || (getCullFace() == shape::CullFace::FRONT && front))
                continue;
            // Möller and Trumbore
            const Vec h = d.cross(e2);
            const double det = e1.dot(h);
            if (std::abs(det) < 1e-12)
                continue;
            const Vec s = o - pa;
            const double u = s.dot(h) / det;
            if (u < 0 || u > 1)
                continue;
            const Vec q = s.cross(e1);
            const double w = d.dot(q) / det;
            if (w < 0 || u + w > 1)
                continue;
            const double t = e2.dot(q) / det;
            if (t <= 0 || (best && t >= best->t))
                continue;
            const Vec at = o + d * t;
            const auto i3 = i / 3;
            best = Intersection{t, geometry::Point3D(at.x, at.y, at.z), geometry->faceOf.empty() ? -1 : geometry->faceOf[i3],
                                geometry::Point2D((1 - u - w) * a.u + u * b.u + w * c.u, (1 - u - w) * a.v + u * b.v + w * c.v)};
        }
        return best;
    }

    // ---- Box ------------------------------------------------------------------------------------

    Box::Box(double width, double height, double depth)
        : width_(this, "width", width, [this] { dirty_ = true; meshChanged(); }), height_(this, "height", height, [this] { dirty_ = true; meshChanged(); }),
          depth_(this, "depth", depth, [this] { dirty_ = true; meshChanged(); })
    {
    }

    Node::Bounds Box::computeLayoutBounds() const
    {
        const double w = getWidth(), h = getHeight(), d = getDepth();
        if (w < 0 || h < 0 || d < 0)
            return {};
        return {-w / 2, -h / 2, -d / 2, w, h, d};
    }

    namespace
    {
        /// The geometry of a key, built once while some shape keeps it.
        template <typename Build>
        std::shared_ptr<const detail::MeshGeometry> sharedGeometry(const std::array<double, 4>& key, Build build)
        {
            static std::map<std::array<double, 4>, std::weak_ptr<const detail::MeshGeometry>> cache;
            if (auto found = cache[key].lock())
                return found;
            auto made = std::make_shared<detail::MeshGeometry>();
            build(*made);
            made->revision = detail::nextMeshRevision();
            cache[key] = made;
            if (cache.size() > 64 && cache.size() % 64 == 0)
                std::erase_if(cache, [](const auto& entry) { return entry.second.expired(); });
            return made;
        }
    }

    const detail::MeshGeometry* Box::meshGeometry() const
    {
        if (!dirty_)
            return geometry_.get();
        dirty_ = false;
        // Equal shapes share one geometry (by their width, height and depth), uploaded once by a renderer that keeps it.
        geometry_ = sharedGeometry(std::array<double, 4>{0, getWidth(), getHeight(), getDepth()}, [&](detail::MeshGeometry& geometry) {
            const double w = getWidth() / 2, h = getHeight() / 2, d = getDepth() / 2;
            if (w < 0 || h < 0 || d < 0)
                return;
            // Each face shows the whole texture, upright as seen from outside (TexCoordLab): its outward normal, the
            // directions in which u and v grow, and half of its extent along them.
            struct Face
            {
                Vec normal, u, v;
                double alongU, alongV;
            };
            const Face faces[] = {{{0, 0, -1}, {1, 0, 0}, {0, 1, 0}, w, h},  {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}, d, h},  {{0, 0, 1}, {-1, 0, 0}, {0, 1, 0}, w, h},
                                  {{-1, 0, 0}, {0, 0, -1}, {0, 1, 0}, d, h}, {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}, w, d},  {{0, -1, 0}, {1, 0, 0}, {0, 0, -1}, w, d}};
            for (const Face& f : faces)
            {
                const double reach = f.normal.x != 0 ? w : f.normal.y != 0 ? h : d;
                const Vec centre = f.normal * reach;
                const auto corner = [&](double u, double v) { return vertex(centre + f.u * ((2 * u - 1) * f.alongU) + f.v * ((2 * v - 1) * f.alongV), f.normal, u, v); };
                addTriangle(geometry, corner(0, 0), corner(1, 0), corner(1, 1), f.normal);
                addTriangle(geometry, corner(0, 0), corner(1, 1), corner(0, 1), f.normal);
            }
        });
        return geometry_.get();
    }

    // ---- Sphere ---------------------------------------------------------------------------------

    Sphere::Sphere(double radius, int divisions) : radius_(this, "radius", radius, [this] { dirty_ = true; meshChanged(); }), divisions_(std::max(1, divisions)) {}

    Node::Bounds Sphere::computeLayoutBounds() const
    {
        const double r = getRadius();
        return r < 0 ? Bounds() : Bounds(-r, -r, -r, 2 * r, 2 * r, 2 * r);
    }

    const detail::MeshGeometry* Sphere::meshGeometry() const
    {
        if (!dirty_)
            return geometry_.get();
        dirty_ = false;
        // Equal shapes share one geometry (by their radius and divisions), uploaded once by a renderer that keeps it.
        geometry_ = sharedGeometry(std::array<double, 4>{1, getRadius(), static_cast<double>(divisions_), 0}, [&](detail::MeshGeometry& geometry) {
            const double r = getRadius();
            if (r <= 0)
                return;
            // As many meridians as divisions, the first at the back (+z), and half as many bands from -y to +y
            // (MeshShapeLab); u grows from the back through -x, the front and +x (TexCoordLab), v with the height, not
            // with the angle (SphereLatitudeLab), as the texture coordinates that picking tells.
            const int meridians = std::max(3, divisions_), bands = std::max(2, divisions_ / 2);
            const auto at = [&](int band, int meridian) {
                const double phi = std::numbers::pi * band / bands, theta = std::numbers::pi + 2 * std::numbers::pi * meridian / meridians;
                const Vec n{std::sin(phi) * std::sin(theta), -std::cos(phi), -std::sin(phi) * std::cos(theta)};
                return vertex(n * r, n, static_cast<double>(meridian) / meridians, (1 + n.y) / 2);
            };
            for (int band = 0; band < bands; ++band)
                for (int meridian = 0; meridian < meridians; ++meridian)
                {
                    const auto a = at(band, meridian), b = at(band, meridian + 1), c = at(band + 1, meridian + 1), d = at(band + 1, meridian);
                    const Vec out = Vec{a.nx + b.nx + c.nx + d.nx, a.ny + b.ny + c.ny + d.ny, a.nz + b.nz + c.nz + d.nz};
                    addTriangle(geometry, a, b, c, out);
                    addTriangle(geometry, a, c, d, out);
                }
        });
        return geometry_.get();
    }

    std::optional<Shape3D::Intersection> Sphere::intersect(geometry::Point3D origin, geometry::Point3D direction) const
    {
        const double r = getRadius();
        if (r <= 0)
            return std::nullopt;
        const Vec o = of(origin), d = of(direction);
        const double a = d.dot(d), b = 2 * o.dot(d), c = o.dot(o) - r * r, disc = b * b - 4 * a * c;
        if (a == 0 || disc < 0)
            return std::nullopt;
        const double near = (-b - std::sqrt(disc)) / (2 * a), far = (-b + std::sqrt(disc)) / (2 * a);
        // The side that is drawn: the near one, unless the front is culled; from inside, the far one.
        double t = getCullFace() == shape::CullFace::FRONT ? far : near;
        if (t <= 0)
            t = getCullFace() == shape::CullFace::BACK ? -1 : far;
        if (t <= 0)
            return std::nullopt;
        const Vec p = o + d * t;
        double u = 0.5 + std::atan2(p.x, -p.z) / (2 * std::numbers::pi);
        if (u >= 1)
            u -= 1;
        return Intersection{t, geometry::Point3D(p.x, p.y, p.z), -1, geometry::Point2D(u, (p.y + r) / (2 * r))};
    }

    // ---- Cylinder -------------------------------------------------------------------------------

    Cylinder::Cylinder(double radius, double height, int divisions)
        : radius_(this, "radius", radius, [this] { dirty_ = true; meshChanged(); }), height_(this, "height", height, [this] { dirty_ = true; meshChanged(); }),
          divisions_(std::max(3, divisions))
    {
    }

    Node::Bounds Cylinder::computeLayoutBounds() const
    {
        const double r = getRadius(), h = getHeight();
        return r < 0 || h < 0 ? Bounds() : Bounds(-r, -h / 2, -r, 2 * r, h, 2 * r);
    }

    const detail::MeshGeometry* Cylinder::meshGeometry() const
    {
        if (!dirty_)
            return geometry_.get();
        dirty_ = false;
        // Equal shapes share one geometry (by their radius, height and divisions), uploaded once by a renderer that keeps it.
        geometry_ = sharedGeometry(std::array<double, 4>{2, getRadius(), getHeight(), static_cast<double>(divisions_)}, [&](detail::MeshGeometry& geometry) {
            const double r = getRadius(), h = getHeight() / 2;
            if (r <= 0 || h < 0)
                return;
            const int n = divisions_;
            const auto around = [&](int k) {
                const double theta = std::numbers::pi + 2 * std::numbers::pi * k / n;
                return Vec{std::sin(theta), 0, -std::cos(theta)};
            };
            for (int k = 0; k < n; ++k)
            {
                const Vec s0 = around(k), s1 = around(k + 1);
                const double u0 = static_cast<double>(k) / n, u1 = static_cast<double>(k + 1) / n;
                const auto top0 = vertex(s0 * r + Vec{0, -h, 0}, s0, u0, 0), top1 = vertex(s1 * r + Vec{0, -h, 0}, s1, u1, 0);
                const auto bottom0 = vertex(s0 * r + Vec{0, h, 0}, s0, u0, 1), bottom1 = vertex(s1 * r + Vec{0, h, 0}, s1, u1, 1);
                const Vec out = s0 + s1;
                addTriangle(geometry, top0, top1, bottom1, out);
                addTriangle(geometry, top0, bottom1, bottom0, out);
                // The ends: flat, the texture seen from outside with its top towards -z at +y and towards +z at -y.
                const Vec down{0, 1, 0}, up{0, -1, 0};
                addTriangle(geometry, vertex({0, h, 0}, down, 0.5, 0.5), vertex(s0 * r + Vec{0, h, 0}, down, 0.5 + s0.x / 2, 0.5 + s0.z / 2),
                            vertex(s1 * r + Vec{0, h, 0}, down, 0.5 + s1.x / 2, 0.5 + s1.z / 2), down);
                addTriangle(geometry, vertex({0, -h, 0}, up, 0.5, 0.5), vertex(s0 * r + Vec{0, -h, 0}, up, 0.5 + s0.x / 2, 0.5 - s0.z / 2),
                            vertex(s1 * r + Vec{0, -h, 0}, up, 0.5 + s1.x / 2, 0.5 - s1.z / 2), up);
            }
        });
        return geometry_.get();
    }

    std::optional<Shape3D::Intersection> Cylinder::intersect(geometry::Point3D origin, geometry::Point3D direction) const
    {
        const double r = getRadius(), h = getHeight() / 2;
        if (r <= 0 || h < 0)
            return std::nullopt;
        const Vec o = of(origin), d = of(direction);
        std::optional<Intersection> best;
        const auto offer = [&](double t, const Vec& normal, double u, double v) {
            if (t <= 0 || (best && t >= best->t))
                return;
            const bool front = normal.dot(d) < 0;
            if ((getCullFace() == shape::CullFace::BACK && !front) || (getCullFace() == shape::CullFace::FRONT && front))
                return;
            const Vec p = o + d * t;
            best = Intersection{t, geometry::Point3D(p.x, p.y, p.z), -1, geometry::Point2D(u, v)};
        };
        // the side: x² + z² = r², |y| <= h
        const double a = d.x * d.x + d.z * d.z, b = 2 * (o.x * d.x + o.z * d.z), c = o.x * o.x + o.z * o.z - r * r, disc = b * b - 4 * a * c;
        if (a > 0 && disc >= 0)
            for (const double t : {(-b - std::sqrt(disc)) / (2 * a), (-b + std::sqrt(disc)) / (2 * a)})
            {
                const Vec p = o + d * t;
                if (std::abs(p.y) > h)
                    continue;
                double u = 0.5 + std::atan2(p.x, -p.z) / (2 * std::numbers::pi);
                if (u >= 1)
                    u -= 1;
                offer(t, Vec{p.x, 0, p.z}, u, (p.y + h) / (2 * h));
            }
        // the ends: flat, as they are drawn
        if (d.y != 0)
            for (const double y : {-h, h})
            {
                const double t = (y - o.y) / d.y;
                const Vec p = o + d * t;
                if (p.x * p.x + p.z * p.z > r * r)
                    continue;
                offer(t, Vec{0, y < 0 ? -1.0 : 1.0, 0}, 0.5 + p.x / (2 * r), y < 0 ? 0.5 - p.z / (2 * r) : 0.5 + p.z / (2 * r));
            }
        return best;
    }

    // ---- MeshView -------------------------------------------------------------------------------

    MeshView::MeshView(std::shared_ptr<Mesh> mesh)
        : mesh_(this, "mesh", std::move(mesh), [this] {
              meshWatch_ = getMesh() ? util::ScopedSubscription(getMesh()->subscribe([this] { meshChanged(); })) : util::ScopedSubscription();
              meshChanged();
          })
    {
        if (getMesh())
            meshWatch_ = util::ScopedSubscription(getMesh()->subscribe([this] { meshChanged(); }));
    }

    Node::Bounds MeshView::computeLayoutBounds() const { return getMesh() ? getMesh()->bounds() : Bounds(); }

    const detail::MeshGeometry* MeshView::meshGeometry() const { return getMesh() ? &getMesh()->geometry() : nullptr; }
}
