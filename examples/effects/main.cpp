// SPDX-License-Identifier: MIT
// Effects of javafx.scene.effect on the same picture, and the opacity of a group.
#include <CNAUI/animation/FadeTransition.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/effect/Effects.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/TilePane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/text/Text.hpp>

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::effect;
using paint::Color;

class Effects : public application::Application
{
    static std::shared_ptr<Group> picture()
    {
        auto square = std::make_shared<shape::Rectangle>(50, 50);
        square->setFill(Color::web("#2f7dd1"));
        auto circle = std::make_shared<shape::Circle>(50, 40, 25, Color::web("#e0762f"));
        auto text = std::make_shared<text::Text>(8, 34, "CNAUI");
        text->setFont(text::Font::font("System", text::FontWeight::BOLD, 20));
        text->setFill(Color::WHITE);
        return std::make_shared<Group>(square, circle, text);
    }
    std::shared_ptr<layout::TilePane> tiles_ = std::make_shared<layout::TilePane>(8, 8);

    std::shared_ptr<Group> add(const std::string& name, std::shared_ptr<Effect> effect)
    {
        auto group = picture();
        group->setEffect(std::move(effect));
        auto box = std::make_shared<layout::VBox>(14, group, std::make_shared<control::Label>(name));
        box->setAlignment(geometry::Pos::CENTER);
        box->setPrefSize(150, 128);
        tiles_->getChildren().add(box);
        return group;
    }

public:
    void start(stage::Stage& stage) override
    {
        auto blur = std::make_shared<GaussianBlur>(4);
        add("GaussianBlur", blur);
        add("MotionBlur", std::make_shared<MotionBlur>(20, 12));
        add("DropShadow", std::make_shared<DropShadow>(8, 5, 5, Color::rgb(0, 0, 0, 0.6)));
        add("InnerShadow", std::make_shared<InnerShadow>(8, 3, 3, Color::BLACK));
        add("Reflection", std::make_shared<Reflection>(2, 0.5, 0.5, 0));
        add("ColorAdjust", std::make_shared<ColorAdjust>(0.4, 0, 0, 0));
        add("SepiaTone", std::make_shared<SepiaTone>());
        add("Glow", std::make_shared<Glow>(0.8));
        add("Lighting", std::make_shared<Lighting>(std::make_shared<Light::Distant>(-135, 50, Color::WHITE)));
        add("PerspectiveTransform", std::make_shared<PerspectiveTransform>(0, 10, 75, 0, 75, 65, 0, 50));
        add("Blend: DIFFERENCE", std::make_shared<Blend>(BlendMode::DIFFERENCE, nullptr, std::make_shared<ColorInput>(0, 0, 75, 65, Color::web("#7fd13f"))));
        auto faded = add("Opacity of a group", nullptr);
        faded->setOpacity(0.4);
        auto turned = add("Rotated shadow", std::make_shared<DropShadow>(6, 10, 0, Color::rgb(0, 0, 0, 0.6)));
        turned->setRotate(30);
        auto clipped = add("Clip of text", nullptr);
        auto letters = std::make_shared<text::Text>(0, 50, "ABC");
        letters->setFont(text::Font::font("System", text::FontWeight::BOLD, 40));
        clipped->setClip(letters);
        auto fading = add("FadeTransition", nullptr);
        auto fade = std::make_shared<animation::FadeTransition>(util::Duration::seconds(1), fading);
        fade->setFromValue(1);
        fade->setToValue(0.1);
        fade->setAutoReverse(true);
        fade->setCycleCount(animation::Animation::INDEFINITE);
        fade->play();

        auto radius = std::make_shared<control::Slider>(0, 20, 4);
        blur->radiusProperty().bindBidirectional(radius->valueProperty());
        auto bar = std::make_shared<layout::HBox>(8, std::make_shared<control::Label>("Radius of the blur"), radius);
        bar->setPadding(geometry::Insets(10));
        tiles_->setPadding(geometry::Insets(10));
        auto root = std::make_shared<layout::BorderPane>(tiles_);
        root->setBottom(bar);
        stage.setScene(std::make_shared<Scene>(root, 820, 480));
        stage.setTitle("Effects");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<Effects>(argc, argv); }
