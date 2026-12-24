// SPDX-License-Identifier: MIT
#include "CNAUI/scene/shape/Shape3D.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/detail/render/Projection.hpp"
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
        struct NormalMatrix
        {
            std::array<double, 9> c{};
            explicit NormalMatrix(const Matrix& m)
            {
                const double a00 = m.getMxx(), a01 = m.getMxy(), a02 = m.getMxz(), a10 = m.getMyx(), a11 = m.getMyy(), a12 = m.getMyz(), a20 = m.getMzx(), a21 = m.getMzy(),
                             a22 = m.getMzz();
                c = {a11 * a22 - a12 * a21, -(a10 * a22 - a12 * a20), a10 * a21 - a11 * a20, -(a01 * a22 - a02 * a21), a00 * a22 - a02 * a20, -(a00 * a21 - a01 * a20),
                     a01 * a12 - a02 * a11,   -(a00 * a12 - a02 * a10), a00 * a11 - a01 * a10};
                const double det = a00 * c[0] + a01 * c[1] + a02 * c[2];
                if (det < 0)
                    for (double& e : c)
                        e = -e;
            }
            [[nodiscard]] Vec operator()(const Vec& n) const
            {
                return Vec{c[0] * n.x + c[1] * n.y + c[2] * n.z, c[3] * n.x + c[4] * n.y + c[5] * n.z, c[6] * n.x + c[7] * n.y + c[8] * n.z}.unit();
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
        const auto specular = material.getSpecularColor();
        const double power = material.getSpecularPower();
        const auto& map = material.getDiffuseMap();
        const detail::TexturePtr& texture = map && map->texture() ? map->texture() : white();
        const NormalMatrix turnNormal(target.toScene);
        const Vec eye = of(target.eye), look = of(target.lookDirection);
        const bool lines = getDrawMode() == shape::DrawMode::LINE;

        struct Lit
        {
            detail::Vertex3D base, highlight;
        };
        // JavaFX's light without lights: a white point light at the eye, Phong's highlight (DefaultLightLab).
        struct Terms
        {
            double lambert, shine;
        };
        const auto terms = [&](const detail::MeshVertex& v) {
            const Vec p = transformed(target.toScene, {v.x, v.y, v.z}), n = turnNormal(Vec{v.nx, v.ny, v.nz});
            const Vec toLight = (eye - p).unit();
            const double lambert = std::max(0.0, n.dot(toLight));
            double shine = 0;
            if (specular && lambert > 0)
            {
                const Vec reflected = n * (2 * n.dot(toLight)) - toLight;
                shine = std::pow(std::max(0.0, reflected.dot((eye - p).unit())), power);
            }
            return Terms{lambert, shine};
        };
        const auto light = [&](const detail::MeshVertex& v) {
            const Vec local{v.x, v.y, v.z};
            const auto [lambert, shine] = terms(v);
            const Vec at = transformed(target.toView, local);
            const double alpha = diffuse.getOpacity();
            const auto part = [&](double channel) { return byte(std::min(1.0, channel * lambert) * alpha); };
            Lit lit;
            lit.base = {static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z), v.u, v.v,
                        detail::packPixel(part(diffuse.getRed()), part(diffuse.getGreen()), part(diffuse.getBlue()), byte(alpha))};
            lit.highlight = lit.base;
            lit.highlight.u = lit.highlight.v = 0.5f;
            lit.highlight.color = specular ? detail::packPixel(byte(specular->getRed() * shine), byte(specular->getGreen() * shine), byte(specular->getBlue() * shine), 255)
                                           : detail::packPixel(0, 0, 0, 255);
            if (lines && specular) // lines have no second pass
            {
                const auto add = [&](double channel, double highlight) { return byte((std::min(1.0, channel * lambert) + highlight * shine) * alpha); };
                lit.base.color = detail::packPixel(add(diffuse.getRed(), specular->getRed()), add(diffuse.getGreen(), specular->getGreen()),
                                                   add(diffuse.getBlue(), specular->getBlue()), byte(alpha));
            }
            return lit;
        };

        const auto& vertices = geometry->vertices;
        const auto& triangles = geometry->triangles;
        std::vector<Lit> grid;
        for (std::size_t t = 0; t + 2 < triangles.size(); t += 3)
        {
            const detail::MeshVertex &a = vertices[triangles[t]], &b = vertices[triangles[t + 1]], &c = vertices[triangles[t + 2]];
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
                return detail::MeshVertex{mix(a.x, b.x, c.x),    mix(a.y, b.y, c.y),    mix(a.z, b.z, c.z), mix(a.nx, b.nx, c.nx),
                                          mix(a.ny, b.ny, c.ny), mix(a.nz, b.nz, c.nz), mix(a.u, b.u, c.u), mix(a.v, b.v, c.v)};
            };
            // Divided so that light per corner comes close to JavaFX's light per pixel: about every 10 units, and
            // every unit where a highlight is, which changes much faster.
            bool highlighted = false;
            if (specular)
                for (const auto& [wb, wc] : {std::pair(0.0, 0.0), std::pair(1.0, 0.0), std::pair(0.0, 1.0), std::pair(0.5, 0.0), std::pair(0.5, 0.5), std::pair(0.0, 0.5),
                                             std::pair(1.0 / 3, 1.0 / 3)})
                    highlighted = highlighted || terms(inside(wb, wc)).shine > 0.01;
            const double longest = std::max({(sb - sa).length(), (sc - sb).length(), (sa - sc).length()});
            const int parts = highlighted ? std::clamp(static_cast<int>(std::ceil(longest)), 1, 32) : std::clamp(static_cast<int>(std::ceil(longest / 10)), 1, 12);
            const auto at = [&](int i, int j) { return static_cast<std::size_t>(i * (parts + 1) + j); };
            grid.assign(static_cast<std::size_t>((parts + 1) * (parts + 1)), Lit{});
            for (int i = 0; i <= parts; ++i)
                for (int j = 0; i + j <= parts; ++j)
                    grid[at(i, j)] = light(inside(static_cast<double>(i) / parts, static_cast<double>(j) / parts));
            const auto emit = [&](std::size_t p, std::size_t q, std::size_t r) {
                const detail::Vertex3D base[] = {grid[p].base, grid[q].base, grid[r].base};
                painter.drawPolygon3D(texture, base, 3, target.view, target.depthTest);
                if (specular)
                {
                    const detail::Vertex3D shine[] = {grid[p].highlight, grid[q].highlight, grid[r].highlight};
                    painter.drawPolygon3D(white(), shine, 3, target.view, target.depthTest, true, detail::BlendMode::ADD);
                }
            };
            for (int i = 0; i < parts; ++i)
                for (int j = 0; i + j < parts; ++j)
                {
                    emit(at(i, j), at(i + 1, j), at(i, j + 1));
                    if (i + j < parts - 1)
                        emit(at(i + 1, j), at(i + 1, j + 1), at(i, j + 1));
                }
        }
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

    const detail::MeshGeometry* Box::meshGeometry() const
    {
        if (!dirty_)
            return &geometry_;
        dirty_ = false;
        geometry_ = {};
        const double w = getWidth() / 2, h = getHeight() / 2, d = getDepth() / 2;
        if (w < 0 || h < 0 || d < 0)
            return &geometry_;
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
            addTriangle(geometry_, corner(0, 0), corner(1, 0), corner(1, 1), f.normal);
            addTriangle(geometry_, corner(0, 0), corner(1, 1), corner(0, 1), f.normal);
        }
        return &geometry_;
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
            return &geometry_;
        dirty_ = false;
        geometry_ = {};
        const double r = getRadius();
        if (r <= 0)
            return &geometry_;
        // As many meridians as divisions, the first at the back (+z), and half as many bands from -y to +y
        // (MeshShapeLab); u grows from the back through -x, the front and +x (TexCoordLab).
        const int meridians = std::max(3, divisions_), bands = std::max(2, divisions_ / 2);
        const auto at = [&](int band, int meridian) {
            const double phi = std::numbers::pi * band / bands, theta = std::numbers::pi + 2 * std::numbers::pi * meridian / meridians;
            const Vec n{std::sin(phi) * std::sin(theta), -std::cos(phi), -std::sin(phi) * std::cos(theta)};
            return vertex(n * r, n, static_cast<double>(meridian) / meridians, static_cast<double>(band) / bands);
        };
        for (int band = 0; band < bands; ++band)
            for (int meridian = 0; meridian < meridians; ++meridian)
            {
                const auto a = at(band, meridian), b = at(band, meridian + 1), c = at(band + 1, meridian + 1), d = at(band + 1, meridian);
                const Vec out = Vec{a.nx + b.nx + c.nx + d.nx, a.ny + b.ny + c.ny + d.ny, a.nz + b.nz + c.nz + d.nz};
                addTriangle(geometry_, a, b, c, out);
                addTriangle(geometry_, a, c, d, out);
            }
        return &geometry_;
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
            return &geometry_;
        dirty_ = false;
        geometry_ = {};
        const double r = getRadius(), h = getHeight() / 2;
        if (r <= 0 || h < 0)
            return &geometry_;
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
            addTriangle(geometry_, top0, top1, bottom1, out);
            addTriangle(geometry_, top0, bottom1, bottom0, out);
            // The ends: flat, the texture seen from outside with its top towards -z at +y and towards +z at -y.
            const Vec down{0, 1, 0}, up{0, -1, 0};
            addTriangle(geometry_, vertex({0, h, 0}, down, 0.5, 0.5), vertex(s0 * r + Vec{0, h, 0}, down, 0.5 + s0.x / 2, 0.5 + s0.z / 2),
                        vertex(s1 * r + Vec{0, h, 0}, down, 0.5 + s1.x / 2, 0.5 + s1.z / 2), down);
            addTriangle(geometry_, vertex({0, -h, 0}, up, 0.5, 0.5), vertex(s0 * r + Vec{0, -h, 0}, up, 0.5 + s0.x / 2, 0.5 - s0.z / 2),
                        vertex(s1 * r + Vec{0, -h, 0}, up, 0.5 + s1.x / 2, 0.5 - s1.z / 2), up);
        }
        return &geometry_;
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
