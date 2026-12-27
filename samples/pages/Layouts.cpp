// SPDX-License-Identifier: MIT
// javafx.scene.layout: the panes that place their children, and the backgrounds and borders of regions.
#include <format>

#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/layout/AnchorPane.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/ColumnConstraints.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/RowConstraints.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/layout/TilePane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::layout;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    std::shared_ptr<Label> tile(const std::string& text, const paint::Color& color, double width = 60, double height = 30)
    {
        auto label = std::make_shared<Label>(text);
        label->setAlignment(geometry::Pos::CENTER);
        label->setPrefSize(width, height);
        label->setStyle("-fx-background-color: " + samples::css(color) + "; -fx-border-color: #888888;");
        return label;
    }
    /// A frame that shows the bounds of a pane.
    template <typename P>
    std::shared_ptr<P> framed(std::shared_ptr<P> pane)
    {
        pane->setStyle("-fx-border-color: #4a6fa5; -fx-border-style: dashed;");
        return pane;
    }
}

CNAUI_SAMPLE("javafx.scene.layout", "HBox",
             "An HBox places its children in a row with spacing: aligned, the heights filled or not, with margins, and the children that grow "
             "taking the room left (hgrow ALWAYS and SOMETIMES); a VBox does the same in a column.",
             [](samples::Context&) -> NodePtr {
                 auto growing = tile("ALWAYS", paint::Color::LIGHTGREEN);
                 growing->setMaxWidth(Region::MAX_VALUE);
                 auto sometimes = tile("SOMETIMES", paint::Color::LIGHTYELLOW, 90);
                 sometimes->setMaxWidth(Region::MAX_VALUE);
                 auto box = framed(std::make_shared<HBox>(8, tile("fixed", paint::Color::LIGHTBLUE), growing, sometimes, tile("margin", paint::Color::PINK)));
                 HBox::setHgrow(growing, Priority::ALWAYS);
                 HBox::setHgrow(sometimes, Priority::SOMETIMES);
                 HBox::setMargin(box->getChildren().get(3), geometry::Insets(10, 0, 0, 20));
                 box->setPrefHeight(70);
                 auto aligned = framed(std::make_shared<HBox>(8, tile("a", paint::Color::LAVENDER), tile("b", paint::Color::LAVENDER, 60, 50), tile("c", paint::Color::LAVENDER)));
                 aligned->setPrefSize(400, 80);
                 aligned->setMaxWidth(400);
                 aligned->setAlignment(geometry::Pos::BOTTOM_RIGHT);
                 aligned->setFillHeight(false);
                 auto column = framed(std::make_shared<VBox>(6, tile("top", paint::Color::WHEAT, 120), tile("grows", paint::Color::KHAKI, 120), tile("bottom", paint::Color::WHEAT, 120)));
                 column->getChildren().get(1)->setStyle(column->getChildren().get(1)->getStyle() + " -fx-max-height: 1000;");
                 VBox::setVgrow(column->getChildren().get(1), Priority::ALWAYS);
                 column->setPrefHeight(200);
                 column->setFillWidth(false);
                 return std::make_shared<VBox>(14, group("hgrow and margin", {box}), group("alignment BOTTOM_RIGHT, fillHeight false", {aligned}),
                                               group("VBox: vgrow, fillWidth false", {column}));
             })

CNAUI_SAMPLE("javafx.scene.layout", "StackPane",
             "A StackPane lays its children over each other, each aligned in the pane (CENTER by default, or its own alignment) and grown up to "
             "its maximum size. A Pane places nothing: its children stay where they are put.",
             [](samples::Context&) -> NodePtr {
                 auto stack = framed(std::make_shared<StackPane>(std::make_shared<shape::Rectangle>(220, 140, paint::Color::LIGHTSTEELBLUE), std::make_shared<shape::Circle>(50, paint::Color::GOLD),
                                                                 std::make_shared<Label>("centered")));
                 auto corner = std::make_shared<Label>("TOP_LEFT");
                 stack->getChildren().add(corner);
                 StackPane::setAlignment(corner, geometry::Pos::TOP_LEFT);
                 StackPane::setMargin(corner, geometry::Insets(6));
                 stack->setPrefSize(300, 180);
                 stack->setMaxSize(300, 180);
                 auto free = framed(std::make_shared<Pane>());
                 free->setPrefSize(300, 120);
                 free->setMaxSize(300, 120);
                 for (int i = 0; i < 5; ++i)
                 {
                     auto dot = std::make_shared<shape::Circle>(12, paint::Color::hsb(i * 60.0, 0.6, 0.95));
                     dot->relocate(20 + i * 50, 20 + (i % 2) * 50);
                     free->getChildren().add(dot);
                 }
                 return row({group("StackPane", {stack}), group("Pane", {free})}, 24);
             })

CNAUI_SAMPLE("javafx.scene.layout", "BorderPane",
             "A BorderPane has five places: top and bottom across, left and right beside the center, which takes the rest; each child is aligned "
             "in its place and can have a margin.",
             [](samples::Context&) -> NodePtr {
                 auto center = tile("center", paint::Color::LIGHTGREEN, 100, 60);
                 center->setMaxSize(Region::MAX_VALUE, Region::MAX_VALUE);
                 auto pane = framed(std::make_shared<BorderPane>(center, tile("top", paint::Color::LIGHTBLUE, 300), tile("right", paint::Color::PINK, 60, 100),
                                                                 tile("bottom", paint::Color::LIGHTYELLOW, 120), tile("left", paint::Color::LAVENDER, 60, 100)));
                 BorderPane::setAlignment(pane->getBottom(), geometry::Pos::CENTER_RIGHT);
                 BorderPane::setMargin(pane->getLeft(), geometry::Insets(0, 10, 0, 0));
                 pane->setPrefSize(420, 220);
                 pane->setMaxSize(420, 220);
                 return pane;
             })

CNAUI_SAMPLE("javafx.scene.layout", "GridPane",
             "A GridPane places its children in rows and columns, some over several cells; column and row constraints give sizes, percentages, "
             "growth and alignment, and gridLinesVisible shows the cells. Constraints are Observable (ConstraintsBase): the grid hears a "
             "change and lays itself out again; CONSTRAIN_TO_PREF keeps the label column at its preferred width.",
             [](samples::Context& context) -> NodePtr {
                 auto grid = std::make_shared<GridPane>();
                 grid->setHgap(6);
                 grid->setVgap(6);
                 grid->setPadding(geometry::Insets(8));
                 grid->addRow(0, std::make_shared<Label>("Name:"), std::make_shared<control::TextField>());
                 grid->addRow(1, std::make_shared<Label>("Email:"), std::make_shared<control::TextField>());
                 auto wide = tile("columnSpan 2", paint::Color::LIGHTGREEN, 100);
                 wide->setMaxWidth(Region::MAX_VALUE);
                 grid->add(wide, 0, 2, 2, 1);
                 auto tall = tile("rowSpan 3", paint::Color::PINK, 80);
                 tall->setMaxHeight(Region::MAX_VALUE);
                 grid->add(tall, 2, 0, 1, 3);
                 auto labels = std::make_shared<ColumnConstraints>();
                 labels->setHalignment(geometry::HPos::RIGHT);
                 labels->setMinWidth(ConstraintsBase::CONSTRAIN_TO_PREF);
                 labels->setMaxWidth(ConstraintsBase::CONSTRAIN_TO_PREF);
                 auto fields = std::make_shared<ColumnConstraints>();
                 fields->setHgrow(Priority::ALWAYS);
                 grid->getColumnConstraints().addAll(labels, fields);
                 grid->setGridLinesVisible(true);
                 grid->setPrefWidth(420);
                 grid->setMaxWidth(420);
                 auto percent = std::make_shared<GridPane>();
                 for (int c = 0; c < 3; ++c)
                 {
                     auto column = std::make_shared<ColumnConstraints>();
                     column->setPercentWidth(c == 1 ? 50 : 25);
                     percent->getColumnConstraints().add(column);
                     auto cell = tile(std::format("{}%", c == 1 ? 50 : 25), paint::Color::hsb(c * 100.0, 0.25, 1.0));
                     cell->setMaxWidth(Region::MAX_VALUE);
                     percent->add(cell, c, 0);
                 }
                 percent->setPrefWidth(420);
                 percent->setMaxWidth(420);
                 auto root = std::make_shared<VBox>(14, group("spans, constraints, grid lines", {grid}), group("percentWidth", {percent}));
                 // The subscription lives as long as the page; a change of the constraints invalidates them, as in JavaFX.
                 samples::keep(*root, std::make_shared<util::ScopedSubscription>(labels->subscribe([&context, raw = labels.get()] {
                     context.log(std::string("the label column changed: halignment ") + (raw->getHalignment() == geometry::HPos::RIGHT ? "RIGHT" : "LEFT"));
                 })));
                 root->getChildren().add(button("labels left or right", [raw = labels.get()] {
                     raw->setHalignment(raw->getHalignment() == geometry::HPos::RIGHT ? geometry::HPos::LEFT : geometry::HPos::RIGHT);
                 }));
                 return root;
             })

CNAUI_SAMPLE("javafx.scene.layout", "FlowPane",
             "A FlowPane lets its children flow in rows that wrap at its width (or in columns); a TilePane gives all children tiles of one size. "
             "Move the slider to change their width.",
             [](samples::Context&) -> NodePtr {
                 auto width = std::make_shared<control::Slider>(120, 640, 380);
                 auto flow = framed(std::make_shared<FlowPane>(6, 6));
                 auto tiles = framed(std::make_shared<TilePane>(6, 6));
                 for (int i = 1; i <= 14; ++i)
                 {
                     flow->getChildren().add(tile(std::string(static_cast<std::size_t>(1 + i % 4), 'w'), paint::Color::hsb(i * 25.0, 0.25, 1.0), 30 + (i % 4) * 18));
                     tiles->getChildren().add(tile(std::format("{}", i), paint::Color::hsb(i * 25.0, 0.25, 1.0), 30 + (i % 4) * 18));
                 }
                 flow->prefWrapLengthProperty().bind(width->valueProperty());
                 flow->maxWidthProperty().bind(width->valueProperty());
                 const auto columns = [raw = tiles.get()](double value) { raw->setPrefColumns(std::max(1, static_cast<int>(value / 90))); };
                 columns(width->getValue());
                 width->valueProperty().addListener([columns](const auto&, double, double now) { columns(now); });
                 tiles->maxWidthProperty().bind(width->valueProperty());
                 tiles->setTileAlignment(geometry::Pos::BOTTOM_CENTER);
                 return std::make_shared<VBox>(14, width, group("FlowPane", {flow}), group("TilePane, tiles aligned BOTTOM_CENTER", {tiles}));
             })

CNAUI_SAMPLE("javafx.scene.layout", "AnchorPane",
             "An AnchorPane keeps its children at distances from its edges: anchored on two opposite edges a child stretches. Move the slider to "
             "resize the pane.",
             [](samples::Context&) -> NodePtr {
                 auto width = std::make_shared<control::Slider>(200, 640, 420);
                 auto pane = framed(std::make_shared<AnchorPane>());
                 auto topLeft = tile("top 10, left 10", paint::Color::LIGHTBLUE, 120);
                 auto bottomRight = tile("bottom 10, right 10", paint::Color::PINK, 140);
                 auto stretched = tile("left 10, right 10", paint::Color::LIGHTGREEN, 100);
                 pane->getChildren().addAll(topLeft, bottomRight, stretched);
                 AnchorPane::setTopAnchor(topLeft, 10.0);
                 AnchorPane::setLeftAnchor(topLeft, 10.0);
                 AnchorPane::setBottomAnchor(bottomRight, 10.0);
                 AnchorPane::setRightAnchor(bottomRight, 10.0);
                 AnchorPane::setTopAnchor(stretched, 60.0);
                 AnchorPane::setLeftAnchor(stretched, 10.0);
                 AnchorPane::setRightAnchor(stretched, 10.0);
                 pane->prefWidthProperty().bind(width->valueProperty());
                 pane->maxWidthProperty().bind(width->valueProperty());
                 pane->setPrefHeight(160);
                 return std::make_shared<VBox>(12, width, pane);
             })

CNAUI_SAMPLE("javafx.scene.layout", "Region",
             "A region draws backgrounds and borders: fills with rounded corners and insets, one over another; solid, dashed and dotted strokes "
             "of their own widths; set as objects or by CSS. Its padding and the border make its insets.",
             [](samples::Context& context) -> NodePtr {
                 auto byObjects = std::make_shared<StackPane>(std::make_shared<Label>("Background and Border objects"));
                 byObjects->setPrefSize(260, 90);
                 byObjects->setBackground(Background(BackgroundFill(paint::Color::LIGHTSKYBLUE, CornerRadii(16), geometry::Insets(0))));
                 byObjects->setBorder(Border(BorderStroke(paint::Color::STEELBLUE, BorderStrokeStyle::DASHED, CornerRadii(16), BorderWidths(3))));
                 const auto styled = [](const std::string& text, const std::string& style) {
                     auto pane = std::make_shared<StackPane>(std::make_shared<Label>(text));
                     pane->setPrefSize(180, 70);
                     pane->setStyle(style);
                     return pane;
                 };
                 auto layered = styled("two fills, insets", "-fx-background-color: #f4a261, #fff3e0; -fx-background-insets: 0, 6; -fx-background-radius: 12, 8;");
                 auto dotted = styled("dotted border", "-fx-border-color: #2a9d8f; -fx-border-style: dotted; -fx-border-width: 3;");
                 auto sides = styled("a color for each side", "-fx-border-color: red green blue orange; -fx-border-width: 2 4 6 8;");
                 auto padded = styled("padding 20", "-fx-background-color: #e9ecef; -fx-padding: 20; -fx-border-color: #6c757d;");
                 auto insets = button("getInsets() of the padded region", [&context, raw = padded.get()] { context.log("insets " + raw->getInsets().toString()); });
                 return std::make_shared<VBox>(14, byObjects, row({layered, dotted}, 14), row({sides, padded}, 14), insets);
             })
