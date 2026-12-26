// SPDX-License-Identifier: MIT
// More of javafx.scene: a cursor made of an image, the depth test of nodes in a scene with a depth buffer, the cache hints of a node,
// and a snapshot delivered later as a SnapshotResult.
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/DepthTest.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/ImageCursor.hpp>
#include <CNAUI/scene/PerspectiveCamera.hpp>
#include <CNAUI/scene/SnapshotParameters.hpp>
#include <CNAUI/scene/SnapshotResult.hpp>
#include <CNAUI/scene/SubScene.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/image/ImageView.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    /// A cursor of 24 by 24: a filled circle with a ring and its hot spot in the middle.
    std::shared_ptr<image::WritableImage> target()
    {
        auto image = std::make_shared<image::WritableImage>(24, 24);
        for (int y = 0; y < 24; ++y)
            for (int x = 0; x < 24; ++x)
            {
                const double d = std::hypot(x - 11.5, y - 11.5);
                image->getPixelWriter()->setColor(x, y, d < 4 ? Color::CRIMSON : d > 9 && d < 11.5 ? Color::BLACK : Color::TRANSPARENT);
            }
        return image;
    }
}

CNAUI_SAMPLE("javafx.scene", "ImageCursor",
             "A cursor drawn by the program: an ImageCursor with its hot spot in the middle, over the box. Two cards in a scene with a depth "
             "buffer: with DepthTest ENABLE the nearer one hides the other wherever it is in the list, with DISABLE the later one is drawn "
             "on top. CacheHint tells how a cached node may be reused. A snapshot taken later arrives as a SnapshotResult.",
             [](samples::Context& context) -> NodePtr {
                 const ImageCursor cursor(target(), 12, 12);
                 auto box = std::make_shared<layout::StackPane>(std::make_shared<Label>("move the mouse here"));
                 box->setPrefSize(220, 80);
                 box->setMaxSize(220, 80);
                 box->setStyle("-fx-background-color: #f1f3f5; -fx-border-color: #adb5bd;");
                 box->setCursor(cursor);
                 auto describe = button("describe the cursor", [cursor, &context] {
                     context.log(std::format("image {:.0f} by {:.0f}, hot spot {:.0f}, {:.0f}; best size for 32 by 32: {}; colors {}", cursor.getImage()->getWidth(), cursor.getImage()->getHeight(),
                                             cursor.getHotspotX(), cursor.getHotspotY(), ImageCursor::getBestSize(32, 32).toString(), ImageCursor::getMaximumColors()));
                 });

                 auto near = std::make_shared<shape::Rectangle>(-60, -40, 120, 80);
                 near->setFill(Color::web("#4dabf7"));
                 near->setTranslateZ(-40);
                 auto far = std::make_shared<shape::Rectangle>(-20, -10, 120, 80);
                 far->setFill(Color::web("#ff8787"));
                 far->setTranslateZ(40);
                 auto cards = std::make_shared<Group>(near, far); // the far card comes later in the list
                 auto camera = std::make_shared<PerspectiveCamera>(true);
                 camera->setTranslateZ(-500);
                 camera->setFarClip(2000); // 100 by default, as in JavaFX: the cards would lie behind it
                 auto world = std::make_shared<SubScene>(std::make_shared<Group>(cards), 300, 160, true, SceneAntialiasing::DISABLED);
                 world->setFill(Color::WHITE);
                 world->setCamera(camera);
                 auto depth = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("INHERIT", "ENABLE", "DISABLE"));
                 depth->setValue("INHERIT");
                 depth->valueProperty().addListener([cards](const auto&, const std::string&, const std::string& now) {
                     cards->setDepthTest(now == "ENABLE" ? DepthTest::ENABLE : now == "DISABLE" ? DepthTest::DISABLE : DepthTest::INHERIT);
                 });

                 auto hint = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("DEFAULT", "SPEED", "QUALITY", "SCALE", "ROTATE", "SCALE_AND_ROTATE"));
                 hint->setValue("DEFAULT");
                 hint->valueProperty().addListener([box, &context](const auto&, const std::string&, const std::string& now) {
                     box->setCache(true);
                     box->setCacheHint(now == "SPEED" ? CacheHint::SPEED : now == "QUALITY" ? CacheHint::QUALITY : now == "SCALE" ? CacheHint::SCALE : now == "ROTATE" ? CacheHint::ROTATE : now == "SCALE_AND_ROTATE" ? CacheHint::SCALE_AND_ROTATE : CacheHint::DEFAULT);
                     context.log("cache " + std::string(box->isCache() ? "on" : "off") + ", hint " + now);
                 });

                 auto picture = std::make_shared<image::ImageView>();
                 auto later = button("snapshot of the 3D view, later", [world, picture, &context] {
                     SnapshotParameters parameters;
                     parameters.setFill(Color::LIGHTYELLOW);
                     world->snapshot([picture, &context](const SnapshotResult<Node>& result) {
                         picture->setImage(result.getImage());
                         picture->setFitWidth(150);
                         picture->setPreserveRatio(true);
                         context.log(std::format("SnapshotResult: {:.0f} by {:.0f} from {}", result.getImage()->getWidth(), result.getImage()->getHeight(), result.getSource()->getTypeSelector()));
                     }, parameters);
                     context.log("snapshot asked for");
                 });
                 return std::make_shared<layout::VBox>(12, group("ImageCursor", {row({box, describe})}), group("DepthTest of the group of cards", {row({world, depth})}),
                                                       group("CacheHint of the box", {hint}), group("SnapshotResult", {row({later, picture})}));
             })
