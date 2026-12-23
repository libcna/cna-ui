// SPDX-License-Identifier: MIT
// The sizes of images that are loaded with a wanted size, what a failed image tells, and the bounds of image views, next
// to JavaFX 21 (~/deps/cnaui-javafx-probes/ImageLab.java). Its output stands below; the picture is 40 x 20 pixels.
#include "UiFixture.hpp"

#include <cstdio>
#include <format>
#include <fstream>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"

using namespace cnaui::scene::image;
using cnaui::detail::javaText;
using cnaui::geometry::Rectangle2D;

namespace
{
    const char* const JAVAFX = R"fx(
# loading
wanted 0.0 x 0.0 stretched: 40.00 x 20.00 requested 0.0 x 0.0 preserve false smooth true error false progress 1.0
wanted 0.0 x 0.0 keeping the ratio: 40.00 x 20.00 requested 0.0 x 0.0 preserve true smooth true error false progress 1.0
wanted 80.0 x 0.0 stretched: 80.00 x 20.00 requested 80.0 x 0.0 preserve false smooth true error false progress 1.0
wanted 80.0 x 0.0 keeping the ratio: 80.00 x 40.00 requested 80.0 x 0.0 preserve true smooth true error false progress 1.0
wanted 0.0 x 10.0 stretched: 40.00 x 10.00 requested 0.0 x 10.0 preserve false smooth true error false progress 1.0
wanted 0.0 x 10.0 keeping the ratio: 20.00 x 10.00 requested 0.0 x 10.0 preserve true smooth true error false progress 1.0
wanted 80.0 x 80.0 stretched: 80.00 x 80.00 requested 80.0 x 80.0 preserve false smooth true error false progress 1.0
wanted 80.0 x 80.0 keeping the ratio: 80.00 x 40.00 requested 80.0 x 80.0 preserve true smooth true error false progress 1.0
wanted 20.0 x 20.0 stretched: 20.00 x 20.00 requested 20.0 x 20.0 preserve false smooth true error false progress 1.0
wanted 20.0 x 20.0 keeping the ratio: 20.00 x 10.00 requested 20.0 x 20.0 preserve true smooth true error false progress 1.0
wanted 10.0 x 40.0 stretched: 10.00 x 40.00 requested 10.0 x 40.0 preserve false smooth true error false progress 1.0
wanted 10.0 x 40.0 keeping the ratio: 10.00 x 5.00 requested 10.0 x 40.0 preserve true smooth true error false progress 1.0
wanted -5.0 x 30.0 stretched: 40.00 x 30.00 requested -5.0 x 30.0 preserve false smooth true error false progress 1.0
wanted -5.0 x 30.0 keeping the ratio: 60.00 x 30.00 requested -5.0 x 30.0 preserve true smooth true error false progress 1.0
wanted 0.4 x 0.4 stretched: 40.00 x 20.00 requested 0.4 x 0.4 preserve false smooth true error false progress 1.0
wanted 0.4 x 0.4 keeping the ratio: 40.00 x 20.00 requested 0.4 x 0.4 preserve true smooth true error false progress 1.0
wanted 100.6 x 0.0 stretched: 101.00 x 20.00 requested 100.6 x 0.0 preserve false smooth true error false progress 1.0
wanted 100.6 x 0.0 keeping the ratio: 101.00 x 51.00 requested 100.6 x 0.0 preserve true smooth true error false progress 1.0
plain: 40.00 x 20.00 url true background false smooth false preserve false progress 1.0 exception null
missing file: 0.00 x 0.00 error true progress 1.0 exception FileNotFoundException reader null
not a picture: 0.00 x 0.00 error true progress 1.0 exception ImageStorageException
url : !IllegalArgumentException
url no scheme and no file.png: !IllegalArgumentException
url null: !NullPointerException
pixels: ff000040 ffeae440 0x3c3c40ff format BYTE_BGRA_PRE
pixel 40,0: !IndexOutOfBoundsException
pixel -1,0: !IndexOutOfBoundsException
pixel 0,20: !IndexOutOfBoundsException
writable: 3.00 x 2.00 first 0 format BYTE_BGRA_PRE writer BYTE_BGRA_PRE progress 1.0 url null
writable 0 x 5: !IllegalArgumentException
writable 5 x 0: !IllegalArgumentException
writable -1 x 5: !IllegalArgumentException
writable from a part: 4.00 x 3.00 first ff3c3c40
part outside: made
# views
fit 0.0 x 0.0 stretched: 40.00 x 20.00 pref 40.00 x 20.00 min 40.00 max 40.00 resizable false
fit 80.0 x 0.0 stretched: 80.00 x 20.00 pref 80.00 x 20.00 min 80.00 max 80.00 resizable false
fit 0.0 x 10.0 stretched: 40.00 x 10.00 pref 40.00 x 10.00 min 40.00 max 40.00 resizable false
fit 80.0 x 80.0 stretched: 80.00 x 80.00 pref 80.00 x 80.00 min 80.00 max 80.00 resizable false
fit 80.0 x 0.0 keeping the ratio: 80.00 x 40.00 pref 80.00 x 40.00 min 80.00 max 80.00 resizable false
fit 0.0 x 10.0 keeping the ratio: 20.00 x 10.00 pref 20.00 x 10.00 min 20.00 max 20.00 resizable false
fit 80.0 x 80.0 keeping the ratio: 80.00 x 40.00 pref 80.00 x 40.00 min 80.00 max 80.00 resizable false
fit 10.0 x 80.0 keeping the ratio: 10.00 x 5.00 pref 10.00 x 5.00 min 10.00 max 10.00 resizable false
fit -1.0 x -1.0 keeping the ratio: 40.00 x 20.00 pref 40.00 x 20.00 min 40.00 max 40.00 resizable false
fit 0.0 x 0.0 stretched viewport 10.0,5.0 20.0x10.0: 20.00 x 10.00 pref 20.00 x 10.00 min 20.00 max 20.00 resizable false
fit 80.0 x 0.0 keeping the ratio viewport 10.0,5.0 20.0x10.0: 80.00 x 40.00 pref 80.00 x 40.00 min 80.00 max 80.00 resizable false
fit 80.0 x 80.0 stretched viewport 10.0,5.0 20.0x10.0: 80.00 x 80.00 pref 80.00 x 80.00 min 80.00 max 80.00 resizable false
fit 0.0 x 0.0 stretched viewport 30.0,10.0 20.0x20.0: 20.00 x 20.00 pref 20.00 x 20.00 min 20.00 max 20.00 resizable false
fit 0.0 x 0.0 stretched viewport 0.0,0.0 0.0x0.0: 40.00 x 20.00 pref 40.00 x 20.00 min 40.00 max 40.00 resizable false
fit 50.0 x 50.0 keeping the ratio viewport -10.0,-10.0 30.0x30.0: 50.00 x 50.00 pref 50.00 x 50.00 min 50.00 max 50.00 resizable false
no image: 0.00 x 0.00 smooth true preserve false fit 0.0 viewport null x 0.0
moved: 7.0,3.0 7.00 contains true false
view of a failed image: 30.00 x 0.00
)fx";

    std::string javafx(const std::string& name)
    {
        const std::string all = JAVAFX;
        const auto at = all.find("\n" + name + ": ");
        if (at == std::string::npos)
            return "(JavaFX has no line " + name + ")";
        const auto from = at + name.size() + 3;
        return all.substr(from, all.find('\n', from) - from);
    }
    std::string n(double v) { return std::format("{:.2f}", v); }
    const char* truth(bool value) { return value ? "true" : "false"; }
}

class ImagesLikeJavaFX : public cnaui::test::UiTest
{
protected:
    std::string path = ::testing::TempDir() + "cnaui-forty.bmp";
    void SetUp() override
    {
        UiTest::SetUp();
        // 40 x 20 pixels of 24 bits, bottom row first: red grows to the right, green downwards, blue is 0x40.
        std::string data("BM", 2);
        const auto number = [&](std::uint32_t value, int bytes) {
            for (int i = 0; i < bytes; ++i)
                data += static_cast<char>((value >> (8 * i)) & 0xff);
        };
        number(54 + 40 * 20 * 3, 4);
        number(0, 4);
        number(54, 4);
        number(40, 4);
        number(40, 4);
        number(20, 4);
        number(1, 2);
        number(24, 2);
        number(0, 4);
        number(40 * 20 * 3, 4);
        number(0, 16);
        for (int y = 19; y >= 0; --y)
            for (int x = 0; x < 40; ++x)
            {
                data += static_cast<char>(0x40);
                data += static_cast<char>(y * 12);
                data += static_cast<char>(x * 6);
            }
        std::ofstream(path, std::ios::binary) << data;
    }
    void TearDown() override
    {
        std::remove(path.c_str());
        UiTest::TearDown();
    }
};

TEST_F(ImagesLikeJavaFX, LoadingWithAWantedSize)
{
    const double wanted[][2] = {{0, 0}, {80, 0}, {0, 10}, {80, 80}, {20, 20}, {10, 40}, {-5, 30}, {0.4, 0.4}, {100.6, 0}};
    for (const auto& w : wanted)
        for (const bool ratio : {false, true})
        {
            const Image image(path, w[0], w[1], ratio, true);
            const std::string name = "wanted " + javaText(w[0]) + " x " + javaText(w[1]) + (ratio ? " keeping the ratio" : " stretched");
            EXPECT_EQ(n(image.getWidth()) + " x " + n(image.getHeight()) + " requested " + javaText(image.getRequestedWidth()) + " x " + javaText(image.getRequestedHeight()) + " preserve " +
                          truth(image.isPreserveRatio()) + " smooth " + truth(image.isSmooth()) + " error " + truth(image.isError()) + " progress " + javaText(image.getProgress()),
                      javafx(name))
                << name;
        }
    const Image plain(path);
    EXPECT_EQ(plain.getWidth(), 40);
    EXPECT_EQ(plain.getHeight(), 20);
    EXPECT_FALSE(plain.isBackgroundLoading());
    EXPECT_FALSE(plain.isSmooth()); // as the line "plain" of JavaFX tells
    EXPECT_FALSE(plain.isPreserveRatio());
    EXPECT_EQ(plain.getProgress(), 1);
    const Image missing(path + ".missing");
    EXPECT_EQ(n(missing.getWidth()) + " x " + n(missing.getHeight()) + " error " + truth(missing.isError()) + " progress " + javaText(missing.getProgress()) + " reader " +
                  (missing.getPixelReader() ? "set" : "null"),
              "0.00 x 0.00 error true progress 1.0 reader null");
    const std::string text = ::testing::TempDir() + "cnaui-not-a-picture.png";
    std::ofstream(text) << "not a picture";
    const Image broken(text);
    EXPECT_TRUE(broken.isError());
    EXPECT_EQ(broken.getWidth(), 0);
    EXPECT_EQ(broken.getProgress(), 1);
    std::remove(text.c_str());

    const auto reader = plain.getPixelReader();
    ASSERT_TRUE(reader);
    EXPECT_EQ(std::format("{:x} {:x} ", reader->getArgb(0, 0), reader->getArgb(39, 19)) + reader->getColor(10, 5).toString(), "ff000040 ffeae440 0x3c3c40ff");
    EXPECT_EQ(reader->getPixelFormat().getType(), PixelFormat::Type::BYTE_BGRA_PRE);
    EXPECT_THROW((void)reader->getArgb(40, 0), std::out_of_range);
    EXPECT_THROW((void)reader->getArgb(-1, 0), std::out_of_range);
    EXPECT_THROW((void)reader->getArgb(0, 20), std::out_of_range);
    const WritableImage writable(3, 2);
    EXPECT_EQ(writable.getWidth(), 3);
    EXPECT_EQ(writable.getHeight(), 2);
    EXPECT_EQ(writable.getPixelReader()->getArgb(0, 0), 0U);
    EXPECT_EQ(writable.getPixelWriter()->getPixelFormat().getType(), PixelFormat::Type::BYTE_BGRA_PRE);
    EXPECT_EQ(writable.getProgress(), 1);
    EXPECT_TRUE(writable.getUrl().empty());
    EXPECT_THROW(WritableImage(0, 5), std::invalid_argument);
    EXPECT_THROW(WritableImage(5, 0), std::invalid_argument);
    EXPECT_THROW(WritableImage(-1, 5), std::invalid_argument);
    const WritableImage part(*reader, 10, 5, 4, 3);
    EXPECT_EQ(part.getWidth(), 4);
    EXPECT_EQ(part.getHeight(), 3);
    EXPECT_EQ(part.getPixelReader()->getArgb(0, 0), 0xff3c3c40U);
}

TEST_F(ImagesLikeJavaFX, BoundsOfViews)
{
    const auto plain = std::make_shared<Image>(path);
    struct Case
    {
        double width, height;
        bool ratio;
        std::optional<Rectangle2D> port;
    };
    const Case cases[] = {{0, 0, false, {}},
                          {80, 0, false, {}},
                          {0, 10, false, {}},
                          {80, 80, false, {}},
                          {80, 0, true, {}},
                          {0, 10, true, {}},
                          {80, 80, true, {}},
                          {10, 80, true, {}},
                          {-1, -1, true, {}},
                          {0, 0, false, Rectangle2D(10, 5, 20, 10)},
                          {80, 0, true, Rectangle2D(10, 5, 20, 10)},
                          {80, 80, false, Rectangle2D(10, 5, 20, 10)},
                          {0, 0, false, Rectangle2D(30, 10, 20, 20)},
                          {0, 0, false, Rectangle2D(0, 0, 0, 0)},
                          {50, 50, true, Rectangle2D(-10, -10, 30, 30)}};
    for (const auto& c : cases)
    {
        ImageView view(plain);
        view.setFitWidth(c.width);
        view.setFitHeight(c.height);
        view.setPreserveRatio(c.ratio);
        std::string name = "fit " + javaText(c.width) + " x " + javaText(c.height) + (c.ratio ? " keeping the ratio" : " stretched");
        if (c.port)
        {
            view.setViewport(*c.port);
            name += " viewport " + javaText(c.port->getMinX()) + "," + javaText(c.port->getMinY()) + " " + javaText(c.port->getWidth()) + "x" + javaText(c.port->getHeight());
        }
        EXPECT_EQ(n(view.getLayoutBounds().getWidth()) + " x " + n(view.getLayoutBounds().getHeight()) + " pref " + n(view.prefWidth(-1)) + " x " + n(view.prefHeight(-1)) + " min " +
                      n(view.minWidth(-1)) + " max " + n(view.maxWidth(-1)) + " resizable " + truth(view.isResizable()),
                  javafx(name))
            << name;
    }
    ImageView empty;
    EXPECT_EQ(empty.getLayoutBounds().getWidth(), 0);
    EXPECT_EQ(empty.getLayoutBounds().getHeight(), 0);
    EXPECT_TRUE(empty.isSmooth());
    EXPECT_FALSE(empty.isPreserveRatio());
    ImageView moved(plain);
    moved.setX(7);
    moved.setY(3);
    EXPECT_EQ(moved.getLayoutBounds().getMinX(), 7);
    EXPECT_EQ(moved.getLayoutBounds().getMinY(), 3);
    EXPECT_EQ(moved.getBoundsInParent().getMinX(), 7);
    EXPECT_TRUE(moved.contains(8, 4));
    EXPECT_FALSE(moved.contains(1, 1));
    ImageView failed(std::make_shared<Image>(path + ".missing"));
    failed.setFitWidth(30);
    EXPECT_EQ(n(failed.getLayoutBounds().getWidth()) + " x " + n(failed.getLayoutBounds().getHeight()), javafx("view of a failed image"));
}
