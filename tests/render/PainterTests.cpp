// SPDX-License-Identifier: MIT
#include "RenderFixture.hpp"

#include "CNAUI/detail/render/SoftwareRenderer.hpp"

#include <cmath>
#include <numbers>

using namespace cnaui;
using cnaui::detail::Corners;
using cnaui::detail::Painter;
using cnaui::geometry::Bounds;
using cnaui::scene::paint::Color;
using cnaui::scene::transform::Matrix;
using cnaui::test::Picture;

class PainterRender : public cnaui::test::RenderTest
{
protected:
    static double sum(const Picture& p)
    {
        double total = 0;
        for (int y = 0; y < p.height; ++y)
            for (int x = 0; x < p.width; ++x)
                total += p.red(x, y) / 255.0;
        return total;
    }
};

TEST_F(PainterRender, TexelsLandExactlyOnPixels)
{
    std::vector<detail::Pixel> pixels;
    for (unsigned i = 0; i < 20; ++i)
        pixels.push_back(detail::packPixel(10 * i, 255 - 10 * i, i % 2 * 200, 255));
    const auto texture = std::make_shared<detail::TextureSource>(5, 4, pixels);
    detail::DrawList list;
    const detail::Vertex quad[] = {{3, 2, 0, 0, ~0u}, {8, 2, 1, 0, ~0u}, {8, 6, 1, 1, ~0u}, {3, 6, 0, 1, ~0u}};
    list.addPolygon(texture, quad, 4);
    const auto picture = render(list, 12, 10);
    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 12; ++x)
        {
            const bool inside = x >= 3 && x < 8 && y >= 2 && y < 6;
            const int i = (y - 2) * 5 + x - 3;
            EXPECT_NEAR(picture.red(x, y), inside ? 10 * i : 0, 1) << x << ',' << y;
            EXPECT_NEAR(picture.green(x, y), inside ? 255 - 10 * i : 0, 1) << x << ',' << y;
        }
}

TEST_F(PainterRender, RectangleCoverageIsExact)
{
    const auto p = paint(12, 12, [](Painter& g) { g.fillRect({2.25, 3, 4.5, 5}, Color::WHITE); });
    EXPECT_NEAR(p.red(2, 5), 0.75 * 255, 1);
    EXPECT_EQ(p.red(3, 5), 255);
    EXPECT_EQ(p.red(5, 5), 255);
    EXPECT_NEAR(p.red(6, 5), 0.75 * 255, 1);
    EXPECT_EQ(p.red(7, 5), 0);
    EXPECT_EQ(p.red(4, 2), 0);
    EXPECT_EQ(p.red(4, 3), 255);
    EXPECT_EQ(p.red(4, 7), 255);
    EXPECT_EQ(p.red(4, 8), 0);
}

TEST_F(PainterRender, BlendsPremultiplied)
{
    const auto p = paint(4, 4, [](Painter& g) {
        g.fillRect({0, 0, 4, 4}, Color::RED);
        g.fillRect({0, 0, 4, 4}, Color(0, 0, 1, 0.5));
    });
    EXPECT_NEAR(p.red(1, 1), 128, 1);
    EXPECT_NEAR(p.blue(1, 1), 128, 1);
}

TEST_F(PainterRender, AreasOfAntialiasedShapesAreRight)
{
    const auto disc = paint(40, 40, [](Painter& g) { g.fillRoundRect({5.3, 5.6, 28, 28}, Corners::uniform(14), Color::WHITE); });
    EXPECT_NEAR(sum(disc), std::numbers::pi * 14 * 14, 4);
    const auto rotated = paint(40, 40, [](Painter& g) {
        g.concat(Matrix::translation(20, 20) * Matrix::rotation(30));
        g.fillRect({-10, -5, 20, 10}, Color::WHITE);
    });
    EXPECT_NEAR(sum(rotated), 200, 2);
    const auto ring = paint(40, 40, [](Painter& g) { g.fillFrame({4, 4, 30, 30}, Corners::uniform(8), geometry::Insets(1), Color::WHITE); });
    const double corners = std::numbers::pi * (64 - 49) - 4 * 0.0;
    EXPECT_NEAR(sum(ring), 4 * 14 + corners, 4);
    const auto thin = paint(40, 40, [](Painter& g) {
        g.concat(Matrix::translation(5, 5) * Matrix::rotation(20));
        g.fillRect({0, 0, 25, 0.25}, Color::WHITE);
    });
    EXPECT_NEAR(sum(thin), 6.25, 0.8);
}

TEST_F(PainterRender, PathsAndStrokes)
{
    detail::Path2D ell;
    ell.moveTo(2, 2);
    ell.lineTo(18, 2);
    ell.lineTo(18, 8);
    ell.lineTo(8, 8);
    ell.lineTo(8, 18);
    ell.lineTo(2, 18);
    ell.close();
    const auto concave = paint(20, 20, [&](Painter& g) { g.fill(ell, Color::WHITE); });
    EXPECT_EQ(concave.red(4, 12), 255);
    EXPECT_EQ(concave.red(12, 12), 0);
    EXPECT_EQ(concave.red(2, 2), 255);
    EXPECT_NEAR(sum(concave), 16 * 6 + 6 * 10, 0.5);

    detail::Path2D box;
    box.addRect({4, 4, 10, 10});
    detail::StrokeStyle style;
    style.width = 2;
    const auto stroked = paint(20, 20, [&](Painter& g) { g.stroke(box, style, Color::WHITE, box.bounds()); });
    EXPECT_NEAR(sum(stroked), 12 * 12 - 8 * 8, 1);
    EXPECT_EQ(stroked.red(3, 3), 255);
    EXPECT_EQ(stroked.red(8, 8), 0);
    style.type = scene::shape::StrokeType::INSIDE;
    const auto inside = paint(20, 20, [&](Painter& g) { g.stroke(box, style, Color::WHITE, box.bounds()); });
    EXPECT_NEAR(sum(inside), 10 * 10 - 6 * 6, 1);
    EXPECT_EQ(inside.red(3, 3), 0);

    detail::Path2D line;
    line.moveTo(0, 5);
    line.lineTo(20, 5);
    detail::StrokeStyle dashed;
    dashed.width = 2;
    dashed.cap = scene::shape::StrokeLineCap::BUTT;
    dashed.dashes = {4, 2};
    const auto dashes = paint(20, 10, [&](Painter& g) { g.stroke(line, dashed, Color::WHITE, line.bounds()); });
    EXPECT_EQ(dashes.red(1, 5), 255);
    EXPECT_EQ(dashes.red(5, 5), 0);
    EXPECT_EQ(dashes.red(7, 4), 255);
}

TEST_F(PainterRender, GradientsRunFromStopToStop)
{
    using namespace scene::paint;
    const LinearGradient ramp(0, 0, 1, 0, true, CycleMethod::NO_CYCLE, {{0, Color::BLACK}, {1, Color::WHITE}});
    const auto p = paint(100, 4, [&](Painter& g) { g.fillRect({0, 0, 100, 4}, ramp); });
    for (int x = 0; x < 100; ++x)
        EXPECT_NEAR(p.red(x, 1), (x + 0.5) * 2.55, 2) << x;
    // Absolute coordinates inside a wider area: constant beyond the ends.
    const LinearGradient part(40, 0, 60, 0, false, CycleMethod::NO_CYCLE, {{0, Color::BLACK}, {1, Color::WHITE}});
    const auto q = paint(100, 4, [&](Painter& g) { g.fillRect({0, 0, 100, 4}, part); });
    EXPECT_EQ(q.red(10, 1), 0);
    EXPECT_NEAR(q.red(50, 1), 134, 3);
    EXPECT_EQ(q.red(90, 1), 255);
    const LinearGradient repeat(0, 0, 10, 0, false, CycleMethod::REPEAT, {{0, Color::BLACK}, {1, Color::WHITE}});
    const auto r = paint(100, 4, [&](Painter& g) { g.fillRect({0, 0, 100, 4}, repeat); });
    EXPECT_NEAR(r.red(5, 1), r.red(75, 1), 2);
    const RadialGradient radial(0, 0, 50, 50, 40, false, CycleMethod::NO_CYCLE, {{0, Color::WHITE}, {1, Color::BLACK}});
    const auto s = paint(100, 100, [&](Painter& g) { g.fillRect({0, 0, 100, 100}, radial); });
    EXPECT_GT(s.red(50, 50), 245);
    EXPECT_NEAR(s.red(70, 50), 125, 5);
    EXPECT_EQ(s.red(2, 2), 0);
}

TEST_F(PainterRender, ClipsUnderRotationAndRestores)
{
    const auto p = paint(40, 40, [](Painter& g) {
        {
            const Painter::Scope scope(g);
            g.concat(Matrix::translation(20, 20) * Matrix::rotation(45));
            g.clip(Bounds(-10, -10, 20, 20));
            g.fillRect({-100, -100, 200, 200}, Color::RED);
        }
        g.fillRect({0, 0, 2, 2}, Color::LIME);
    });
    EXPECT_EQ(p.red(20, 20), 255);
    EXPECT_EQ(p.red(20, 8), 255);
    EXPECT_EQ(p.red(11, 11), 0);
    EXPECT_EQ(p.green(0, 0), 255);
}

TEST_F(PainterRender, DrawsGlyphs)
{
    const auto face = detail::FontFace::fromFile(CNAUI_TEST_FONT);
    const auto glyphs = face->shape("Hi", 0, 2, 0x4C61746E, false, 20);
    ASSERT_EQ(glyphs.size(), 2u);
    const auto p = paint(40, 30, [&](Painter& g) {
        double x = 2;
        for (const auto& glyph : glyphs)
        {
            g.drawGlyph(face, glyph.glyph, 20, x, 22, Color::WHITE, {});
            x += glyph.advance;
        }
    });
    EXPECT_GT(sum(p), 60);
    EXPECT_EQ(p.red(5, 25), 0);
    p.save("glyphs.ppm");
}

TEST_F(PainterRender, LeavesDeviceStateAlone)
{
    using namespace Microsoft::Xna::Framework::Graphics;
    device().setBlendStateProperty(BlendState::Opaque);
    device().setDepthStencilStateProperty(DepthStencilState::Default);
    device().setRasterizerStateProperty(RasterizerState::CullClockwise);
    device().getSamplerStatesProperty()(0, SamplerState::PointWrap);
    (void)paint(8, 8, [](Painter& g) { g.fillRect({0, 0, 8, 8}, Color::RED); });
    EXPECT_EQ(device().getBlendStateProperty().getColorDestinationBlendProperty(), BlendState::Opaque.getColorDestinationBlendProperty());
    EXPECT_TRUE(device().getDepthStencilStateProperty().getDepthBufferEnableProperty());
    EXPECT_EQ(device().getRasterizerStateProperty().getCullModeProperty(), CullMode::CullClockwiseFace);
    EXPECT_EQ(device().getSamplerStatesProperty()[0].getAddressUProperty(), TextureAddressMode::Wrap);
    EXPECT_EQ(device().getTexturesProperty()[0], nullptr);
}

TEST_F(PainterRender, DeviceBlendsLikeTheProcessor)
{
    using scene::effect::BlendMode;
    for (const auto mode : {BlendMode::SRC_OVER, BlendMode::ADD, BlendMode::MULTIPLY, BlendMode::SCREEN})
    {
        const auto draw = [&](Painter& g) {
            g.fillRect({0, 0, 8, 4}, Color::rgb(200, 100, 50));
            g.setBlendMode(mode);
            g.fillRect({0, 0, 4, 4}, Color::rgb(100, 200, 150));
            g.fillRect({4, 0, 4, 4}, Color::rgb(100, 200, 150, 0.5));
        };
        const auto device = paint(8, 4, draw);
        detail::DrawList list;
        {
            Painter g(list, {0, 0, 8, 4});
            draw(g);
        }
        std::vector<detail::Pixel> pixels(32);
        detail::drawSoftware(list, pixels, 8, 4);
        for (const int x : {1, 6})
        {
            if (mode == BlendMode::ADD && x == 6)
                continue; // the device cuts off the sum after the opacity, see differences.md
            const auto expected = pixels[static_cast<std::size_t>(8 + x)];
            EXPECT_NEAR(device.red(x, 1), static_cast<int>(expected & 255), 2) << static_cast<int>(mode) << ' ' << x;
            EXPECT_NEAR(device.green(x, 1), static_cast<int>((expected >> 8) & 255), 2) << static_cast<int>(mode) << ' ' << x;
            EXPECT_NEAR(device.blue(x, 1), static_cast<int>((expected >> 16) & 255), 2) << static_cast<int>(mode) << ' ' << x;
        }
    }
}

TEST_F(PainterRender, MagnifiedPixelsStaySharpIfWanted)
{
    const auto texture = std::make_shared<detail::TextureSource>(2, 1, std::vector<detail::Pixel>{detail::packPixel(0, 0, 0, 255), ~0u});
    const auto sharp = paint(20, 4, [&](Painter& g) { g.drawImage(texture, {0, 0, 2, 1}, {0, 0, 20, 4}, false); });
    EXPECT_EQ(sharp.red(9, 1), 0);
    EXPECT_EQ(sharp.red(10, 1), 255);
    const auto smooth = paint(20, 4, [&](Painter& g) { g.drawImage(texture, {0, 0, 2, 1}, {0, 0, 20, 4}); });
    EXPECT_GT(smooth.red(9, 1), 60);
    EXPECT_LT(smooth.red(10, 1), 200);
}
