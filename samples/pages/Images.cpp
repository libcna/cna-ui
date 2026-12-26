// SPDX-License-Identifier: MIT
// Images as backgrounds and borders of regions (javafx.scene.layout): BackgroundImage with its repeats, positions and sizes, and
// BorderImage, a nine-slice image stretched, repeated, rounded or spaced along the edges.
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/layout/Background.hpp>
#include <CNAUI/scene/layout/Region.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/collections/FXCollections.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::layout;
using control::Label;
using paint::Color;
using samples::group;
using samples::row;

namespace
{
    std::shared_ptr<image::WritableImage> tile()
    {
        auto image = std::make_shared<image::WritableImage>(24, 24);
        for (int y = 0; y < 24; ++y)
            for (int x = 0; x < 24; ++x)
                image->getPixelWriter()->setColor(x, y, (x - 12) * (x - 12) + (y - 12) * (y - 12) < 80 ? Color::TOMATO : (x + y) % 6 < 3 ? Color::web("#ffe8cc") : Color::web("#fff4e6"));
        return image;
    }
    /// A frame of 30 by 30 sliced at 10: dark corners, striped edges and a light middle.
    std::shared_ptr<image::WritableImage> frame()
    {
        auto image = std::make_shared<image::WritableImage>(30, 30);
        for (int y = 0; y < 30; ++y)
            for (int x = 0; x < 30; ++x)
            {
                const bool cornerX = x < 10 || x >= 20, cornerY = y < 10 || y >= 20;
                image->getPixelWriter()->setColor(x, y, cornerX && cornerY ? Color::web("#364fc7") : cornerX || cornerY ? ((cornerX ? y : x) % 10 < 5 ? Color::web("#4dabf7") : Color::web("#d0ebff")) : Color::web("#f1f8ff"));
            }
        return image;
    }
    std::shared_ptr<Region> box(double width, double height)
    {
        auto region = std::make_shared<Region>();
        region->setPrefSize(width, height);
        region->setMinSize(width, height);
        return region;
    }
    NodePtr captioned(const NodePtr& node, const std::string& caption) { return std::make_shared<VBox>(4, node, std::make_shared<Label>(caption)); }
}

CNAUI_SAMPLE("javafx.scene.layout", "BackgroundImage",
             "An image as the background of a region: repeated, not repeated, spaced so whole tiles fit, rounded so they fill the region "
             "(the count rounded down); placed in the center or from the far sides; drawn at a size, a percentage, to cover or to be contained. "
             "Below, a BorderImage: a nine-slice frame whose edges are stretched, repeated, rounded or spaced; resize the regions with the slider.",
             [](samples::Context&) -> NodePtr {
                 const auto image = tile();
                 using R = BackgroundRepeat;
                 struct Case
                 {
                     const char* name;
                     BackgroundImage background;
                 };
                 const Case cases[] = {
                     {"REPEAT", {image, R::REPEAT, R::REPEAT, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT}},
                     {"NO_REPEAT, CENTER", {image, R::NO_REPEAT, R::NO_REPEAT, BackgroundPosition::CENTER, BackgroundSize::DEFAULT}},
                     {"SPACE", {image, R::SPACE, R::SPACE, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT}},
                     {"ROUND", {image, R::ROUND, R::ROUND, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT}},
                     {"from right 8, bottom 8", {image, R::NO_REPEAT, R::NO_REPEAT, BackgroundPosition(geometry::Side::RIGHT, 8, false, geometry::Side::BOTTOM, 8, false), BackgroundSize::DEFAULT}},
                     {"cover", {image, R::NO_REPEAT, R::NO_REPEAT, BackgroundPosition::CENTER, BackgroundSize{BackgroundSize::AUTO, BackgroundSize::AUTO, true, true, false, true}}},
                     {"contain", {image, R::NO_REPEAT, R::NO_REPEAT, BackgroundPosition::CENTER, BackgroundSize{BackgroundSize::AUTO, BackgroundSize::AUTO, true, true, true, false}}},
                     {"50% by 50%", {image, R::REPEAT, R::REPEAT, BackgroundPosition::DEFAULT, BackgroundSize{0.5, 0.5, true, true, false, false}}},
                     {"40 by 16", {image, R::REPEAT, R::REPEAT, BackgroundPosition::DEFAULT, BackgroundSize{40, 16, false, false, false, false}}},
                 };
                 auto size = std::make_shared<control::Slider>(60, 200, 130);
                 auto backgrounds = samples::flow({});
                 for (const auto& c : cases)
                 {
                     auto region = box(130, 80);
                     region->setStyle("-fx-border-color: #ced4da;");
                     region->setBackground(Background(std::vector<BackgroundFill>{BackgroundFill(Color::WHITE, CornerRadii::EMPTY, geometry::Insets::EMPTY)}, std::vector<BackgroundImage>{c.background}));
                     region->prefWidthProperty().bind(size->valueProperty());
                     region->minWidthProperty().bind(size->valueProperty());
                     backgrounds->getChildren().add(captioned(region, c.name));
                 }
                 auto borders = samples::flow({});
                 for (const auto& [name, repeat] : {std::pair{"STRETCH", BorderRepeat::STRETCH}, std::pair{"REPEAT", BorderRepeat::REPEAT}, std::pair{"ROUND", BorderRepeat::ROUND}, std::pair{"SPACE", BorderRepeat::SPACE}})
                 {
                     auto region = box(130, 80);
                     region->setBorder(Border(BorderImage(frame(), BorderWidths(10), geometry::Insets::EMPTY, BorderWidths(10), true, repeat, repeat)));
                     region->prefWidthProperty().bind(size->valueProperty());
                     region->minWidthProperty().bind(size->valueProperty());
                     borders->getChildren().add(captioned(region, name));
                 }
                 return std::make_shared<VBox>(12, row({std::make_shared<Label>("width of the regions"), size}), group("BackgroundImage", {backgrounds}), group("BorderImage, filled", {borders}));
             })
