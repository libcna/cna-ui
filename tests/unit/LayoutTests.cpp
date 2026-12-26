// SPDX-License-Identifier: MIT
// Expected numbers marked "FX" were observed in JavaFX 21.
#include <gtest/gtest.h>

#include <cmath>
#include <format>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/layout/AnchorPane.hpp"
#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/FlowPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/TilePane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Line.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::layout;
using namespace cnaui::geometry;

namespace
{
    std::shared_ptr<Region> box(double w, double h, double minW = 0, double minH = 0)
    {
        auto r = std::make_shared<Region>();
        r->setMinSize(minW, minH);
        r->setPrefSize(w, h);
        return r;
    }
    void arrange(Region& pane, double w, double h)
    {
        pane.resize(w, h);
        pane.layout();
    }
    Bounds at(const std::shared_ptr<Region>& r) { return r->getBoundsInParent(); }
}

namespace cnaui::geometry
{
    void PrintTo(const Bounds& b, std::ostream* out) { *out << "(" << b.getMinX() << "," << b.getMinY() << " " << b.getWidth() << "x" << b.getHeight() << ")"; }
}

TEST(Layout, RegionDefaults)
{
    Region r;
    EXPECT_EQ(r.minWidth(-1), 0);
    EXPECT_EQ(r.prefWidth(-1), 0);
    EXPECT_EQ(r.maxWidth(-1), Region::MAX_VALUE);
    r.setPadding(Insets(1, 2, 3, 4));
    EXPECT_EQ(r.prefWidth(-1), 6);
    EXPECT_EQ(r.prefHeight(-1), 4);
    r.setMaxWidth(Region::USE_PREF_SIZE);
    EXPECT_EQ(r.maxWidth(-1), 6);
}

TEST(Layout, HBoxGrowsAndShrinks) // FX
{
    auto r1 = box(50, 30, 20), r2 = box(70, 20);
    HBox pane(5, r1, r2);
    pane.setPadding(Insets(10));
    HBox::setHgrow(r2, Priority::ALWAYS);
    EXPECT_EQ(pane.prefWidth(-1), 145);
    EXPECT_EQ(pane.minWidth(-1), 45);
    EXPECT_EQ(pane.maxWidth(-1), Region::MAX_VALUE);
    arrange(pane, 300, 100);
    EXPECT_EQ(at(r1), Bounds(10, 10, 50, 80));
    EXPECT_EQ(at(r2), Bounds(65, 10, 225, 80));
    arrange(pane, 100, 100);
    EXPECT_EQ(at(r1).getWidth(), 27);
    EXPECT_EQ(at(r2).getMinX(), 42);
    EXPECT_EQ(at(r2).getWidth(), 48);
}

TEST(Layout, HBoxRespectsLimits) // FX
{
    auto a = box(100, 10, 80), b = box(100, 10);
    HBox shrink(a, b);
    arrange(shrink, 150, 10);
    EXPECT_EQ(at(a).getWidth(), 80);
    EXPECT_EQ(at(b).getWidth(), 70);

    auto c = box(10, 10), d = box(10, 10);
    c->setMaxWidth(40);
    HBox grow(c, d);
    HBox::setHgrow(c, Priority::ALWAYS);
    HBox::setHgrow(d, Priority::ALWAYS);
    arrange(grow, 201, 20);
    EXPECT_EQ(at(c).getWidth(), 40);
    EXPECT_EQ(at(d).getWidth(), 161);
    EXPECT_EQ(at(d).getHeight(), 20);
}

TEST(Layout, VBoxAlignsWithoutFill)
{
    auto a = box(40, 10), b = box(20, 10);
    VBox pane(4, a, b);
    pane.setFillWidth(false);
    pane.setAlignment(Pos::CENTER);
    arrange(pane, 100, 100);
    EXPECT_EQ(at(a), Bounds(30, 38, 40, 10));
    EXPECT_EQ(at(b), Bounds(40, 52, 20, 10));
}

TEST(Layout, UnmanagedChildrenAreLeftAlone)
{
    auto a = box(40, 10), b = box(20, 10);
    HBox pane(a, b);
    a->setManaged(false);
    a->relocate(7, 8);
    arrange(pane, 100, 50);
    EXPECT_EQ(at(b).getMinX(), 0);
    EXPECT_EQ(a->getLayoutX(), 7);
    EXPECT_EQ(pane.prefWidth(-1), 20);
}

TEST(Layout, StackPaneMarginsAndAlignment)
{
    auto a = box(10, 10), b = box(20, 20);
    b->setMaxSize(Region::USE_PREF_SIZE, Region::USE_PREF_SIZE);
    StackPane pane(a, b);
    StackPane::setMargin(a, Insets(5));
    StackPane::setAlignment(b, Pos::BOTTOM_RIGHT);
    arrange(pane, 100, 60);
    EXPECT_EQ(at(a), Bounds(5, 5, 90, 50));
    EXPECT_EQ(at(b), Bounds(80, 40, 20, 20));
}

TEST(Layout, BorderPanePlacesAndReplaces)
{
    auto top = box(10, 20), left = box(30, 10), center = box(50, 50), right = box(15, 10), bottom = box(10, 25);
    BorderPane pane(center, top, right, bottom, left);
    EXPECT_EQ(pane.prefWidth(-1), 95);
    EXPECT_EQ(pane.prefHeight(-1), 95);
    arrange(pane, 200, 100);
    EXPECT_EQ(at(top), Bounds(0, 0, 200, 20));
    EXPECT_EQ(at(left), Bounds(0, 20, 30, 55));
    EXPECT_EQ(at(center), Bounds(30, 20, 155, 55));
    EXPECT_EQ(at(right), Bounds(185, 20, 15, 55));
    EXPECT_EQ(at(bottom), Bounds(0, 75, 200, 25));

    pane.setTop(nullptr);
    EXPECT_EQ(pane.getChildren().size(), 4);
    HBox elsewhere;
    elsewhere.getChildren().add(center);
    EXPECT_EQ(pane.getCenter(), nullptr);
    EXPECT_EQ(center->getParent(), &elsewhere);
}

TEST(Layout, AnchorPaneStretches)
{
    auto a = box(10, 10), b = box(20, 20);
    AnchorPane pane(a, b);
    AnchorPane::setLeftAnchor(a, 5);
    AnchorPane::setRightAnchor(a, 15);
    AnchorPane::setTopAnchor(a, 3);
    AnchorPane::setBottomAnchor(b, 0);
    AnchorPane::setRightAnchor(b, 0);
    arrange(pane, 100, 80);
    EXPECT_EQ(at(a), Bounds(5, 3, 80, 10));
    EXPECT_EQ(at(b), Bounds(80, 60, 20, 20));
}

TEST(Layout, FlowPaneWraps)
{
    std::vector<std::shared_ptr<Region>> r;
    FlowPane pane(5, 3);
    for (int i = 0; i < 5; ++i)
        pane.getChildren().add(r.emplace_back(box(30, 10 + i)));
    EXPECT_EQ(pane.prefHeight(100), 12 + 3 + 14);
    arrange(pane, 100, 100);
    EXPECT_EQ(at(r[2]).getMinX(), 70);
    EXPECT_EQ(at(r[3]).getMinX(), 0);
    EXPECT_EQ(at(r[3]).getMinY(), 15); // as high as its row, as in JavaFX
    EXPECT_EQ(at(r[3]).getHeight(), 14);
}

TEST(Layout, TilePaneUsesEqualTiles)
{
    auto a = box(10, 10), b = box(30, 20), c = box(5, 5);
    for (const auto& r : {a, b, c})
        r->setMaxSize(Region::USE_PREF_SIZE, Region::USE_PREF_SIZE);
    TilePane pane(a, b, c);
    arrange(pane, 65, 100);
    EXPECT_EQ(pane.getTileWidth(), 30);
    EXPECT_EQ(at(a), Bounds(10, 5, 10, 10));
    EXPECT_EQ(at(b), Bounds(30, 0, 30, 20));
    EXPECT_EQ(at(c).getMinY(), 28);
    EXPECT_EQ(pane.prefWidth(-1), 150);
}

TEST(Layout, GridPaneSpansAndGrows)
{
    auto a = box(20, 10), b = box(40, 10), wide = box(100, 10);
    GridPane pane;
    pane.setHgap(10);
    pane.setVgap(5);
    pane.add(a, 0, 0);
    pane.add(b, 1, 0);
    pane.add(wide, 0, 1, 2, 1);
    GridPane::setHgrow(b, Priority::ALWAYS);
    EXPECT_EQ(pane.prefWidth(-1), 100);
    EXPECT_EQ(pane.prefHeight(-1), 25);
    arrange(pane, 200, 60);
    EXPECT_EQ(at(a), Bounds(0, 0, 20, 10));
    EXPECT_EQ(at(b), Bounds(30, 0, 170, 10));
    EXPECT_EQ(at(wide), Bounds(0, 15, 200, 10));
    EXPECT_THROW(GridPane::setColumnIndex(a, -1), std::invalid_argument);
}

TEST(Layout, GridPanePercentColumns)
{
    auto a = box(10, 10), b = box(10, 10), c = box(10, 10);
    GridPane pane;
    pane.addRow(0, {a, b, c});
    for (const double percent : {25.0, 50.0, 25.0})
    {
        auto column = std::make_shared<ColumnConstraints>();
        column->setPercentWidth(percent);
        pane.getColumnConstraints().add(column);
    }
    arrange(pane, 202, 50);
    EXPECT_EQ(at(a).getWidth() + at(b).getWidth() + at(c).getWidth(), 202);
    EXPECT_EQ(at(b).getWidth(), 101);
    pane.getColumnConstraints().get(0)->setPercentWidth(50);
    pane.getColumnConstraints().get(1)->setPercentWidth(25);
    EXPECT_TRUE(pane.isNeedsLayout());
}

TEST(Layout, ChangesReachTheRoot)
{
    auto leaf = box(10, 10);
    auto inner = std::make_shared<HBox>(leaf);
    auto outer = std::make_shared<VBox>(inner);
    Scene scene(outer, 100, 100);
    scene.pulse();
    EXPECT_FALSE(outer->isNeedsLayout());
    leaf->setPrefHeight(33);
    EXPECT_TRUE(outer->isNeedsLayout());
    scene.pulse();
    EXPECT_EQ(at(leaf).getHeight(), 33);
    EXPECT_EQ(outer->getWidth(), 100);
}

TEST(Overloads, CoordinatesInsteadOfPoints)
{
    using cnaui::geometry::BoundingBox;
    using cnaui::geometry::Point2D;
    const Point2D p(3, 4);
    EXPECT_EQ(p.subtract(1, 1), Point2D(2, 3));
    EXPECT_EQ(p.distance(0, 0), 5);
    EXPECT_EQ(p.midpoint(5, 8), Point2D(4, 6));
    EXPECT_EQ(p.dotProduct(2, 1), 10);
    const BoundingBox box(0, 0, 10, 10);
    EXPECT_TRUE(box.contains(2, 2, 3, 3));
    EXPECT_FALSE(box.contains(8, 8, 3, 3));
    EXPECT_TRUE(box.intersects(8, 8, 3, 3));
    auto pane = std::make_shared<cnaui::scene::layout::Pane>();
    pane->setLayoutX(10);
    pane->setLayoutY(20);
    EXPECT_EQ(pane->localToParent(1, 2), Point2D(11, 22));
    EXPECT_EQ(pane->parentToLocal(11, 22), Point2D(1, 2));
    EXPECT_EQ(pane->sceneToLocal(11, 22), Point2D(1, 2));
}

TEST(Overloads, AllConstraintsOfAGridAtOnce)
{
    using namespace cnaui::scene::layout;
    auto child = std::make_shared<Pane>();
    GridPane::setConstraints(child, 1, 2, 3, 4, cnaui::geometry::HPos::RIGHT, cnaui::geometry::VPos::TOP, Priority::ALWAYS, Priority::SOMETIMES, cnaui::geometry::Insets(5));
    EXPECT_EQ(GridPane::getRowSpan(child), 4);
    EXPECT_EQ(GridPane::getHalignment(child), cnaui::geometry::HPos::RIGHT);
    EXPECT_EQ(GridPane::getVgrow(child), Priority::SOMETIMES);
    EXPECT_EQ(GridPane::getMargin(child), cnaui::geometry::Insets(5));
}

// Fifteen layouts of regions with fixed sizes, with the sizes and places that JavaFX 21 gives them
// (tools/javafx-probes/LayoutLab.java). Nothing in them depends on a font.
namespace
{
    std::shared_ptr<Region> r(double w, double h)
    {
        auto region = std::make_shared<Region>();
        region->setPrefSize(w, h);
        return region;
    }
    std::shared_ptr<Region> r(double w, double h, double minW, double minH, double maxW, double maxH)
    {
        auto region = r(w, h);
        region->setMinSize(minW, minH);
        region->setMaxSize(maxW, maxH);
        return region;
    }
    std::string number(double value)
    {
        const double rounded = std::round(value * 10) / 10.0;
        std::string text = std::format("{:.1f}", rounded == 0 ? 0.0 : rounded);
        if (text.ends_with(".0"))
            text.resize(text.size() - 2);
        return text;
    }
    std::string laidOut(Pane& pane, double w, double h)
    {
        pane.resize(w, h);
        pane.layout();
        std::string text = "pref " + number(pane.prefWidth(-1)) + "x" + number(pane.prefHeight(-1)) + " min " + number(pane.minWidth(-1)) + "x" + number(pane.minHeight(-1)) + " |";
        for (const auto& child : pane.getChildren())
        {
            const Bounds b = child->getBoundsInParent();
            text += " " + number(b.getMinX()) + "," + number(b.getMinY()) + " " + number(b.getWidth()) + "x" + number(b.getHeight()) + ";";
        }
        return text;
    }
}

TEST(LayoutLikeJavaFX, Boxes)
{
    {
        HBox p(10, r(50, 30), r(60, 40), r(40, 20));
        p.setPadding(Insets(5));
        HBox::setHgrow(p.getChildren().get(1), Priority::ALWAYS);
        EXPECT_EQ(laidOut(p, 300, 100), "pref 180x50 min 30x10 | 5,5 50x90; 65,5 180x90; 255,5 40x90;");
    }
    {
        HBox p(10, r(50, 30, 0, 0, 50, 30), r(60, 40, 0, 0, 60, 40), r(40, 20, 0, 0, 40, 20));
        p.setAlignment(Pos::CENTER);
        p.setFillHeight(false);
        EXPECT_EQ(laidOut(p, 300, 100), "pref 170x40 min 20x0 | 65,35 50x30; 125,30 60x40; 195,40 40x20;");
    }
    {
        HBox p(r(50, 30), r(60, 40), r(40, 20));
        HBox::setHgrow(p.getChildren().get(0), Priority::ALWAYS);
        HBox::setHgrow(p.getChildren().get(1), Priority::SOMETIMES);
        HBox::setMargin(p.getChildren().get(2), Insets(3, 7, 11, 13));
        EXPECT_EQ(laidOut(p, 300, 100), "pref 170x40 min 20x14 | 0,0 180x100; 180,0 60x100; 253,3 40x86;");
    }
    {
        VBox p(5, r(50, 30, 0, 0, 50, 300), r(60, 40, 0, 0, 60, 40), r(40, 20, 0, 0, 40, 20));
        p.setAlignment(Pos::BOTTOM_RIGHT);
        p.setFillWidth(false);
        VBox::setVgrow(p.getChildren().get(0), Priority::ALWAYS);
        EXPECT_EQ(laidOut(p, 200, 200), "pref 60x100 min 0x10 | 150,0 50x130; 140,135 60x40; 160,180 40x20;");
    }
    {
        HBox p(r(50, 30, 20, 0, 500, 500), r(60, 40, 20, 0, 500, 500), r(40, 20, 20, 0, 500, 500));
        EXPECT_EQ(laidOut(p, 100, 50), "pref 150x40 min 60x0 | 0,0 33x50; 33,0 43x50; 76,0 24x50;");
    }
    {
        HBox p(4, r(50, 30, 0, 0, 80, 500), r(60, 40, 70, 0, 500, 500), r(40, 20));
        HBox::setHgrow(p.getChildren().get(0), Priority::ALWAYS);
        HBox::setHgrow(p.getChildren().get(2), Priority::ALWAYS);
        EXPECT_EQ(laidOut(p, 300, 60), "pref 168x40 min 78x0 | 0,0 80x60; 84,0 70x60; 158,0 142x60;");
        EXPECT_EQ(laidOut(p, 120, 60), "pref 168x40 min 78x0 | 0,0 26x60; 30,0 70x60; 104,0 16x60;");
    }
    {
        VBox p(r(50, 30), r(60, 40), r(40, 20));
        p.setSpacing(3);
        VBox::setMargin(p.getChildren().get(1), Insets(4, 6, 8, 10));
        EXPECT_EQ(laidOut(p, 100, 80), "pref 76x108 min 16x18 | 0,0 100x20; 10,27 84x31; 0,69 100x11;");
    }
}

TEST(LayoutLikeJavaFX, BorderAnchorStack)
{
    {
        BorderPane p(r(100, 100), r(10, 30), r(30, 10), r(10, 20), r(40, 10));
        BorderPane::setMargin(p.getCenter(), Insets(4));
        EXPECT_EQ(laidOut(p, 300, 200), "pref 178x158 min 78x58 | 44,34 222x142; 0,0 300x30; 270,30 30x150; 0,180 300x20; 0,30 40x150;");
    }
    {
        BorderPane p(r(100, 100, 0, 0, 100, 100), r(80, 30, 0, 0, 80, 30), nullptr, r(80, 20, 0, 0, 80, 20), nullptr);
        BorderPane::setAlignment(p.getCenter(), Pos::BOTTOM_RIGHT);
        BorderPane::setAlignment(p.getTop(), Pos::CENTER);
        EXPECT_EQ(laidOut(p, 300, 200), "pref 100x150 min 0x50 | 200,80 100x100; 110,0 80x30; 0,180 80x20;");
    }
    {
        AnchorPane p;
        p.getChildren().addAll(r(50, 30), r(60, 40), r(40, 20), r(30, 30));
        AnchorPane::setTopAnchor(p.getChildren().get(0), 10.0);
        AnchorPane::setLeftAnchor(p.getChildren().get(0), 15.0);
        AnchorPane::setRightAnchor(p.getChildren().get(1), 5.0);
        AnchorPane::setBottomAnchor(p.getChildren().get(1), 8.0);
        AnchorPane::setLeftAnchor(p.getChildren().get(2), 20.0);
        AnchorPane::setRightAnchor(p.getChildren().get(2), 30.0);
        AnchorPane::setTopAnchor(p.getChildren().get(2), 50.0);
        AnchorPane::setBottomAnchor(p.getChildren().get(2), 60.0);
        EXPECT_EQ(laidOut(p, 300, 200), "pref 90x130 min 65x110 | 15,10 50x30; 235,152 60x40; 20,50 250x90; 0,0 30x30;");
    }
    {
        StackPane p(r(50, 30, 0, 0, 50, 30), r(60, 40, 0, 0, 60, 40), r(40, 20));
        p.setAlignment(Pos::BOTTOM_RIGHT);
        StackPane::setAlignment(p.getChildren().get(1), Pos::TOP_CENTER);
        StackPane::setMargin(p.getChildren().get(0), Insets(5, 10, 15, 20));
        p.setPadding(Insets(2));
        EXPECT_EQ(laidOut(p, 300, 200), "pref 84x54 min 34x24 | 238,153 50x30; 120,2 60x40; 2,2 296x196;");
    }
}

TEST(LayoutLikeJavaFX, GridFlowTile)
{
    {
        GridPane p;
        p.setHgap(5);
        p.setVgap(5);
        auto c0 = std::make_shared<ColumnConstraints>(50), c1 = std::make_shared<ColumnConstraints>(), c2 = std::make_shared<ColumnConstraints>();
        c1->setPercentWidth(30);
        c2->setHgrow(Priority::ALWAYS);
        p.getColumnConstraints().addAll(c0, c1, c2);
        auto r0 = std::make_shared<RowConstraints>(), r1 = std::make_shared<RowConstraints>();
        r1->setVgrow(Priority::ALWAYS);
        p.getRowConstraints().addAll(r0, r1);
        auto a = r(40, 20, 0, 0, 40, 20), b = r(30, 25), c = r(20, 30), d = r(100, 40, 0, 0, 100, 40), e = r(10, 10);
        p.add(a, 0, 0);
        p.add(b, 1, 0);
        p.add(c, 2, 0);
        p.add(d, 0, 1, 2, 1);
        p.add(e, 2, 1);
        GridPane::setHalignment(a, HPos::CENTER);
        GridPane::setValignment(a, VPos::BOTTOM);
        GridPane::setHalignment(d, HPos::RIGHT);
        GridPane::setValignment(d, VPos::CENTER);
        EXPECT_EQ(laidOut(p, 300, 200), "pref 125x75 min 71.4x5 | 5,10 40x20; 55,0 87x30; 147,0 153x30; 42,98 100x40; 147,35 153x165;");
    }
    {
        GridPane p;
        p.setPadding(Insets(10));
        p.setHgap(8);
        auto a = r(40, 20), b = r(60, 25), c = r(20, 30), d = r(30, 40);
        p.add(a, 0, 0);
        p.add(b, 1, 0);
        p.add(c, 0, 1);
        p.add(d, 1, 1);
        GridPane::setHgrow(b, Priority::ALWAYS);
        GridPane::setVgrow(c, Priority::ALWAYS);
        GridPane::setFillWidth(c, false);
        GridPane::setMargin(d, Insets(2));
        EXPECT_EQ(laidOut(p, 300, 200), "pref 128x89 min 32x24 | 10,10 40x25; 58,10 232x25; 10,35 20x155; 60,37 228x151;");
    }
    {
        FlowPane p(4, 6);
        for (int i = 0; i < 7; ++i)
            p.getChildren().add(r(60 + 10 * (i % 3), 20 + 5 * (i % 2)));
        p.setAlignment(Pos::CENTER);
        p.setRowValignment(VPos::BOTTOM);
        EXPECT_EQ(laidOut(p, 300, 200), "pref 400x56 min 80x56 | 9,72 60x25; 73,72 70x25; 147,72 80x25; 231,72 60x25; 41,103 70x25; 115,103 80x25; 199,103 60x25;");
    }
    {
        TilePane p(3, 5);
        for (int i = 0; i < 5; ++i)
            p.getChildren().add(r(40 + 10 * i, 20 + 4 * i, 0, 0, 40 + 10 * i, 20 + 4 * i));
        p.setPrefColumns(3);
        p.setTileAlignment(Pos::BOTTOM_LEFT);
        EXPECT_EQ(laidOut(p, 300, 200), "pref 246x77 min 80x77 | 0,16 40x20; 83,12 50x24; 166,8 60x28; 0,45 70x32; 83,41 80x36;");
    }
}

// More grids and flows, measured with LayoutLab2.java.
TEST(LayoutLikeJavaFX, SharesAndWrapping)
{
    const auto grid = [](double gap, double percent, bool span, bool fixed) {
        auto p = std::make_shared<GridPane>();
        p->setHgap(gap);
        auto c0 = fixed ? std::make_shared<ColumnConstraints>(50) : std::make_shared<ColumnConstraints>(), c1 = std::make_shared<ColumnConstraints>(), c2 = std::make_shared<ColumnConstraints>();
        c1->setPercentWidth(percent);
        p->getColumnConstraints().addAll(c0, c1, c2);
        p->add(r(40, 20, 15, 0, 500, 500), 0, 0);
        p->add(r(30, 25, 12, 0, 500, 500), 1, 0);
        p->add(r(20, 30, 8, 0, 500, 500), 2, 0);
        if (span)
            p->add(r(100, 40, 0, 0, 100, 40), 0, 1, 2, 1);
        return p;
    };
    EXPECT_EQ(laidOut(*grid(0, 30, false, true), 300, 100), "pref 100x30 min 82.9x0 | 0,0 50x30; 50,0 90x30; 140,0 20x30;");
    EXPECT_EQ(laidOut(*grid(5, 30, false, true), 300, 100), "pref 110x30 min 82.9x0 | 0,0 50x30; 55,0 87x30; 147,0 20x30;");
    EXPECT_EQ(laidOut(*grid(0, 30, true, true), 300, 100), "pref 120x70 min 82.9x0 | 0,0 50x30; 50,0 90x30; 140,0 20x30; 0,30 100x40;");
    EXPECT_EQ(laidOut(*grid(0, 50, false, true), 300, 100), "pref 140x30 min 116x0 | 0,0 50x30; 50,0 150x30; 200,0 20x30;");
    EXPECT_EQ(laidOut(*grid(0, 30, false, false), 300, 100), "pref 100x30 min 40x0 | 0,0 40x30; 40,0 90x30; 130,0 20x30;");
    EXPECT_EQ(laidOut(*grid(5, 30, true, false), 300, 100), "pref 125x70 min 45x0 | 0,0 40x30; 45,0 87x30; 137,0 20x30; 0,30 100x40;");
    {
        GridPane p;
        auto a = std::make_shared<ColumnConstraints>(), b = std::make_shared<ColumnConstraints>();
        a->setPercentWidth(30);
        b->setPercentWidth(70);
        p.getColumnConstraints().addAll(a, b);
        p.add(r(30, 20, 12, 0, 500, 500), 0, 0);
        p.add(r(20, 20, 8, 0, 500, 500), 1, 0);
        EXPECT_EQ(laidOut(p, 300, 100), "pref 100x20 min 40x0 | 0,0 90x20; 90,0 210x20;");
    }
    {
        GridPane p;
        p.setVgap(4);
        auto a = std::make_shared<RowConstraints>(), b = std::make_shared<RowConstraints>();
        a->setPercentHeight(25);
        p.getRowConstraints().addAll(a, b);
        p.add(r(30, 20, 0, 6, 500, 500), 0, 0);
        p.add(r(20, 60, 0, 9, 500, 500), 0, 1);
        EXPECT_EQ(laidOut(p, 100, 200), "pref 30x84 min 0x24 | 0,0 30x49; 0,53 30x60;");
    }
    {
        GridPane p;
        p.setHgap(6);
        p.add(r(40, 20, 10, 0, 500, 500), 0, 0);
        p.add(r(30, 20, 10, 0, 500, 500), 1, 0);
        p.add(r(120, 20, 50, 0, 500, 500), 0, 1, 2, 1);
        EXPECT_EQ(laidOut(p, 300, 100), "pref 120x40 min 50x0 | 0,0 40x20; 46,0 74x20; 0,20 120x20;");
    }
    {
        FlowPane p(4, 6);
        p.getChildren().addAll(r(60, 20), r(70, 25));
        EXPECT_EQ(laidOut(p, 300, 200), "pref 400x25 min 70x25 | 0,0 60x25; 64,0 70x25;");
    }
    {
        FlowPane p(4, 6);
        p.getChildren().addAll(r(60, 20, 0, 0, 60, 20), r(70, 25), r(50, 30, 0, 0, 500, 22));
        p.setRowValignment(VPos::BOTTOM);
        EXPECT_EQ(laidOut(p, 300, 200), "pref 400x25 min 70x25 | 0,5 60x20; 64,0 70x25; 138,3 50x22;");
    }
    {
        FlowPane p(4, 6);
        for (int i = 0; i < 7; ++i)
            p.getChildren().add(r(60 + 10 * (i % 3), 20 + 5 * (i % 2)));
        p.setPrefWrapLength(200);
        EXPECT_EQ(laidOut(p, 300, 200), "pref 200x113 min 80x113 | 0,0 60x25; 64,0 70x25; 138,0 80x25; 222,0 60x25; 0,31 70x25; 74,31 80x25; 158,31 60x25;");
    }
    {
        FlowPane p(Orientation::VERTICAL, 4, 6);
        for (int i = 0; i < 5; ++i)
            p.getChildren().add(r(60 + 10 * (i % 3), 40 + 5 * (i % 2)));
        EXPECT_EQ(laidOut(p, 300, 120), "pref 80x400 min 80x45 | 0,0 70x40; 0,46 70x45; 74,0 80x40; 74,46 80x45; 158,0 70x40;");
    }
    {
        TilePane p(3, 5);
        for (int i = 0; i < 5; ++i)
            p.getChildren().add(r(40 + 10 * i, 20 + 4 * i));
        EXPECT_EQ(laidOut(p, 300, 200), "pref 412x36 min 80x36 | 0,0 80x36; 83,0 80x36; 166,0 80x36; 0,41 80x36; 83,41 80x36;");
    }
}

// JavaFX 21, tools/javafx-probes/GridLinesLab-fx.txt: the grid lines are lines of 0x1e1e1e, 1 wide, on the edges of the cells, in
// a group that is not managed; the group is among the children, at their end when the lines are shown, and goes when they are
// hidden.
TEST(GridPaneLines, AreLinesInAGroupAmongTheChildrenLikeJavaFX)
{
    using namespace cnaui::scene;
    auto grid = std::make_shared<layout::GridPane>();
    grid->setHgap(5);
    grid->setVgap(5);
    grid->setPadding(cnaui::geometry::Insets(10));
    for (int c = 0; c < 2; ++c)
        for (int r = 0; r < 2; ++r)
            grid->add(std::make_shared<shape::Rectangle>(50, 30), c, r);
    grid->setGridLinesVisible(true);
    grid->resize(grid->prefWidth(-1), grid->prefHeight(-1));
    grid->layout();
    ASSERT_EQ(grid->getChildren().size(), 5);
    const auto group = std::dynamic_pointer_cast<Group>(grid->getChildren().get(4));
    ASSERT_NE(group, nullptr);
    EXPECT_FALSE(group->isManaged());
    std::string lines;
    for (const auto& node : group->getChildren())
    {
        const auto* line = dynamic_cast<const shape::Line*>(node.get());
        ASSERT_NE(line, nullptr);
        lines += std::format("{},{}->{},{} ", line->getStartX(), line->getStartY(), line->getEndX(), line->getEndY());
        EXPECT_EQ(line->getStroke(), paint::Paint(paint::Color::rgb(30, 30, 30)));
        EXPECT_EQ(line->getStrokeWidth(), 1);
    }
    EXPECT_EQ(lines, "10,10->10,75 60,10->60,75 65,10->65,75 115,10->115,75 10,10->115,10 10,40->115,40 10,45->115,45 10,75->115,75 ");
    grid->add(std::make_shared<shape::Rectangle>(10, 10), 2, 2);
    grid->layout();
    EXPECT_EQ(grid->getChildren().size(), 6);
    EXPECT_NE(std::dynamic_pointer_cast<shape::Rectangle>(grid->getChildren().get(5)), nullptr); // the group stays where it was
    grid->setGridLinesVisible(false);
    EXPECT_EQ(grid->getChildren().size(), 5);
    for (const auto& child : grid->getChildren())
        EXPECT_EQ(std::dynamic_pointer_cast<Group>(child), nullptr);
}
