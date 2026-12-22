// SPDX-License-Identifier: MIT
// Blend modes, letters with an outline, a cursor of its own, moving pixels, and a picture that fingers or the
// mouse can move, zoom and turn: drag it, turn the wheel over it, or turn the wheel with Ctrl.
#include <cmath>
#include <numbers>
#include <vector>

#include <CNAUI/animation/AnimationTimer.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/ImageCursor.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/effect/BlendMode.hpp>
#include <CNAUI/scene/image/ImageView.hpp>
#include <CNAUI/scene/image/PixelBuffer.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/TilePane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/text/Text.hpp>

using namespace cnaui;
using namespace cnaui::scene;
using effect::BlendMode;
using paint::Color;

class BlendingAndGestures : public application::Application
{
    static constexpr int SIZE = 96;

    /// Colors that move, computed for every frame.
    class Plasma : public animation::AnimationTimer
    {
    public:
        Plasma() : memory(SIZE * SIZE), buffer(std::make_shared<image::PixelBuffer<std::uint32_t>>(SIZE, SIZE, memory, image::PixelFormat::getIntArgbPreInstance())) {}
        void handle(long long now) override
        {
            const double t = static_cast<double>(now) / 1e9;
            buffer->updateBuffer([t](auto& pixels) {
                const auto wave = [](double v) { return static_cast<std::uint32_t>(127.5 + 127.5 * std::sin(v)); };
                for (int y = 0; y < SIZE; ++y)
                    for (int x = 0; x < SIZE; ++x)
                    {
                        const double v = std::sin(x / 9.0 + t) + std::sin(y / 7.0 - t) + std::sin(std::hypot(x - 48, y - 48) / 8 + t);
                        pixels.getBuffer()[static_cast<std::size_t>(y * SIZE + x)] = 0xff000000U | wave(v * 2) << 16 | wave(v * 2 + 2) << 8 | wave(v * 2 + 4);
                    }
                return std::nullopt;
            });
        }
        std::vector<std::uint32_t> memory;
        std::shared_ptr<image::PixelBuffer<std::uint32_t>> buffer;
    };
    Plasma plasma_;

    static std::shared_ptr<Node> blended(const std::string& name, BlendMode mode)
    {
        auto below = std::make_shared<shape::Rectangle>(4, 4, 44, 44);
        below->setFill(Color::web("#3a7bd5"));
        auto above = std::make_shared<shape::Circle>(44, 40, 24, Color::web("#f0a030"));
        above->setBlendMode(mode);
        auto group = std::make_shared<Group>(below, above);
        group->setBlendMode(BlendMode::SRC_OVER); // the modes stay inside of the group
        auto box = std::make_shared<layout::VBox>(4, group, std::make_shared<control::Label>(name));
        box->setAlignment(geometry::Pos::CENTER);
        return box;
    }
    /// A ring with a cross in its middle.
    static ImageCursor target()
    {
        auto picture = std::make_shared<image::WritableImage>(32, 32);
        const auto writer = picture->getPixelWriter();
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x)
            {
                const double distance = std::hypot(x - 15.5, y - 15.5);
                if ((distance > 11 && distance < 14.5) || (distance < 8 && (x == 15 || x == 16 || y == 15 || y == 16)))
                    writer->setColor(x, y, Color::CRIMSON);
            }
        return ImageCursor(picture, 16, 16);
    }

public:
    void start(stage::Stage& stage) override
    {
        auto tiles = std::make_shared<layout::TilePane>(14, 10);
        tiles->setPrefColumns(6);
        for (const auto& [name, mode] : {std::pair("MULTIPLY", BlendMode::MULTIPLY), {"SCREEN", BlendMode::SCREEN}, {"OVERLAY", BlendMode::OVERLAY}, {"DARKEN", BlendMode::DARKEN},
                                         {"LIGHTEN", BlendMode::LIGHTEN}, {"ADD", BlendMode::ADD}, {"DIFFERENCE", BlendMode::DIFFERENCE}, {"EXCLUSION", BlendMode::EXCLUSION},
                                         {"HARD_LIGHT", BlendMode::HARD_LIGHT}, {"SOFT_LIGHT", BlendMode::SOFT_LIGHT}, {"COLOR_DODGE", BlendMode::COLOR_DODGE}, {"COLOR_BURN", BlendMode::COLOR_BURN}})
            tiles->getChildren().add(blended(name, mode));

        auto title = std::make_shared<text::Text>("Outline");
        title->setFont(text::Font::font("System", text::FontWeight::BOLD, 54));
        title->setFill(Color::web("#ffe08a"));
        title->setStroke(Color::web("#8a4b00"));
        title->setStrokeWidth(2);

        plasma_.start();
        auto moving = std::make_shared<image::ImageView>(std::make_shared<image::WritableImage>(plasma_.buffer));

        auto status = std::make_shared<control::Label>("Drag the picture, turn the wheel over it, or turn it with Ctrl; two fingers do the same.");
        auto picture = std::make_shared<Group>();
        auto card = std::make_shared<shape::Rectangle>(150, 100);
        card->setFill(Color::web("#6aa84f"));
        card->setArcWidth(16);
        card->setArcHeight(16);
        auto sun = std::make_shared<shape::Circle>(110, 34, 18, Color::GOLD);
        picture->getChildren().addAll(card, sun);
        picture->relocate(70, 60);
        picture->setCursor(target());
        const auto tell = [status, raw = picture.get()] {
            const auto whole = [](double v) { return std::to_string(static_cast<int>(std::lround(v))); };
            status->setText("Zoom " + whole(raw->getScaleX() * 100) + " %, turned by " + whole(raw->getRotate()) + "°");
        };
        const auto zoom = [raw = picture.get(), tell](double factor) {
            const double scale = std::clamp(raw->getScaleX() * factor, 0.3, 4.0);
            raw->setScaleX(scale);
            raw->setScaleY(scale);
            tell();
        };
        picture->setOnMousePressed([this](input::MouseEvent& event) { last_ = {event.getSceneX(), event.getSceneY()}; });
        picture->setOnMouseDragged([this, raw = picture.get(), tell](input::MouseEvent& event) {
            raw->setTranslateX(raw->getTranslateX() + event.getSceneX() - last_.getX());
            raw->setTranslateY(raw->getTranslateY() + event.getSceneY() - last_.getY());
            last_ = {event.getSceneX(), event.getSceneY()};
            tell();
        });
        picture->setOnScroll([raw = picture.get(), zoom, tell](input::ScrollEvent& event) {
            if (event.isDirect()) // fingers move it
            {
                raw->setTranslateX(raw->getTranslateX() + event.getDeltaX());
                raw->setTranslateY(raw->getTranslateY() + event.getDeltaY());
            }
            else if (event.isControlDown())
                raw->setRotate(raw->getRotate() + event.getDeltaY() / 4);
            else
                zoom(event.getDeltaY() > 0 ? 1.1 : 1 / 1.1);
            tell();
            event.consume();
        });
        picture->setOnZoom([zoom](input::ZoomEvent& event) { zoom(event.getZoomFactor()); });
        picture->setOnRotate([raw = picture.get(), tell](input::RotateEvent& event) {
            raw->setRotate(raw->getRotate() + event.getAngle());
            tell();
        });
        auto table = std::make_shared<layout::Pane>(picture);
        table->setMinSize(300, 240);
        table->setStyle("-fx-background-color: white; -fx-border-color: gray;");
        auto clip = std::make_shared<shape::Rectangle>();
        clip->widthProperty().bind(table->widthProperty());
        clip->heightProperty().bind(table->heightProperty());
        table->setClip(clip);

        auto side = std::make_shared<layout::VBox>(16, title, moving);
        side->setAlignment(geometry::Pos::CENTER);
        auto lower = std::make_shared<layout::HBox>(20, side, table);
        layout::HBox::setHgrow(table, layout::Priority::ALWAYS);
        auto root = std::make_shared<layout::VBox>(16, tiles, lower, status);
        layout::VBox::setVgrow(lower, layout::Priority::ALWAYS);
        root->setPadding(geometry::Insets(16));
        stage.setTitle("Blending and gestures");
        stage.setScene(std::make_shared<Scene>(root, 760, 580));
        stage.show();
    }

private:
    geometry::Point2D last_;
};

int main(int argc, char** argv)
{
    return application::Application::launch<BlendingAndGestures>(argc, argv);
}
