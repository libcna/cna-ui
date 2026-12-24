// SPDX-License-Identifier: MIT
// The expected pictures are those of JavaFX 21, except where a comment says otherwise.
#include <gtest/gtest.h>

#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/SnapshotParameters.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/Pane.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::layout;
using cnaui::geometry::Insets;
using cnaui::scene::paint::Color;

namespace
{
    /// The picture of a region as text: R, G, B, Y and # for black; small letters for pale colors.
    std::string picture(const std::shared_ptr<Region>& region, double width, double height)
    {
        region->setMinSize(width, height);
        region->setMaxSize(width, height);
        auto root = std::make_shared<Pane>(region);
        const auto scene = std::make_shared<Scene>(root, width, height);
        root->applyCss();
        region->resize(width, height);
        SnapshotParameters parameters;
        parameters.setFill(Color::WHITE);
        parameters.setViewport(cnaui::geometry::Rectangle2D(0, 0, width, height));
        const auto image = region->snapshot(parameters);
        std::string result;
        for (int y = 0; y < static_cast<int>(height); ++y)
        {
            for (int x = 0; x < static_cast<int>(width); ++x)
            {
                const Color c = image->getPixelReader()->getColor(x, y);
                const double hue = c.getHue();
                char letter = c.getSaturation() < 0.1 ? (c.getBrightness() > 0.95 ? '.' : c.getBrightness() > 0.5 ? '-' : '#') : hue < 30 || hue > 330 ? 'R' : hue < 90 ? 'Y' : hue < 180 ? 'G' : 'B';
                if (letter >= 'A' && c.getSaturation() < 0.6)
                    letter = static_cast<char>(letter + 32);
                result += letter;
            }
            result += '\n';
        }
        return result;
    }
    std::string pictureOf(const std::string& style, double width, double height)
    {
        auto region = std::make_shared<Region>();
        region->setStyle(style);
        return picture(region, width, height);
    }
}

namespace
{
    /// Red corners, lime above and below, blue at the sides and yellow in the middle, with black marks.
    std::shared_ptr<cnaui::scene::image::WritableImage> nineParts()
    {
        auto image = std::make_shared<cnaui::scene::image::WritableImage>(9, 9);
        for (int y = 0; y < 9; ++y)
            for (int x = 0; x < 9; ++x)
            {
                const bool cx = x / 3 == 1, cy = y / 3 == 1, dark = (cx && !cy && x == 4) || (cy && !cx && y == 4);
                image->getPixelWriter()->setColor(x, y, dark ? Color::BLACK : cx && cy ? Color::YELLOW : cx ? Color::LIME : cy ? Color::BLUE : Color::RED);
            }
        return image;
    }
    std::string withImage(const BorderWidths& widths, const Insets& insets, const BorderWidths& slices, bool fill, BorderRepeat repeat, double width, double height)
    {
        auto region = std::make_shared<Region>();
        region->setBorder(Border(BorderImage(nineParts(), widths, insets, slices, fill, repeat, repeat)));
        return picture(region, width, height);
    }
}

TEST(Borders, OfAnImage)
{
    const double third = 1.0 / 3;
    EXPECT_EQ(withImage(BorderWidths(3), {}, BorderWidths(3), false, BorderRepeat::STRETCH, 20, 14),
              "RRRYGGGGGGGGGGGGYRRR\n"
              "RRRYGGGGGGGGGGGGYRRR\n"
              "RRRYGGGGGGGGGGGGYRRR\n"
              "BBB..............BBB\n"
              "BBB..............BBB\n"
              "BBB..............BBB\n"
              "BBB..............BBB\n"
              "BBB..............BBB\n"
              "BBB..............BBB\n"
              "BBB..............BBB\n"
              "BBB..............BBB\n"
              "RRRYGGGGGGGGGGGGYRRR\n"
              "RRRYGGGGGGGGGGGGYRRR\n"
              "RRRYGGGGGGGGGGGGYRRR\n");
    EXPECT_EQ(withImage(BorderWidths(5), Insets(1), BorderWidths(third, third, third, third, true, true, true, true), false, BorderRepeat::STRETCH, 20, 14),
              "....................\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              ".RRRRRYGGYYGGYRRRRR.\n"
              ".BBBBB........BBBBB.\n"
              ".BBBBB........BBBBB.\n"
              ".RRRRRYGGYYGGYRRRRR.\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              ".RRRRRGGGGGGGGRRRRR.\n"
              "....................\n");
    EXPECT_EQ(withImage(BorderWidths(), {}, BorderWidths(), false, BorderRepeat::STRETCH, 12, 8),
              "RRRRGGGGRRRR\n"
              "R..........R\n"
              "R..........R\n"
              "B..........B\n"
              "B..........B\n"
              "R..........R\n"
              "R..........R\n"
              "RRRRGGGGRRRR\n");
    // As wide as the slices; repeated copies start in the middle, and spaces are between whole ones.
    const auto line = [](const std::string& text, std::size_t row) { return text.substr(row * 21, 20); };
    const BorderWidths automatic(BorderWidths::AUTO);
    EXPECT_EQ(line(withImage(automatic, {}, BorderWidths(3), true, BorderRepeat::STRETCH, 20, 14), 6), "BBBYYYYYYYYYYYYYYBBB");
    EXPECT_EQ(line(withImage(BorderWidths(3), {}, BorderWidths(3), false, BorderRepeat::REPEAT, 21, 14).erase(20, 1), 0), "RRRG#GG#GG#GG#GG#GRR");
    const auto spaced = withImage(BorderWidths(3), {}, BorderWidths(3), false, BorderRepeat::SPACE, 20, 14);
    EXPECT_EQ(line(spaced, 4), "###..............###");
    EXPECT_EQ(line(spaced, 6), "....................");
    // Not like JavaFX, which draws two wide copies here: as many as fit best, 14 / 3 = 5.
    EXPECT_EQ(line(withImage(BorderWidths(3), {}, BorderWidths(3), false, BorderRepeat::ROUND, 24, 14).erase(20, 4), 0), "RRRG#GG#GG#GG#GG#GG#");
}

TEST(Borders, DashesAndPlaces)
{
    const std::string dashes = "-fx-border-color: red; -fx-border-width: 2; -fx-border-style: ", lines = "-fx-border-insets: 4; " + dashes;
    EXPECT_EQ(pictureOf(dashes + "segments(4, 2) line-cap butt;", 24, 12),
              ".RRRR..RRRR..RRRR..RRRR.\n"
              "RRRRR..RRRR..RRRR..RRRR.\n"
              "RR......................\n"
              "RR....................RR\n"
              "RR....................RR\n"
              "......................RR\n"
              "......................RR\n"
              "RR......................\n"
              "RR......................\n"
              "RR....................RR\n"
              "RR.RRRR..RRRR..RRRR..RRR\n"
              "...RRRR..RRRR..RRRR..RRR\n");
    EXPECT_EQ(pictureOf(dashes + "segments(4, 2) phase 2 line-cap butt;", 24, 12),
              "...RRRR..RRRR..RRRR..RRR\n"
              "RR.RRRR..RRRR..RRRR..RRR\n"
              "RR....................RR\n"
              "........................\n"
              "........................\n"
              "RR....................RR\n"
              "RR....................RR\n"
              "RR....................RR\n"
              "RR....................RR\n"
              "........................\n"
              ".RRRR..RRRR..RRRR..RRRR.\n"
              ".RRRR..RRRR..RRRR..RRRR.\n");
    EXPECT_EQ(pictureOf(lines + "solid centered;", 24, 16),
              "........................\n"
              "........................\n"
              "........................\n"
              "...RRRRRRRRRRRRRRRRRR...\n"
              "...RRRRRRRRRRRRRRRRRR...\n"
              "...RR..............RR...\n"
              "...RR..............RR...\n"
              "...RR..............RR...\n"
              "...RR..............RR...\n"
              "...RR..............RR...\n"
              "...RR..............RR...\n"
              "...RRRRRRRRRRRRRRRRRR...\n"
              "...RRRRRRRRRRRRRRRRRR...\n"
              "........................\n"
              "........................\n"
              "........................\n");
    EXPECT_EQ(pictureOf(lines + "solid outside;", 24, 16),
              "........................\n"
              "........................\n"
              "..RRRRRRRRRRRRRRRRRRRR..\n"
              "..RRRRRRRRRRRRRRRRRRRR..\n"
              "..RR................RR..\n"
              "..RR................RR..\n"
              "..RR................RR..\n"
              "..RR................RR..\n"
              "..RR................RR..\n"
              "..RR................RR..\n"
              "..RR................RR..\n"
              "..RR................RR..\n"
              "..RRRRRRRRRRRRRRRRRRRR..\n"
              "..RRRRRRRRRRRRRRRRRRRR..\n"
              "........................\n"
              "........................\n");
    EXPECT_EQ(pictureOf(lines + "solid inside;", 24, 16),
              "........................\n"
              "........................\n"
              "........................\n"
              "........................\n"
              "....RRRRRRRRRRRRRRRR....\n"
              "....RRRRRRRRRRRRRRRR....\n"
              "....RR............RR....\n"
              "....RR............RR....\n"
              "....RR............RR....\n"
              "....RR............RR....\n"
              "....RRRRRRRRRRRRRRRR....\n"
              "....RRRRRRRRRRRRRRRR....\n"
              "........................\n"
              "........................\n"
              "........................\n"
              "........................\n");
    // Fractions of the size.
    const auto wide = pictureOf("-fx-border-color: red; -fx-border-width: 10% 20%;", 20, 20);
    EXPECT_EQ(wide.substr(0, 63), "RRRRRRRRRRRRRRRRRRRR\nRRRRRRRRRRRRRRRRRRRR\nRRRR............RRRR\n");
}

TEST(Borders, SidesOfTheirOwn)
{
    const auto text = pictureOf("-fx-border-color: red blue lime yellow; -fx-border-width: 1 2 3 4; -fx-border-style: solid solid solid none;", 24, 16);
    EXPECT_EQ(text.substr(5 * 25, 24), "......................BB");
    EXPECT_EQ(text.substr(15 * 25, 24), "GGGGGGGGGGGGGGGGGGGGGGGG");
    const auto dotted = pictureOf("-fx-border-color: red; -fx-border-width: 2; -fx-border-style: none none none dotted;", 24, 12);
    for (std::size_t row = 0; row < 12; ++row)
        EXPECT_EQ(dotted.substr(row * 25 + 2, 22), std::string(22, '.'));
    // A dot shorter than a unit of the rasterizer has crashed it.
    EXPECT_NE(pictureOf("-fx-border-color: red; -fx-border-width: 0.5; -fx-border-style: dotted;", 24, 12), "");
}

TEST(Borders, InsetsAndOutsets) // the numbers of JavaFX 21
{
    using cnaui::scene::shape::StrokeLineCap;
    using cnaui::scene::shape::StrokeLineJoin;
    using cnaui::scene::shape::StrokeType;
    const auto of = [](StrokeType type, double insets) {
        return Border(BorderStroke(Color::RED, BorderStrokeStyle(type, StrokeLineJoin::MITER, StrokeLineCap::BUTT, 10, 0, {}), CornerRadii::EMPTY, BorderWidths(4), Insets(insets)));
    };
    EXPECT_EQ(of(StrokeType::OUTSIDE, -3).getOutsets(), Insets(7));
    EXPECT_EQ(of(StrokeType::OUTSIDE, -3).getInsets(), Insets());
    EXPECT_EQ(of(StrokeType::CENTERED, 1).getOutsets(), Insets(1));
    EXPECT_EQ(of(StrokeType::CENTERED, 1).getInsets(), Insets(3));
    const Background background(std::vector{BackgroundFill(Color::RED, CornerRadii(5), Insets(-3)), BackgroundFill(Color::RED, CornerRadii::EMPTY, Insets(2, -6, 1, 0))});
    EXPECT_EQ(background.getOutsets(), Insets(3, 6, 3, 3));
    EXPECT_FALSE(background.isFillPercentageBased());
    EXPECT_TRUE(Background(BackgroundFill(Color::RED, CornerRadii(50, true), Insets())).isFillPercentageBased());
    EXPECT_EQ(BorderStrokeStyle::DASHED.getDashArray(), (std::vector<double>{2, 1.4}));
    EXPECT_EQ(BorderStrokeStyle::DOTTED.getLineCap(), StrokeLineCap::ROUND);

    const auto region = std::make_shared<Region>();
    std::vector<Insets> insets;
    region->insetsProperty().addListener([&](const auto&, const Insets&, const Insets& now) { insets.push_back(now); });
    region->setPadding(Insets(2));
    region->setBorder(of(StrokeType::INSIDE, 0));
    EXPECT_EQ(insets, (std::vector{Insets(2), Insets(6)}));
}

TEST(Borders, ReadFromStyleSheets)
{
    const auto region = std::make_shared<Region>();
    region->setStyle("-fx-border-color: red; -fx-border-style: segments(4, 2) phase 1 centered line-join round line-cap round; -fx-border-image-source: url(\"missing.png\");"
                     "-fx-border-image-slice: 25% fill; -fx-border-image-width: 3 auto; -fx-border-image-insets: 1; -fx-border-image-repeat: round space;"
                     "-fx-background-image: url(\"missing.png\"); -fx-background-position: right 2 bottom 25%;");
    const auto scene = std::make_shared<Scene>(std::make_shared<Pane>(region), 10, 10);
    scene->getRoot()->applyCss();
    const auto& style = region->getBorder().getStrokes().at(0).getLeftStyle();
    EXPECT_EQ(style.getType(), cnaui::scene::shape::StrokeType::CENTERED);
    EXPECT_EQ(style.getLineJoin(), cnaui::scene::shape::StrokeLineJoin::ROUND);
    EXPECT_EQ(style.getLineCap(), cnaui::scene::shape::StrokeLineCap::ROUND);
    EXPECT_EQ(style.getDashOffset(), 1);
    EXPECT_EQ(style.getDashArray(), (std::vector<double>{4, 2}));
    const auto& image = region->getBorder().getImages().at(0);
    EXPECT_EQ(image.getSlices(), BorderWidths(0.25, 0.25, 0.25, 0.25, true, true, true, true));
    EXPECT_TRUE(image.isFilled());
    EXPECT_EQ(image.getWidths(), BorderWidths(3, BorderWidths::AUTO, 3, BorderWidths::AUTO));
    EXPECT_EQ(image.getInsets(), Insets(1));
    EXPECT_EQ(image.getRepeatX(), BorderRepeat::ROUND);
    EXPECT_EQ(image.getRepeatY(), BorderRepeat::SPACE);
    EXPECT_EQ(region->getBackground().getImages().at(0).getPosition(), BackgroundPosition(cnaui::geometry::Side::RIGHT, 2, false, cnaui::geometry::Side::BOTTOM, 0.25, true));
}

TEST(Borders, BackgroundImageFromTheFarSides)
{
    const auto region = std::make_shared<Region>();
    region->setBackground(Background(BackgroundImage{nineParts(), BackgroundRepeat::NO_REPEAT, BackgroundRepeat::NO_REPEAT,
                                                     BackgroundPosition(cnaui::geometry::Side::RIGHT, 2, false, cnaui::geometry::Side::BOTTOM, 3, false), BackgroundSize::DEFAULT}));
    const auto text = picture(region, 20, 18);
    EXPECT_EQ(text.substr(5 * 21, 20), "....................");
    EXPECT_EQ(text.substr(6 * 21, 20), ".........RRRG#GRRR..");
    EXPECT_EQ(text.substr(14 * 21, 20), ".........RRRG#GRRR..");
    EXPECT_EQ(text.substr(15 * 21, 20), "....................");
}

TEST(Backgrounds, CornersAreQuartersOfEllipses)
{
    const CornerRadii radii(6, 2, 2, 6, 6, 2, 2, 6, false, false, false, false, false, false, false, false);
    EXPECT_EQ(radii.getTopLeftHorizontalRadius(), 6);
    EXPECT_EQ(radii.getTopLeftVerticalRadius(), 2);
    EXPECT_EQ(radii.getBottomRightVerticalRadius(), 2);
    EXPECT_FALSE(radii.isUniform());
    EXPECT_TRUE(CornerRadii(3).isUniform());
    EXPECT_TRUE(CornerRadii(0, 0, 0, 0, 0, 0, 0, 0, false, true, false, false, false, false, false, false).isTopLeftVerticalRadiusAsPercentage());

    auto region = std::make_shared<Region>();
    region->setBackground(Background(BackgroundFill(Color::RED, radii, Insets())));
    const std::string image = picture(region, 12, 8);
    const auto at = [&](int x, int y) { return image[static_cast<std::size_t>(y * 13 + x)]; };
    EXPECT_EQ(at(0, 0), '.');
    EXPECT_EQ(at(0, 3), 'R') << image; // a circle of radius 6 would leave this out
    EXPECT_EQ(at(4, 0), 'R') << image;
    EXPECT_EQ(at(11, 7), '.');

    const Background two(BackgroundFill(Color::RED, radii, Insets()), BackgroundFill(Color::BLUE, CornerRadii(), Insets(2)));
    EXPECT_EQ(two.getFills().size(), 2U);
    const Border lines(BorderStroke(Color::RED, BorderStrokeStyle::SOLID, CornerRadii(), BorderWidths(1)), BorderStroke(Color::BLUE, BorderStrokeStyle::SOLID, CornerRadii(), BorderWidths(2)));
    EXPECT_EQ(lines.getStrokes().size(), 2U);

    // The members in the order of JavaFX's constructors.
    const BackgroundSize size(50, 20, true, false, false, true);
    EXPECT_TRUE(size.isWidthAsPercentage());
    EXPECT_TRUE(size.isCover());
    const BackgroundImage tiled(nullptr, BackgroundRepeat::NO_REPEAT, BackgroundRepeat::REPEAT, BackgroundPosition(), size);
    EXPECT_EQ(tiled.getRepeatX(), BackgroundRepeat::NO_REPEAT);
    EXPECT_EQ(tiled.getSize(), size);
}

TEST(Backgrounds, VerticalRadiiInCss)
{
    const std::string image = pictureOf("-fx-background-color: red; -fx-background-radius: 6 / 2;", 12, 8);
    const auto at = [&](int x, int y) { return image[static_cast<std::size_t>(y * 13 + x)]; };
    EXPECT_EQ(at(0, 0), '.');
    EXPECT_EQ(at(0, 3), 'R') << image;
    EXPECT_EQ(at(11, 4), 'R') << image;
    auto region = std::make_shared<Region>();
    region->setStyle("-fx-background-color: red; -fx-background-radius: 1 2 3 4 / 5 6;");
    (void)picture(region, 20, 20);
    const auto radii = region->getBackground().getFills().at(0).getRadii();
    EXPECT_EQ(radii.getBottomLeftHorizontalRadius(), 4);
    EXPECT_EQ(radii.getTopRightVerticalRadius(), 6);
    EXPECT_EQ(radii.getBottomRightVerticalRadius(), 5);
}

// JavaFX 21, tools/javafx-probes/BorderImageStrokeLab.java (borderimagestroke-fx.txt), found with BorderImageTest of Learn
// JavaFX 17: a border with an image that has loaded draws the image alone, not its strokes.
TEST(Borders, AnImageTakesThePlaceOfTheStrokesLikeJavaFX)
{
    const BorderStroke black(Color::BLACK, BorderStrokeStyle::SOLID, CornerRadii::EMPTY, BorderWidths(1));
    const BorderImage image(nineParts(), BorderWidths(3), Insets(5), BorderWidths(3), false, BorderRepeat::STRETCH, BorderRepeat::STRETCH);
    auto strokeAlone = std::make_shared<Region>();
    strokeAlone->setBorder(Border(black));
    auto both = std::make_shared<Region>();
    both->setBorder(Border({black}, {image}));
    // stroke alone: the pixels on the line are black; stroke and image: white
    EXPECT_EQ(picture(strokeAlone, 20, 14).substr(0, 21), "####################\n");
    EXPECT_EQ(picture(both, 20, 14).substr(0, 21), "....................\n");
    auto broken = std::make_shared<Region>();
    broken->setBorder(Border({black}, {BorderImage(std::make_shared<cnaui::scene::image::Image>("/nowhere/missing.png"), BorderWidths(3), Insets(5), BorderWidths(3),
                                                   false, BorderRepeat::STRETCH, BorderRepeat::STRETCH)}));
    EXPECT_EQ(picture(broken, 20, 14).substr(0, 21), "####################\n"); // an image that did not load draws nothing
}
