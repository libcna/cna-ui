// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Stage.hpp"
#include "Microsoft/Xna/Framework/DrawableGameComponent.hpp"
#include "Microsoft/Xna/Framework/Game.hpp"

namespace cnaui::cna
{
    /// A CNAUI user interface inside a CNA game.
    ///
    ///     ui_ = cnaui::cna::UiComponent::attach(*this);
    ///     ui_->setScene(scene);
    ///
    /// It uses the game's window, device, input and loop, and draws over the viewport after the
    /// game when Game::Draw() is called at the end of the game's own Draw(). The scene is an
    /// overlay: its fill is not painted, and the keyboard belongs to the game until the user clicks
    /// a control.
    ///
    /// Input is never taken away from the game. Call processInput() at the start of Update() and
    /// ask wantsMouse() and wantsKeyboard() before reacting to the mouse or the keyboard.
    class UiComponent : public Microsoft::Xna::Framework::DrawableGameComponent
    {
    public:
        /// Creates a component and adds it to the game.
        [[nodiscard]] static std::shared_ptr<UiComponent> attach(Microsoft::Xna::Framework::Game& game);
        explicit UiComponent(Microsoft::Xna::Framework::Game& game);
        ~UiComponent() override;

        void setScene(std::shared_ptr<scene::Scene> scene);
        [[nodiscard]] std::shared_ptr<scene::Scene> getScene() const;
        /// The window that the scene belongs to; owner for popups and dialogs.
        [[nodiscard]] stage::Stage& getStage() const;

        /// Passes the input of this frame to the user interface. Without a call from the game it
        /// happens in Update().
        void processInput();
        /// Whether the pointer is over the user interface or was pressed there.
        [[nodiscard]] bool wantsMouse() const;
        /// Whether a control has the keyboard focus.
        [[nodiscard]] bool wantsKeyboard() const;

        /// Without input the user interface is only shown.
        void setInputEnabled(bool enabled);
        [[nodiscard]] bool isInputEnabled() const;
        /// Size of one unit in pixels, for example 2 on a very dense display.
        void setUiScale(double scale);
        [[nodiscard]] double getUiScale() const;

        void Update(Microsoft::Xna::Framework::GameTime& gameTime) override;
        void Draw(const Microsoft::Xna::Framework::GameTime& gameTime) override;

    protected:
        void UnloadContent() override;
        void Dispose(bool disposing) override;

    private:
        struct Implementation;
        std::unique_ptr<Implementation> implementation_;
    };
}
