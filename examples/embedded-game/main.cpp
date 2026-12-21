// SPDX-License-Identifier: MIT
// A CNA game with a CNAUI user interface on top. The game moves its ball with the arrow keys and
// the mouse, unless the user interface needs them.
#include <CNAUI/cna/UiComponent.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

#include <Microsoft/Xna/Framework/Game.hpp>
#include <Microsoft/Xna/Framework/GraphicsDeviceManager.hpp>
#include <Microsoft/Xna/Framework/Graphics/SpriteBatch.hpp>
#include <Microsoft/Xna/Framework/Graphics/Texture2D.hpp>
#include <Microsoft/Xna/Framework/Input/Keyboard.hpp>
#include <Microsoft/Xna/Framework/Input/Mouse.hpp>
#include <Microsoft/Xna/Framework/Input/MouseState.hpp>

namespace xna = Microsoft::Xna::Framework;
using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class DemoGame : public xna::Game
{
public:
    DemoGame() : graphics_(this)
    {
        graphics_.setPreferredBackBufferWidthProperty(640);
        graphics_.setPreferredBackBufferHeightProperty(400);
        setIsMouseVisibleProperty(true);
        getWindowProperty().setTitleProperty("CNAUI inside a CNA game");
    }

protected:
    void Initialize() override
    {
        ui_ = cna::UiComponent::attach(*this);
        createUi();
        Game::Initialize();
    }

    void LoadContent() override
    {
        batch_ = std::make_unique<xna::Graphics::SpriteBatch>(getGraphicsDeviceProperty());
        white_ = std::make_unique<xna::Graphics::Texture2D>(getGraphicsDeviceProperty(), 1, 1);
        const xna::Color pixel = xna::Color::White;
        white_->SetData(&pixel, 1);
        Game::LoadContent();
    }

    void Update(xna::GameTime& time) override
    {
        ui_->processInput(); // first the user interface, then the game with what is left
        const float step = 240.0F * static_cast<float>(time.getElapsedGameTimeProperty().getTotalSecondsProperty()) * speed_;
        if (!ui_->wantsKeyboard())
        {
            const auto keys = xna::Input::Keyboard::GetState();
            using xna::Input::Keys;
            x_ += step * static_cast<float>(keys.IsKeyDown(Keys::Right) - keys.IsKeyDown(Keys::Left));
            y_ += step * static_cast<float>(keys.IsKeyDown(Keys::Down) - keys.IsKeyDown(Keys::Up));
        }
        const auto mouse = xna::Input::Mouse::GetState();
        if (!ui_->wantsMouse() && mouse.getLeftButtonProperty() == xna::Input::ButtonState::Pressed)
        {
            x_ = static_cast<float>(mouse.getXProperty());
            y_ = static_cast<float>(mouse.getYProperty());
        }
        position_->setText("Box at " + std::to_string(static_cast<int>(x_)) + ", " + std::to_string(static_cast<int>(y_)));
        Game::Update(time);
    }

    void Draw(const xna::GameTime& time) override
    {
        getGraphicsDeviceProperty().Clear(xna::Color(24, 48, 72));
        batch_->Begin();
        for (int i = 0; i < 640; i += 40)
            batch_->Draw(*white_, xna::Rectangle(i, 0, 1, 400), xna::Color(40, 70, 100));
        batch_->Draw(*white_, xna::Rectangle(static_cast<int>(x_) - 15, static_cast<int>(y_) - 15, 30, 30), xna::Color::Orange);
        batch_->End();
        Game::Draw(time); // draws the components, that is the user interface, on top
    }

private:
    void createUi()
    {
        position_ = std::make_shared<Label>();
        auto reset = std::make_shared<Button>("Back to the middle");
        reset->setOnAction([this] {
            x_ = 320;
            y_ = 200;
        });
        auto fast = std::make_shared<CheckBox>("Fast");
        fast->selectedProperty().subscribe([this, box = fast.get()] { speed_ = box->isSelected() ? 3.0F : 1.0F; });
        auto panel = std::make_shared<VBox>(10, position_, reset, fast);
        panel->setPadding(geometry::Insets(12));
        panel->setStyle("-fx-background-color: rgba(246, 247, 249, 0.88); -fx-background-radius: 0 0 8 0");
        auto root = std::make_shared<BorderPane>();
        auto column = std::make_shared<VBox>(panel);
        root->setLeft(column);
        ui_->setScene(std::make_shared<scene::Scene>(root));
    }

    xna::GraphicsDeviceManager graphics_;
    std::shared_ptr<cna::UiComponent> ui_;
    std::shared_ptr<Label> position_;
    std::unique_ptr<xna::Graphics::SpriteBatch> batch_;
    std::unique_ptr<xna::Graphics::Texture2D> white_;
    float x_ = 320, y_ = 200, speed_ = 1;
};

int main()
{
    DemoGame game;
    game.Run();
    return 0;
}
