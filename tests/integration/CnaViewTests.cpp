// SPDX-License-Identifier: MIT
// A part of the user interface that the application draws with CNA itself.
#include <gtest/gtest.h>

#include "CNAUI/cna/CnaView.hpp"
#include "CNAUI/cna/UiComponent.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "Microsoft/Xna/Framework/Graphics/BasicEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectPass.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectTechnique.hpp"
#include "Microsoft/Xna/Framework/Graphics/RasterizerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexPositionColor.hpp"
#include "Microsoft/Xna/Framework/GraphicsDeviceManager.hpp"

namespace xna = Microsoft::Xna::Framework;
namespace gfx = Microsoft::Xna::Framework::Graphics;
using namespace cnaui;

namespace
{
    class ViewGame final : public xna::Game
    {
    public:
        ViewGame() : graphics_(this)
        {
            graphics_.setGraphicsProfileProperty(gfx::GraphicsProfile::HiDef);
            graphics_.setPreferredBackBufferWidthProperty(200);
            graphics_.setPreferredBackBufferHeightProperty(100);
        }
        std::shared_ptr<cna::UiComponent> ui;
        std::vector<xna::Color> pixels;
        [[nodiscard]] xna::Color at(int x, int y) const { return pixels.at(static_cast<std::size_t>(y * 200 + x)); }
        void frames(int count = 3)
        {
            for (int i = 0; i < count; ++i)
                RunFrameEXT();
        }

    protected:
        void Initialize() override
        {
            ui = cna::UiComponent::attach(*this);
            Game::Initialize();
        }
        void Draw(const xna::GameTime& time) override
        {
            auto& device = getGraphicsDeviceProperty();
            device.Clear(xna::Color(10, 20, 30));
            Game::Draw(time);
            pixels.resize(200 * 100);
            device.GetBackBufferData(pixels.data(), static_cast<int>(pixels.size()));
        }

    private:
        xna::GraphicsDeviceManager graphics_;
    };

    std::shared_ptr<cna::CnaView> viewOf(double width, double height)
    {
        auto view = std::make_shared<cna::CnaView>();
        view->setMinSize(width, height);
        view->setPrefSize(width, height);
        view->setMaxSize(width, height);
        return view;
    }
}

TEST(CnaViewTest, DrawsItsPictureInItsPlaceTheRightWayUp)
{
    ViewGame game;
    game.RunFrameEXT();
    auto view = viewOf(80, 60);
    int drawn = 0, width = 0, height = 0;
    view->setOnRender([&](gfx::GraphicsDevice& device, int w, int h) {
        ++drawn;
        width = w;
        height = h;
        device.Clear(xna::Color::Blue);
        // The upper left quarter in red, given in clip space.
        gfx::BasicEffect effect(device);
        effect.setVertexColorEnabledProperty(true);
        device.setRasterizerStateProperty(gfx::RasterizerState::CullNone);
        const gfx::VertexPositionColor corners[] = {{xna::Vector3(-1, 1, 0), xna::Color::Red},  {xna::Vector3(0, 1, 0), xna::Color::Red},  {xna::Vector3(0, 0, 0), xna::Color::Red},
                                                    {xna::Vector3(-1, 1, 0), xna::Color::Red}, {xna::Vector3(0, 0, 0), xna::Color::Red}, {xna::Vector3(-1, 0, 0), xna::Color::Red}};
        effect.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
        device.DrawUserPrimitives(gfx::PrimitiveType::TriangleList, corners, 0, 2);
    });
    game.ui->setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(view)));
    game.frames();
    EXPECT_EQ(width, 80);
    EXPECT_EQ(height, 60);
    EXPECT_EQ(game.at(10, 10), xna::Color::Red);
    EXPECT_EQ(game.at(60, 10), xna::Color::Blue);
    EXPECT_EQ(game.at(10, 50), xna::Color::Blue);
    EXPECT_EQ(game.at(79, 59), xna::Color::Blue);
    EXPECT_EQ(game.at(81, 10), xna::Color(10, 20, 30)) << "the game stays visible beside the view";
    EXPECT_EQ(game.at(10, 61), xna::Color(10, 20, 30));
    EXPECT_EQ(drawn, 1) << "the picture is kept";
    game.Exit();
    game.RunFrameEXT();
}

TEST(CnaViewTest, IsDrawnAgainOnRequestAndForAnotherSizeOnly)
{
    ViewGame game;
    game.RunFrameEXT();
    auto view = viewOf(50, 50);
    int drawn = 0, width = 0;
    xna::Color color = xna::Color::Red;
    view->setOnRender([&](gfx::GraphicsDevice& device, int w, int) {
        ++drawn;
        width = w;
        device.Clear(color);
    });
    auto label = std::make_shared<scene::control::Label>("a");
    game.ui->setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(view, label)));
    game.frames();
    ASSERT_EQ(drawn, 1);
    label->setText("b"); // the user interface is painted again, the picture is not
    game.frames();
    EXPECT_EQ(drawn, 1);
    color = xna::Color::Lime;
    view->requestRender();
    game.frames();
    EXPECT_EQ(drawn, 2);
    // Not on the diagonal: CNA's software renderer leaves a gap between the two triangles of any picture there.
    EXPECT_EQ(game.at(30, 15), xna::Color::Lime);
    view->setMinSize(70, 50);
    view->setPrefSize(70, 50);
    view->setMaxSize(70, 50);
    game.frames();
    EXPECT_EQ(drawn, 3);
    EXPECT_EQ(width, 70);
    game.Exit();
    game.RunFrameEXT();
}

TEST(CnaViewTest, TellsWhenTheDeviceGoes)
{
    auto view = viewOf(50, 50);
    int released = 0;
    view->setOnRender([](gfx::GraphicsDevice& device, int, int) { device.Clear(xna::Color::Red); });
    view->setOnRelease([&] { ++released; });
    {
        ViewGame game;
        game.RunFrameEXT();
        game.ui->setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(view)));
        game.frames();
        EXPECT_EQ(released, 0);
        game.Exit();
        game.RunFrameEXT();
    }
    EXPECT_EQ(released, 1);
}

TEST(CnaViewTest, TakesTheMouse)
{
    ViewGame game;
    game.RunFrameEXT();
    auto view = viewOf(50, 50);
    EXPECT_TRUE(view->blocksMouse());
    EXPECT_TRUE(view->contains(10, 10) || view->getWidth() == 0);
    game.ui->setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(view)));
    game.frames();
    EXPECT_TRUE(view->contains(10, 10));
    EXPECT_FALSE(view->contains(60, 10));
    game.Exit();
    game.RunFrameEXT();
}
