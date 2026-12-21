// SPDX-License-Identifier: MIT
// A real CNA game with a user interface, run frame by frame.
#include <gtest/gtest.h>

#include "CNAUI/cna/UiComponent.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/GraphicsDeviceManager.hpp"

namespace xna = Microsoft::Xna::Framework;
using namespace cnaui;

namespace
{
    class TestGame final : public xna::Game
    {
    public:
        TestGame() : graphics_(this)
        {
            graphics_.setGraphicsProfileProperty(xna::Graphics::GraphicsProfile::HiDef); // for GetBackBufferData
            graphics_.setPreferredBackBufferWidthProperty(200);
            graphics_.setPreferredBackBufferHeightProperty(100);
        }
        std::shared_ptr<cna::UiComponent> ui;
        std::vector<xna::Color> pixels;
        int updates = 0;
        bool stateKept = false;
        [[nodiscard]] xna::Color at(int x, int y) const { return pixels.at(static_cast<std::size_t>(y * 200 + x)); }

    protected:
        void Initialize() override
        {
            ui = cna::UiComponent::attach(*this);
            Game::Initialize();
        }
        void Update(xna::GameTime& time) override
        {
            ++updates;
            ui->processInput();
            Game::Update(time);
        }
        void Draw(const xna::GameTime& time) override
        {
            auto& device = getGraphicsDeviceProperty();
            device.Clear(xna::Color(10, 20, 30));
            device.setBlendStateProperty(xna::Graphics::BlendState::Additive);
            Game::Draw(time);
            stateKept = device.getBlendStateProperty().getNameProperty() == xna::Graphics::BlendState::Additive.getNameProperty();
            pixels.resize(200 * 100);
            device.GetBackBufferData(pixels.data(), static_cast<int>(pixels.size()));
        }

    private:
        xna::GraphicsDeviceManager graphics_;
    };
}

TEST(UiComponentTest, DrawsOverTheGameAndKeepsItsState)
{
    TestGame game;
    game.RunFrameEXT();
    auto panel = std::make_shared<scene::layout::VBox>();
    panel->setPrefSize(50, 40);
    panel->setMaxSize(50, 40);
    panel->setStyle("-fx-background-color: red");
    int fired = 0;
    auto button = std::make_shared<scene::control::Button>("Go");
    button->setOnAction([&] { ++fired; });
    auto root = std::make_shared<scene::layout::VBox>(panel, button);
    game.ui->setScene(std::make_shared<scene::Scene>(root));
    for (int i = 0; i < 3; ++i)
        game.RunFrameEXT();
    EXPECT_GE(game.updates, 1);
    EXPECT_EQ(game.at(20, 20).getRProperty(), 255);
    EXPECT_EQ(game.at(20, 20).getGProperty(), 0);
    // Beside the panel the game stays visible: the scene has no background of its own.
    EXPECT_EQ(game.at(150, 20).getRProperty(), 10);
    EXPECT_EQ(game.at(150, 20).getBProperty(), 30);
    EXPECT_TRUE(game.stateKept);
    EXPECT_FALSE(game.ui->wantsKeyboard());
    EXPECT_FALSE(button->isFocused());
    button->requestFocus();
    EXPECT_TRUE(game.ui->wantsKeyboard());
    button->fire();
    EXPECT_EQ(fired, 1);
    // Waiting for a dialog would stop the game, so it is refused.
    stage::Stage dialog;
    EXPECT_THROW(dialog.showAndWait(), std::logic_error);
    game.ui->setScene(nullptr);
    game.RunFrameEXT();
    EXPECT_EQ(game.at(20, 20).getRProperty(), 10);
    game.Exit();
    game.RunFrameEXT();
}
