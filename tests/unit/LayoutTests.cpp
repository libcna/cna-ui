// SPDX-License-Identifier: MIT
// Expected numbers marked "FX" were observed in JavaFX 21.
#include <gtest/gtest.h>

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
    EXPECT_EQ(at(r[3]).getMinY(), 16); // centered in its row: 15.5, snapped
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
