// SPDX-License-Identifier: MIT
// The numbers were measured with snapshots of JavaFX 21. All tests draw a rectangle from (40, 40)
// to (80, 80) unless they say something else.
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/SnapshotParameters.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "UiFixture.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::effect;
using paint::Color;

namespace
{
    using Image = std::shared_ptr<image::WritableImage>;

    Image snap(const NodePtr& node)
    {
        SnapshotParameters parameters;
        parameters.setFill(Color::TRANSPARENT);
        parameters.setViewport(geometry::Rectangle2D(0, 0, 120, 120));
        return node->snapshot(parameters, nullptr);
    }
    std::shared_ptr<shape::Rectangle> box(double x, double y, double size, const Color& color = Color::BLACK) 
    {
        auto result = std::make_shared<shape::Rectangle>(x, y, size, size);
        result->setFill(color);
        return result;
    }
    Image with(const std::shared_ptr<Effect>& effect, const Color& color = Color::WHITE)
    {
        auto node = box(40, 40, 40, color);
        node->setEffect(effect);
        return snap(node);
    }
    /// Compares each channel; JavaFX rounds in other places.
    void expectNear(std::uint32_t actual, std::uint32_t expected, int tolerance, const std::string& where = {})
    {
        for (const int shift : {24, 16, 8, 0})
            EXPECT_NEAR(static_cast<int>((actual >> shift) & 255), static_cast<int>((expected >> shift) & 255), tolerance) << where << std::hex << " got " << actual << ", JavaFX has " << expected;
    }
    std::uint32_t at(const Image& image, int x, int y) { return image->getPixelReader()->getArgb(x, y); }
    void expectAlphas(const Image& image, int x, int y, int dx, int dy, std::initializer_list<int> expected, int tolerance = 5)
    {
        for (const int alpha : expected)
        {
            EXPECT_NEAR(static_cast<int>(at(image, x, y) >> 24), alpha, tolerance) << "at " << x << ", " << y;
            x += dx;
            y += dy;
        }
    }
    const Color ORANGE = Color::rgb(200, 100, 50);
}

TEST(EffectTest, BlursAreAsWideAsInJavaFX)
{
    expectAlphas(with(std::make_shared<GaussianBlur>(10)), 32, 60, 2, 0, {0x01, 0x0b, 0x25, 0x51, 0x8d, 0xc4, 0xe7, 0xf8, 0xfc, 0xff});
    expectAlphas(with(std::make_shared<GaussianBlur>(3)), 38, 60, 2, 0, {0x0e, 0xb1, 0xfc, 0xff});
    expectAlphas(with(std::make_shared<GaussianBlur>(0)), 38, 60, 2, 0, {0, 0xff});
    expectAlphas(with(std::make_shared<BoxBlur>(5, 5, 1)), 36, 60, 2, 0, {0, 0x33, 0x99, 0xff}, 1);
    expectAlphas(with(std::make_shared<BoxBlur>(6, 6, 2)), 34, 60, 2, 0, {0x05, 0x1f, 0x4e, 0x92, 0xcb, 0xf0, 0xff}, 9); // JavaFX blurs even widths a little more
    expectAlphas(with(std::make_shared<BoxBlur>(10, 4, 3)), 30, 60, 2, 0, {0x0a, 0x16, 0x2a, 0x45, 0x65, 0x88, 0xaa, 0xc9});
    expectAlphas(with(std::make_shared<MotionBlur>(0, 10)), 34, 60, 2, 0, {0x0c, 0x25, 0x52, 0x8e, 0xc5});
    expectAlphas(with(std::make_shared<MotionBlur>(45, 10)), 34, 34, 2, 2, {0x01, 0x0f, 0x3d, 0x91, 0xd5}, 60); // within the pixel
    expectAlphas(with(std::make_shared<MotionBlur>(45, 10)), 36, 60, 2, 0, {0x11, 0x44, 0x97, 0xda, 0xf7});
}

TEST(EffectTest, BoundsGrowByTheEffect)
{
    const auto bounds = [](const std::shared_ptr<Effect>& effect) {
        const auto node = box(40, 40, 40);
        node->setEffect(effect);
        EXPECT_EQ(node->getLayoutBounds(), geometry::Bounds(40, 40, 40, 40));
        return node->getBoundsInLocal();
    };
    using geometry::Bounds;
    EXPECT_EQ(bounds(std::make_shared<GaussianBlur>(10)), Bounds(30, 30, 60, 60));
    EXPECT_EQ(bounds(std::make_shared<BoxBlur>(10, 4, 3)), Bounds(26, 35, 68, 50));
    EXPECT_EQ(bounds(std::make_shared<DropShadow>()), Bounds(31, 31, 58, 58));
    EXPECT_EQ(bounds(std::make_shared<DropShadow>(BlurType::GAUSSIAN, Color::BLACK, 10, 0, 0, 0)), Bounds(30, 30, 60, 60));
    EXPECT_EQ(bounds(std::make_shared<DropShadow>(BlurType::ONE_PASS_BOX, Color::BLACK, 10, 0, 0, 0)), Bounds(37, 37, 46, 46));
    EXPECT_EQ(bounds(std::make_shared<DropShadow>(0, 3, 3, Color::BLACK)), Bounds(40, 40, 43, 43));
    EXPECT_EQ(bounds(std::make_shared<InnerShadow>()), Bounds(40, 40, 40, 40));
    EXPECT_EQ(bounds(std::make_shared<Reflection>()), Bounds(40, 40, 40, 70));
    EXPECT_EQ(bounds(std::make_shared<Reflection>(4, 0.5, 0.8, 0.1)), Bounds(40, 40, 40, 64));
    EXPECT_EQ(bounds(std::make_shared<PerspectiveTransform>(30, 30, 90, 40, 80, 80, 40, 90)), Bounds(30, 30, 60, 60));
    EXPECT_EQ(bounds(std::make_shared<ColorInput>(10, 20, 30, 40, Color::RED)), Bounds(10, 20, 30, 40));
    EXPECT_EQ(bounds(std::make_shared<MotionBlur>(45, 10)), Bounds(32, 32, 56, 56));
}

TEST(EffectTest, ShadowsHaveTheColorsOfJavaFX)
{
    const auto drop = with(std::make_shared<DropShadow>(10, 0, 0, Color::BLACK));
    expectAlphas(drop, 32, 60, 2, 0, {0x02, 0x0e, 0x29, 0x57, 0xff});
    EXPECT_EQ(at(drop, 60, 60), 0xffffffffU);
    EXPECT_EQ(at(drop, 38, 60) & 0xffffff, 0U);
    expectAlphas(with(std::make_shared<DropShadow>(10, 5, 8, Color::BLACK)), 60, 80, 0, 3, {0xfd, 0xe6, 0xa8, 0x57, 0x19, 0x02});
    expectAlphas(with(std::make_shared<DropShadow>(BlurType::GAUSSIAN, Color::BLACK, 10, 0.5, 0, 0)), 32, 60, 2, 0, {0x06, 0x18, 0x4a, 0xa6, 0xff});
    expectAlphas(with(std::make_shared<DropShadow>(BlurType::THREE_PASS_BOX, Color::BLACK, 10, 0.7, 0, 0)), 34, 60, 2, 0, {0x2e, 0x87, 0xff}, 6);
    auto uneven = std::make_shared<DropShadow>();
    uneven->setWidth(10);
    uneven->setHeight(30);
    EXPECT_DOUBLE_EQ(uneven->getRadius(), 9.5);
    expectAlphas(with(uneven), 60, 80, 0, 3, {0x77, 0x45, 0x1f, 0x0a, 0x01});
    uneven->setRadius(20);
    EXPECT_DOUBLE_EQ(uneven->getWidth(), 41);

    const auto inner = with(std::make_shared<InnerShadow>(10, 0, 0, Color::BLACK));
    for (int i = 0; const std::uint32_t expected : {0xff8c8c8cU, 0xffc1c1c1U, 0xffe6e6e6U, 0xfff8f8f8U, 0xffffffffU})
        expectNear(at(inner, 40 + 2 * i++, 60), expected, 5);
    EXPECT_EQ(at(inner, 38, 60), 0U);
    const auto choked = with(std::make_shared<InnerShadow>(BlurType::GAUSSIAN, Color::BLACK, 10, 0.5, 0, 0));
    expectNear(at(choked, 40, 60), 0xff1e1e1e, 6);
    expectNear(at(choked, 44, 60), 0xffd3d3d3, 6);
    const auto shifted = with(std::make_shared<InnerShadow>(10, 4, 6, Color::BLACK));
    expectNear(at(shifted, 40, 60), 0xff282828, 5);
    expectNear(at(shifted, 46, 46), 0xff6a6a6a, 5);

    const auto alone = with(std::make_shared<Shadow>(10, Color::RED));
    expectNear(at(alone, 42, 60), 0xc1ff0000, 5);
    EXPECT_EQ(at(alone, 60, 60), 0xffff0000U);
}

TEST(EffectTest, ColorAdjustWorksOnHueSaturationAndBrightness)
{
    struct Case
    {
        double hue, saturation, brightness, contrast;
        std::uint32_t orange, half, green;
    };
    const Case cases[] = {{0.3, 0, 0, 0, 0xffa5c832, 0x7fa3c730, 0xff0af0ed}, {-0.5, 0, 0, 0, 0xffaf32c8, 0x7fad30c7, 0xfff0910a}, {0, 0.5, 0, 0, 0xffc85319, 0x7fc75218, 0xff05f019},
                          {0, -0.5, 0, 0, 0xffc8967d, 0x7fc7957a, 0xff7df087}, {0, 0, 0.3, 0, 0xffd88c66, 0x7fd78b64, 0xff50f45e}, {0, 0, -0.3, 0, 0xff8c4623, 0x7f8b4420, 0xff07a815},
                          {0, 0, 0, 0.4, 0xffff5500, 0x7fff5400, 0xff00ff16}, {0, 0, 0, -0.4, 0xffab6f51, 0x7fa96c4e, 0xff38c344}, {0.2, 0.3, -0.1, 0.2, 0xffdbcc02, 0x7fd9cb00, 0xff00ffaf}};
    for (const auto& c : cases)
    {
        const auto adjust = std::make_shared<ColorAdjust>(c.hue, c.saturation, c.brightness, c.contrast);
        const std::string name = std::to_string(c.hue) + " " + std::to_string(c.saturation) + " " + std::to_string(c.brightness) + " " + std::to_string(c.contrast);
        expectNear(at(with(adjust, ORANGE), 60, 60), c.orange, 2, name);
        expectNear(at(with(adjust, Color::rgb(200, 100, 50, 0.5)), 60, 60), c.half, 4, name);
        expectNear(at(with(adjust, Color::rgb(10, 240, 30)), 60, 60), c.green, 2, name);
    }
}

TEST(EffectTest, SepiaGlowAndBloom)
{
    expectNear(at(with(std::make_shared<SepiaTone>(), ORANGE), 60, 60), 0xffc79570, 2);
    expectNear(at(with(std::make_shared<SepiaTone>(0.5), ORANGE), 60, 60), 0xffc77c51, 2);
    expectNear(at(with(std::make_shared<SepiaTone>(), Color::WHITE), 60, 60), 0xffffffe5, 1);
    expectNear(at(with(std::make_shared<Glow>(0.3), ORANGE), 60, 60), 0xffd98341, 2);
    const auto glow = with(std::make_shared<Glow>(0.8), ORANGE);
    for (int i = 0; const std::uint32_t expected : {0xffe08f46U, 0xffe9a150U, 0xfff0ac56U, 0xfff2b157U})
        expectNear(at(glow, 40 + 2 * i++, 60), expected, 3);
    EXPECT_EQ(at(glow, 38, 60), 0U);
    expectNear(at(with(std::make_shared<Bloom>(0.3), ORANGE), 60, 60), 0xffffc864, 1);
    expectNear(at(with(std::make_shared<Bloom>(0.9), ORANGE), 60, 60), 0xffc86432, 1);
}

TEST(EffectTest, BlendModes)
{
    // For two opaque colors, then for two translucent ones.
    const std::tuple<BlendMode, std::uint32_t, std::uint32_t> cases[] = {
        {BlendMode::SRC_OVER, 0xff28b4dc, 0xcb4fa0b1},    {BlendMode::SRC_ATOP, 0xff28b4dc, 0x7f669397},   {BlendMode::ADD, 0xfff0ffff, 0xcb9bbcbf},        {BlendMode::MULTIPLY, 0xff1f462b, 0xcb4b766f},
        {BlendMode::SCREEN, 0xffd0d1e2, 0xcb8eabb4},      {BlendMode::OVERLAY, 0xffa28d56, 0xcb7c907e},    {BlendMode::DARKEN, 0xff276431, 0xcb4f8171},     {BlendMode::LIGHTEN, 0xffc8b4dc, 0xcb8ba0b1},
        {BlendMode::COLOR_DODGE, 0xffedffff, 0xcb99bcbf}, {BlendMode::COLOR_BURN, 0xff002311, 0xcb406864}, {BlendMode::HARD_LIGHT, 0xff3ea3c6, 0xcb5899aa}, {BlendMode::SOFT_LIGHT, 0xffaa7c5f, 0xcb808a81},
        {BlendMode::DIFFERENCE, 0xffa04faa, 0xcb7c7ba0},  {BlendMode::EXCLUSION, 0xffb18ab7, 0xcb8390a5},  {BlendMode::RED, 0xff286432, 0xcb4f3e1e},        {BlendMode::GREEN, 0xffc8b432, 0xcb7ca01e},
        {BlendMode::BLUE, 0xffc864dc, 0xcb7c3eb1}};
    for (const auto& [mode, opaque, translucent] : cases)
    {
        const auto input = [](const Color& color) { return std::make_shared<ColorInput>(40, 40, 40, 40, color); };
        const std::string name = "mode " + std::to_string(static_cast<int>(mode));
        expectNear(at(with(std::make_shared<Blend>(mode, input(ORANGE), input(Color::rgb(40, 180, 220)))), 60, 60), opaque, 2, name);
        expectNear(at(with(std::make_shared<Blend>(mode, input(Color::rgb(200, 100, 50, 0.5)), input(Color::rgb(40, 180, 220, 0.6)))), 60, 60), translucent, 4, name);
    }
    // Without an input, the node itself.
    expectNear(at(with(std::make_shared<Blend>(BlendMode::MULTIPLY, nullptr, std::make_shared<ColorInput>(40, 40, 40, 40, Color::rgb(40, 180, 220))), ORANGE), 60, 60), 0xff1f462b, 2);
}

TEST(EffectTest, ReflectionFadesOut)
{
    expectAlphas(with(std::make_shared<Reflection>()), 60, 80, 0, 3, {0x7f, 0x72, 0x65, 0x58, 0x4b, 0x3f, 0x32, 0x25, 0x19}, 3);
    expectAlphas(with(std::make_shared<Reflection>(4, 0.5, 0.8, 0.1)), 60, 80, 0, 3, {0, 0, 0xb9, 0x9f, 0x83, 0x69, 0x4e, 0x33, 0}, 4);
}

TEST(EffectTest, PerspectiveMovesTheCorners)
{
    const auto image = with(std::make_shared<PerspectiveTransform>(30, 30, 90, 40, 80, 80, 40, 90));
    EXPECT_EQ(at(image, 60, 60), 0xffffffffU);
    EXPECT_EQ(at(image, 32, 60), 0U);
    EXPECT_GT(at(image, 36, 60) >> 24, 200U);
    EXPECT_GT(at(image, 32, 32) >> 24, 200U);
    EXPECT_GT(at(image, 86, 42) >> 24, 200U);
    EXPECT_EQ(at(image, 86, 60), 0U);
}

TEST(EffectTest, DisplacementTakesPixelsFromElsewhere)
{
    auto map = std::make_shared<FloatMap>(40, 40);
    for (int x = 0; x < 40; ++x)
        for (int y = 0; y < 40; ++y)
            map->setSamples(x, y, 0.25F, 0);
    auto displace = std::make_shared<DisplacementMap>(map);
    const auto image = with(displace);
    EXPECT_EQ(at(image, 65, 60), 0xffffffffU);
    EXPECT_EQ(at(image, 75, 60), 0U); // from the right of the node
    displace->setWrap(true);
    EXPECT_EQ(at(with(displace), 75, 60), 0xffffffffU);
    EXPECT_THROW(FloatMap(0, 3), std::invalid_argument);
    EXPECT_THROW(map->setSample(40, 0, 0, 1), std::out_of_range);
}

TEST(EffectTest, LightingUsesTheOpacityAsHeight)
{
    auto lighting = std::make_shared<Lighting>(std::make_shared<Light::Distant>(45, 45, Color::WHITE));
    lighting->setSurfaceScale(5);
    const auto image = with(lighting, ORANGE);
    expectNear(at(image, 60, 60), 0xff945230, 2);
    expectNear(at(image, 40, 60), 0xff180c06, 8); // the left edge turns away from the light
    expectNear(at(image, 60, 77), 0xffad582e, 14);
    const auto flat = with(std::make_shared<Lighting>(std::make_shared<Light::Distant>(0, 30, Color::WHITE)), ORANGE);
    expectNear(at(flat, 60, 60), 0xff66351c, 2);
    expectNear(at(flat, 40, 60), 0xff2a150a, 5);
    const auto point = with(std::make_shared<Lighting>(std::make_shared<Light::Point>(60, 60, 30, Color::WHITE)), ORANGE);
    expectNear(at(point, 60, 60), 0xff5b2f19, 5);
}

TEST(EffectTest, EffectsCanBeInputsAndTellWhenTheyChange)
{
    auto blur = std::make_shared<GaussianBlur>(4);
    auto sepia = std::make_shared<SepiaTone>();
    sepia->setInput(blur);
    const auto node = box(40, 40, 40);
    node->setEffect(sepia);
    EXPECT_EQ(node->getBoundsInLocal(), geometry::Bounds(36, 36, 48, 48));
    blur->setRadius(10);
    EXPECT_EQ(node->getBoundsInLocal(), geometry::Bounds(30, 30, 60, 60));
    EXPECT_THROW(blur->setInput(sepia), std::invalid_argument);
    EXPECT_EQ(blur->getInput(), nullptr);
}

TEST(EffectTest, OpacityAppliesToAGroupAsAWhole)
{
    auto group = std::make_shared<Group>(box(10, 10, 30), box(20, 20, 30));
    group->setOpacity(0.5);
    const auto image = snap(group);
    expectNear(at(image, 15, 15), 0x7f000000, 1);
    expectNear(at(image, 25, 25), 0x7f000000, 1);
}

TEST(EffectTest, ClipsMayHaveAnyForm)
{
    using namespace cnaui::scene::shape;
    auto notched = std::make_shared<Path>(std::make_shared<MoveTo>(0, 0), std::make_shared<LineTo>(100, 0), std::make_shared<LineTo>(50, 50), std::make_shared<LineTo>(100, 100),
                                          std::make_shared<LineTo>(0, 100), std::make_shared<ClosePath>());
    notched->setFill(Color::rgb(0, 0, 0, 0.5));
    auto node = box(0, 0, 100);
    node->setClip(notched);
    auto image = snap(node);
    expectNear(at(image, 20, 50), 0x7f000000, 1);
    EXPECT_EQ(at(image, 90, 50), 0U);

    auto translucent = box(0, 0, 50);
    translucent->setOpacity(0.5);
    node->setClip(translucent);
    image = snap(node);
    expectNear(at(image, 20, 20), 0x7f000000, 1);
    EXPECT_EQ(at(image, 90, 20), 0U);

    node->setClip(std::make_shared<Group>(box(0, 0, 20), box(60, 60, 20)));
    image = snap(node);
    EXPECT_EQ(at(image, 10, 10), 0xff000000U);
    EXPECT_EQ(at(image, 40, 40), 0U);
    EXPECT_EQ(at(image, 70, 70), 0xff000000U);

    auto letter = std::make_shared<text::Text>(10, 90, "L");
    letter->setFont(text::Font(100));
    node->setClip(letter);
    image = snap(node);
    EXPECT_EQ(at(image, 25, 50), 0xff000000U); // the stem
    EXPECT_EQ(at(image, 50, 50), 0U);          // right of it
}

TEST(EffectTest, AnEffectTurnsWithItsNode)
{
    auto node = box(40, 40, 40);
    node->setEffect(std::make_shared<DropShadow>(BlurType::GAUSSIAN, Color::RED, 0, 0, 20, 0));
    node->setRotate(90);
    const auto image = snap(node);
    EXPECT_EQ(at(image, 60, 60), 0xff000000U);
    EXPECT_EQ(at(image, 60, 90), 0xffff0000U); // to the right of the node is now below
    EXPECT_EQ(at(image, 90, 60), 0U);
}

class EffectStyleTest : public test::UiTest
{
};

TEST_F(EffectStyleTest, StyleSheetsDeclareShadows)
{
    auto node = box(40, 40, 40), other = box(0, 0, 10);
    node->setStyle("-fx-effect: dropshadow(gaussian, red, 10, 0.3, 2, 3)");
    other->setStyle("-fx-effect: innershadow(three-pass-box, rgba(0, 0, 0, 0.5), 8, 0.1, 1, 2)");
    show(std::make_shared<Group>(node, other));
    const auto drop = std::dynamic_pointer_cast<DropShadow>(node->getEffect());
    ASSERT_NE(drop, nullptr);
    EXPECT_EQ(drop->getBlurType(), BlurType::GAUSSIAN);
    EXPECT_EQ(drop->getColor(), Color::RED);
    EXPECT_DOUBLE_EQ(drop->getSpread(), 0.3);
    EXPECT_DOUBLE_EQ(drop->getOffsetY(), 3);
    const auto inner = std::dynamic_pointer_cast<InnerShadow>(other->getEffect());
    ASSERT_NE(inner, nullptr);
    EXPECT_DOUBLE_EQ(inner->getChoke(), 0.1);
    EXPECT_DOUBLE_EQ(inner->getRadius(), 8);
    node->getStyleClass().add("again");
    frame();
    EXPECT_EQ(node->getEffect(), drop); // the same object, so nothing is painted again
}
