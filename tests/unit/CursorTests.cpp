// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include "CNAUI/collections/SetChangeListener.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/ImageCursor.hpp"
#include "CNAUI/scene/SnapshotResult.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "../support/UiFixture.hpp"

using namespace cnaui::scene;

using CursorTest = cnaui::test::UiTest;

TEST_F(CursorTest, NamesGiveTheConstants)
{
    EXPECT_EQ(Cursor::cursor("HAND"), Cursor::HAND);
    EXPECT_EQ(Cursor::cursor("e_resize"), Cursor::E_RESIZE);
    EXPECT_EQ(Cursor::NW_RESIZE.toString(), "NW_RESIZE");
    EXPECT_THROW((void)Cursor::cursor("e-resize"), std::invalid_argument);
    EXPECT_THROW((void)Cursor::cursor(""), std::invalid_argument);
    EXPECT_NE(Cursor(), Cursor::DEFAULT);
    EXPECT_TRUE(Cursor() == nullptr);
}

TEST_F(CursorTest, ImagesKeepTheHotspotInside)
{
    const auto image = std::make_shared<image::WritableImage>(16, 8);
    const ImageCursor cursor(image, 50, -2);
    EXPECT_EQ(cursor.getHotspotX(), 15);
    EXPECT_EQ(cursor.getHotspotY(), 0);
    EXPECT_EQ(cursor.toString(), "CUSTOM");
    EXPECT_EQ(ImageCursor(nullptr, 3, 4).getHotspotX(), 0);
    EXPECT_EQ(ImageCursor::chooseBestCursor({image}, 4, 4).getImage(), image);

    const auto r = std::make_shared<shape::Rectangle>(20, 20);
    r->setCursor(cursor);
    EXPECT_EQ(r->getCursor(), cursor);
    EXPECT_NE(r->getCursor(), Cursor(ImageCursor(image)));
    r->setCursor(nullptr);
    EXPECT_TRUE(r->getCursor() == nullptr);
}

TEST_F(CursorTest, StyleSheetsNameCursors)
{
    const auto r = std::make_shared<shape::Rectangle>(20, 20);
    r->setStyle("-fx-cursor: open-hand;");
    show(std::make_shared<layout::Pane>(r), 40, 40);
    EXPECT_EQ(r->getCursor(), Cursor::OPEN_HAND);
    r->setStyle("-fx-cursor: url('missing.png');");
    frame();
    EXPECT_EQ(r->getCursor().value(), Cursor::Value::Custom);
}

TEST_F(CursorTest, IndexedPixels)
{
    using image::PixelFormat;
    const std::uint32_t palette[] = {0xff112233, 0x80ff0000};
    const auto format = PixelFormat::createByteIndexedInstance(palette);
    EXPECT_EQ(format.getType(), PixelFormat::Type::BYTE_INDEXED);
    EXPECT_FALSE(format.isWritable());
    EXPECT_FALSE(format.isPremultiplied());
    EXPECT_TRUE(PixelFormat::createByteIndexedPremultipliedInstance(palette).isPremultiplied());
    const unsigned char pixels[] = {0, 1, 5, 200};
    EXPECT_EQ(format.getArgb(pixels, 1, 0, 2), 0x80ff0000u);
    EXPECT_EQ(format.getArgb(pixels, 0, 1, 2), 0u);
    image::WritableImage image(4, 1);
    image.getPixelWriter()->setPixels(0, 0, 4, 1, format, pixels, 0, 4);
    const std::uint32_t expected[] = {0xff112233, 0x80ff0000, 0, 0};
    for (int x = 0; x < 4; ++x)
        EXPECT_EQ(image.getPixelReader()->getArgb(x, 0), expected[x]);
    const std::uint32_t one[] = {0x80402010};
    EXPECT_EQ(PixelFormat::getIntArgbPreInstance().getArgb(one, 0, 0, 1), 0x80804020u);
}

TEST_F(CursorTest, SnapshotsCanComeLater)
{
    const auto r = std::make_shared<shape::Rectangle>(20, 20);
    show(std::make_shared<layout::Pane>(r), 40, 40);
    int calls = 0;
    r->snapshot(
        [&](const SnapshotResult<Node>& result) {
            ++calls;
            EXPECT_EQ(result.getSource(), r.get());
            EXPECT_EQ(result.getImage()->getWidth(), 20);
        },
        SnapshotParameters());
    scene->snapshot([&](const SnapshotResult<Scene>& result) { ++calls; EXPECT_EQ(result.getSource(), scene.get()); }, nullptr);
    EXPECT_EQ(calls, 0);
    frame();
    EXPECT_EQ(calls, 2);
}

TEST_F(CursorTest, SetChangesTellTheElement)
{
    cnaui::collections::ObservableSet<int> set;
    std::string seen;
    const cnaui::util::ScopedSubscription s = set.addListener([&](const cnaui::collections::SetChangeListener<int>::Change& c) {
        seen += c.getElementAdded() ? "+" + std::to_string(*c.getElementAdded()) : "-" + std::to_string(*c.getElementRemoved());
    });
    set.add(4);
    set.remove(4);
    EXPECT_EQ(seen, "+4-4");
}
