// SPDX-License-Identifier: MIT
#include "CNAUI/cna/UiComponent.hpp"

#include <stdexcept>

#include "CNAUI/detail/UiThread.hpp"
#include "CnaPlatform.hpp"
#include "CnaRenderer.hpp"
#include "InputPump.hpp"
#include "Microsoft/Xna/Framework/GameComponentCollection.hpp"

namespace cnaui::cna
{
    using namespace Microsoft::Xna::Framework;

    struct UiComponent::Implementation final : CnaPlatform
    {
        explicit Implementation(Game& owner) : game(owner), host(*this), input(host, owner.getWindowProperty())
        {
            auto& thread = detail::UiThread::instance();
            if (!thread.isAttached())
            {
                thread.attach();
                attachedThread = true;
            }
            stage.makePrimary(host);
        }
        ~Implementation() override
        {
            stage.setScene(nullptr);
            if (attachedThread)
                detail::UiThread::instance().detach();
        }
        void place()
        {
            const auto& viewport = game.getGraphicsDeviceProperty().getViewportProperty();
            x_ = viewport.getXProperty();
            y_ = viewport.getYProperty();
            host.resize(viewport.getWidthProperty() / scale_, viewport.getHeightProperty() / scale_, scale_);
        }
        [[nodiscard]] geometry::Point2D pointer() const
        {
            const auto state = Input::Mouse::GetState();
            return {(state.getXProperty() - x_) / scale_, (state.getYProperty() - y_) / scale_};
        }
        void setScale(double scale) { scale_ = scale; }
        [[nodiscard]] double scale() const { return scale_; }
        void pollInput() { input.poll(inputEnabled && game.getIsActiveProperty(), x_, y_, scale_); }

        Game& game;
        detail::UiHost host;
        InputPump input;
        stage::Stage stage;
        std::unique_ptr<CnaRenderer> renderer;
        Microsoft::Xna::Framework::Graphics::GraphicsDevice* graphicsDevice = nullptr;
        Microsoft::Xna::Framework::Graphics::GraphicsDevice* device() override { return graphicsDevice; }
        bool inputEnabled = true;
        bool inputDone = false;
        bool attachedThread = false;
    };

    std::shared_ptr<UiComponent> UiComponent::attach(Game& game)
    {
        auto component = std::make_shared<UiComponent>(game);
        game.getComponentsProperty().Add(std::shared_ptr<IGameComponent>(component));
        return component;
    }

    UiComponent::UiComponent(Game& game) : DrawableGameComponent(game), implementation_(std::make_unique<Implementation>(game)) {}
    UiComponent::~UiComponent() = default;

    void UiComponent::setScene(std::shared_ptr<scene::Scene> scene)
    {
        if (scene)
            scene->setOverlay(true);
        implementation_->stage.setScene(std::move(scene));
        if (!implementation_->stage.isShowing())
            implementation_->stage.show();
    }
    std::shared_ptr<scene::Scene> UiComponent::getScene() const { return implementation_->stage.getScene(); }
    stage::Stage& UiComponent::getStage() const { return implementation_->stage; }

    void UiComponent::processInput()
    {
        implementation_->place();
        implementation_->pollInput();
        implementation_->inputDone = true;
    }
    bool UiComponent::wantsMouse() const { return implementation_->inputEnabled && implementation_->host.wantsMouse(implementation_->pointer()); }
    bool UiComponent::wantsKeyboard() const { return implementation_->inputEnabled && implementation_->host.wantsKeyboard(); }

    void UiComponent::setInputEnabled(bool enabled) { implementation_->inputEnabled = enabled; }
    bool UiComponent::isInputEnabled() const { return implementation_->inputEnabled; }
    void UiComponent::setUiScale(double scale)
    {
        if (!(scale > 0))
            throw std::invalid_argument("UiComponent.setUiScale: the scale must be positive");
        implementation_->setScale(scale);
    }
    double UiComponent::getUiScale() const { return implementation_->scale(); }

    void UiComponent::Update(GameTime& gameTime)
    {
        DrawableGameComponent::Update(gameTime);
        if (!implementation_->inputDone)
            processInput();
        implementation_->inputDone = false;
        detail::UiThread::instance().pump();
        implementation_->host.pulse();
    }

    void UiComponent::Draw(const GameTime& gameTime)
    {
        DrawableGameComponent::Draw(gameTime);
        if (!implementation_->renderer)
        {
            implementation_->graphicsDevice = &getGraphicsDeviceProperty();
            implementation_->renderer = std::make_unique<CnaRenderer>(getGraphicsDeviceProperty());
            implementation_->host.setMeshesLitByRenderer(implementation_->renderer->lightsMeshes()); // decision 19
        }
        implementation_->renderer->draw(implementation_->host.frame());
    }

    void UiComponent::UnloadContent()
    {
        implementation_->renderer.reset();
        implementation_->graphicsDevice = nullptr;
        DrawableGameComponent::UnloadContent();
    }
    void UiComponent::Dispose(bool disposing)
    {
        if (implementation_)
            implementation_->renderer.reset();
        DrawableGameComponent::Dispose(disposing);
    }
}
