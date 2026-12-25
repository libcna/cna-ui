// SPDX-License-Identifier: MIT
// A real CNA game with a user interface, run frame by frame.
#include <gtest/gtest.h>

#include <functional>
#include <optional>

#include "CNAUI/cna/UiComponent.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/GraphicsDeviceManager.hpp"
#include "Microsoft/Xna/Framework/Input/Keyboard.hpp"
#include "Microsoft/Xna/Framework/Input/TextInputEXT.hpp"
#include "Microsoft/Xna/Framework/Input/Touch/TouchPanel.hpp"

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
        std::optional<xna::Vector2> finger; ///< on the touch screen
        std::function<void()> beforeInput;  ///< what the platform delivers before the next frame takes its input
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
            using xna::Input::Touch::TouchPanel;
            TouchPanel::SetFinger(0, finger ? 5 : TouchPanel::NO_FINGER, finger.value_or(xna::Vector2(0, 0)));
            if (beforeInput)
                std::exchange(beforeInput, {})();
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

TEST(UiComponentTest, PassesTouchesOn)
{
    TestGame game;
    game.RunFrameEXT();
    auto root = std::make_shared<scene::layout::VBox>();
    root->setStyle("-fx-background-color: red");
    std::string seen;
    root->addEventHandler(scene::input::TouchEvent::ANY, [&](scene::input::TouchEvent& event) {
        const auto point = event.getTouchPoint();
        seen += std::string(event.getEventType().getName()) + " " + std::to_string(static_cast<int>(point.getX())) + "," + std::to_string(static_cast<int>(point.getY())) + "; ";
    });
    double scrolled = 0;
    root->setOnScroll([&](scene::input::ScrollEvent& event) { scrolled += event.getDeltaX(); });
    game.ui->setScene(std::make_shared<scene::Scene>(root));
    const auto step = [&](std::optional<xna::Vector2> finger) {
        game.finger = finger;
        const int before = game.updates;
        for (int i = 0; i < 100 && game.updates == before; ++i)
            game.RunFrameEXT();
    };
    step(std::nullopt);
    if (!game.getIsActiveProperty())
        GTEST_SKIP() << "the window does not have the focus";
    step(xna::Vector2(20, 30));
    step(xna::Vector2(20, 30));
    step(xna::Vector2(60, 30));
    step(std::nullopt);
    step(std::nullopt);
    EXPECT_EQ(seen, "TOUCH_PRESSED 20,30; TOUCH_MOVED 60,30; TOUCH_RELEASED 60,30; ");
    EXPECT_EQ(scrolled, 40);
    game.Exit();
    game.RunFrameEXT();
}

// Keys and the characters that they type come in the order in which they were pressed, also when they come in one
// frame, as a browser delivers what a fast typist or a test types: "ab" and Enter give "ab", and a Backspace between
// characters takes away the one before it.
TEST(UiComponentTest, TypedCharactersKeepTheirPlaceAmongTheKeys)
{
    TestGame game;
    game.RunFrameEXT();
    auto field = std::make_shared<scene::control::TextField>();
    std::vector<std::string> entered;
    field->setOnAction([&] { entered.push_back(field->getText()); });
    game.ui->setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(field)));
    const auto step = [&] {
        const int before = game.updates;
        for (int i = 0; i < 100 && game.updates == before; ++i)
            game.RunFrameEXT();
    };
    step();
    if (!game.getIsActiveProperty())
        GTEST_SKIP() << "the window does not have the focus";
    field->requestFocus();
    using xna::Input::Keys;
    const auto press = [](Keys key, char16_t typed = 0) {
        xna::Input::Keyboard::KeyDownEXT(key);
        if (typed != 0)
            xna::Input::TextInputEXT::TextInput(static_cast<SharpRuntime::charcs>(typed));
    };
    game.beforeInput = [&] {
        press(Keys::A, u'a');
        press(Keys::B, u'b');
        press(Keys::Enter);
        press(Keys::C, u'c');
        press(Keys::Back);
        press(Keys::D, u'\u017E'); // a key of another layout: ž
        press(Keys::Enter);
    };
    step();
    step();
    EXPECT_EQ(entered, (std::vector<std::string>{"ab", "ab\u017E"}));
    game.Exit();
    game.RunFrameEXT();
}
