// SPDX-License-Identifier: MIT
// Sizes and colors were observed in JavaFX 21.
#include "UiFixture.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/SnapshotParameters.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::image;
using cnaui::scene::paint::Color;
using cnaui::scene::control::Button;
using cnaui::scene::shape::Circle;
using cnaui::scene::shape::Rectangle;

class Images : public cnaui::test::UiTest
{
};

TEST_F(Images, PixelsCanBeSetAndRead)
{
    WritableImage image(4, 3);
    const auto reader = image.getPixelReader();
    const auto writer = image.getPixelWriter();
    EXPECT_EQ(reader->getPixelFormat().getType(), PixelFormat::Type::BYTE_BGRA_PRE);
    EXPECT_EQ(reader->getArgb(0, 0), 0U);
    writer->setColor(1, 1, Color(1, 0.5, 0, 0.5));
    EXPECT_EQ(reader->getArgb(1, 1), 0x80ff8000U);
    writer->setArgb(0, 0, 0x80ff0000U);
    EXPECT_EQ(reader->getArgb(0, 0), 0x80ff0000U);
    EXPECT_THROW((void)reader->getArgb(9, 9), std::out_of_range);
    EXPECT_THROW(writer->setArgb(9, 9, 0), std::out_of_range);
    EXPECT_THROW(WritableImage(0, 3), std::invalid_argument);

    std::vector<std::uint32_t> block(4);
    reader->getPixels(0, 0, 2, 2, PixelFormat::getIntArgbInstance(), block, 0, 2);
    std::vector<std::uint32_t> same(4);
    reader->getPixels(0, 0, 2, 2, PixelFormat::getIntArgbInstance(), same, 2);
    EXPECT_EQ(same, block);
    EXPECT_EQ(block, (std::vector<std::uint32_t>{0x80ff0000U, 0, 0, 0x80ff8000U}));
    EXPECT_THROW(reader->getPixels(0, 0, 3, 2, PixelFormat::getIntArgbInstance(), block, 0, 3), std::out_of_range);
    std::vector<unsigned char> bytes(16);
    EXPECT_THROW(reader->getPixels(0, 0, 2, 2, PixelFormat::getIntArgbInstance(), bytes, 0, 8), std::invalid_argument);
    reader->getPixels(0, 0, 2, 2, PixelFormat::getByteBgraInstance(), bytes, 0, 8);
    EXPECT_EQ(bytes[2], 255);
    EXPECT_EQ(bytes[3], 128);
    const std::vector<unsigned char> rgb{1, 2, 3, 4, 5, 6};
    writer->setPixels(2, 0, 1, 2, PixelFormat::getByteRgbInstance(), rgb, 0, 3);
    EXPECT_EQ(reader->getArgb(2, 1), 0xff040506U);

    const WritableImage copy(*reader, 1, 0, 2, 2);
    EXPECT_EQ(copy.getWidth(), 2);
    EXPECT_EQ(copy.getPixelReader()->getArgb(0, 1), 0x80ff8000U);
}

TEST_F(Images, WritingShowsTheNewPixels)
{
    auto image = std::make_shared<WritableImage>(4, 4);
    show(std::make_shared<cnaui::scene::layout::StackPane>(std::make_shared<ImageView>(image)));
    (void)host.frame();
    EXPECT_FALSE(host.isFrameNeeded());
    image->getPixelWriter()->setArgb(0, 0, 0xffffffffU);
    EXPECT_TRUE(host.isFrameNeeded());
}

TEST_F(Images, SnapshotOfANode)
{
    auto node = std::make_shared<Rectangle>(10, 10, 20.5, 10);
    node->setFill(Color::RED);
    node->setTranslateX(5);
    const Group group(node);
    const auto plain = node->snapshot(nullptr, nullptr);
    EXPECT_EQ(plain->getWidth(), 21);
    EXPECT_EQ(plain->getHeight(), 10);
    EXPECT_EQ(plain->getPixelReader()->getArgb(0, 0), 0xffff0000U);
    EXPECT_EQ(plain->getPixelReader()->getArgb(19, 9), 0xffff0000U);

    SnapshotParameters parameters;
    parameters.setFill(Color::TRANSPARENT);
    parameters.setTransform(std::make_shared<transform::Scale>(2, 2));
    EXPECT_EQ(node->snapshot(parameters)->getWidth(), 41);
    parameters.setTransform(nullptr);
    parameters.setViewport(cnaui::geometry::Rectangle2D(0, 0, 40, 30));
    const auto view = node->snapshot(parameters);
    EXPECT_EQ(view->getWidth(), 40);
    EXPECT_EQ(view->getPixelReader()->getArgb(16, 12), 0xffff0000U);
    EXPECT_EQ(view->getPixelReader()->getArgb(5, 5), 0U);

    auto small = std::make_shared<WritableImage>(3, 3);
    EXPECT_EQ(node->snapshot(nullptr, small), small);
    EXPECT_EQ(small->getPixelReader()->getArgb(2, 2), 0xffff0000U);
}

TEST_F(Images, SnapshotHasSoftEdgesWithoutSeams)
{
    auto circle = std::make_shared<Circle>(20, 20, 20);
    circle->setFill(Color(0, 0, 1, 0.5));
    SnapshotParameters parameters;
    parameters.setFill(Color::TRANSPARENT);
    const auto image = circle->snapshot(parameters);
    const auto reader = image->getPixelReader();
    double area = 0;
    for (int y = 0; y < 40; ++y)
        for (int x = 0; x < 40; ++x)
        {
            const auto alpha = reader->getArgb(x, y) >> 24;
            area += alpha / 127.5;
            EXPECT_LE(alpha, 129U) << x << ' ' << y; // painted once
            if (std::hypot(x - 19.5, y - 19.5) < 18)
            {
                EXPECT_GE(alpha, 126U) << x << ' ' << y;
            }
        }
    EXPECT_NEAR(area, 3.14159 * 400, 15);
}

TEST_F(Images, SnapshotOfASceneAndAControl)
{
    auto button = std::make_shared<Button>("Hello");
    show(std::make_shared<cnaui::scene::layout::StackPane>(button), 60, 40);
    const auto all = scene->snapshot();
    EXPECT_EQ(all->getWidth(), 60);
    EXPECT_EQ(all->getHeight(), 40);
    const auto image = button->snapshot();
    int dark = 0;
    for (int y = 0; y < image->getHeight(); ++y)
        for (int x = 0; x < image->getWidth(); ++x)
            dark += image->getPixelReader()->getColor(x, y).getBrightness() < 0.4;
    EXPECT_GT(dark, 20); // the text
}

TEST_F(Images, LoadingWithASize)
{
    const std::string path = ::testing::TempDir() + "cnaui-image-test.bmp";
    {
        // 4 x 2 pixels, 24 bits, left half black and right half white
        std::string data("BM\x4e\0\0\0\0\0\0\0\x36\0\0\0\x28\0\0\0\4\0\0\0\2\0\0\0\1\0\x18\0\0\0\0\0\x18\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 54);
        for (int row = 0; row < 2; ++row)
            data += std::string(6, '\0') + std::string(6, '\xff');
        std::ofstream(path, std::ios::binary) << data;
    }
    const Image original(path);
    ASSERT_FALSE(original.isError()) << original.getException();
    EXPECT_EQ(original.getWidth(), 4);
    EXPECT_EQ(original.getProgress(), 1);
    const Image fitted(path, 8, 8, true, true);
    EXPECT_EQ(fitted.getWidth(), 8);
    EXPECT_EQ(fitted.getHeight(), 4);
    EXPECT_EQ(fitted.getRequestedHeight(), 8);
    EXPECT_EQ(fitted.getPixelReader()->getArgb(0, 0), 0xff000000U);
    EXPECT_EQ(fitted.getPixelReader()->getArgb(7, 3), 0xffffffffU);
    const Image small(path, 1, 0, false, true);
    EXPECT_EQ(small.getHeight(), 2);
    EXPECT_NEAR(small.getPixelReader()->getColor(0, 0).getRed(), 0.5, 0.01);
    const Image missing("/no/such/file.png", 5, 5, true, false);
    EXPECT_TRUE(missing.isError());
    EXPECT_EQ(missing.getWidth(), 0);
    EXPECT_EQ(missing.getPixelReader(), nullptr);
    std::remove(path.c_str());
}

TEST_F(Images, FormatsWriteStraightColors)
{
    std::vector<std::uint32_t> ints(4);
    PixelFormat::getIntArgbPreInstance().setArgb(ints, 1, 1, 2, 0x80ff0000U);
    EXPECT_EQ(ints[3], 0x80800000U);
    PixelFormat::getIntArgbInstance().setArgb(ints, 0, 0, 2, 0x80ff0000U);
    EXPECT_EQ(ints[0], 0x80ff0000U);
    std::vector<unsigned char> bytes(8);
    PixelFormat::getByteBgraInstance().setArgb(bytes, 1, 0, 8, 0x80ff4020U);
    EXPECT_EQ(std::vector<unsigned char>(bytes.begin() + 4, bytes.end()), (std::vector<unsigned char>{0x20, 0x40, 0xff, 0x80}));
    EXPECT_THROW(PixelFormat::getByteBgraInstance().setArgb(ints, 0, 0, 2, 0), std::invalid_argument);
    EXPECT_THROW(PixelFormat::getIntArgbInstance().setArgb(ints, 2, 1, 2, 0), std::out_of_range);
}

TEST_F(Images, ShowThePixelsOfABuffer)
{
    std::vector<std::uint32_t> memory(4 * 2, 0xff0000ffU);
    auto buffer = std::make_shared<PixelBuffer<std::uint32_t>>(4, 2, memory, PixelFormat::getIntArgbPreInstance());
    WritableImage image(buffer);
    EXPECT_EQ(image.getWidth(), 4);
    EXPECT_EQ(image.getPixelReader()->getArgb(3, 1), 0xff0000ffU);
    EXPECT_THROW((void)image.getPixelWriter(), std::logic_error);
    // Only the area that the callback names is taken over.
    buffer->updateBuffer([](auto& b) {
        std::ranges::fill(b.getBuffer(), 0xff00ff00U);
        return cnaui::geometry::Rectangle2D(1, 0, 2, 1);
    });
    EXPECT_EQ(image.getPixelReader()->getArgb(1, 0), 0xff00ff00U);
    EXPECT_EQ(image.getPixelReader()->getArgb(3, 0), 0xff0000ffU);
    EXPECT_EQ(image.getPixelReader()->getArgb(1, 1), 0xff0000ffU);
    buffer->updateBuffer([](auto&) { return std::nullopt; });
    EXPECT_EQ(image.getPixelReader()->getArgb(3, 1), 0xff00ff00U);
    EXPECT_THROW(PixelBuffer<std::uint32_t>(4, 3, memory, PixelFormat::getIntArgbPreInstance()), std::invalid_argument);
    EXPECT_THROW(PixelBuffer<std::uint32_t>(4, 2, memory, PixelFormat::getIntArgbInstance()), std::invalid_argument);
}
