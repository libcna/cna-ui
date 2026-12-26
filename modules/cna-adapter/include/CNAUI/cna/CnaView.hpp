// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>

#include "CNAUI/scene/layout/Region.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"

namespace cnaui::cna
{
    class CnaPicture;

    /// A rectangle of the user interface that the application draws with CNA itself: the 3D view of an editor, a preview,
    /// a game inside a window. It is a Region like any other, with a size from its layout, mouse and key events, a cursor
    /// and children above the picture. It has no counterpart in JavaFX.
    ///
    ///     auto view = std::make_shared<cnaui::cna::CnaView>();
    ///     view->setOnRender([](GraphicsDevice& device, int width, int height) { device.Clear(Color::CornflowerBlue); ... });
    ///     view->requestRender();   // whenever the picture is to be another one
    ///
    /// The picture is drawn into a render target with a depth and a stencil buffer, in the primary window of a standalone
    /// application and in a UiComponent. It is kept: the function is called again after requestRender(), after a change of
    /// the size and when the device has lost the picture, not in every frame. Where the processor draws (further stages of
    /// a standalone application, popups beyond their window, effects, snapshots) an even grey area takes its place.
    class CnaView : public scene::layout::Region
    {
    public:
        /// Draws the picture: the target is bound, its content undefined, the viewport as large as the picture in pixels.
        /// The function may leave any state on the device. It must not change the scene graph; it may call requestRender().
        /// Use the device nowhere else: between frames CNA gives the graphics context back, and draw calls are lost.
        using Renderer = std::function<void(Microsoft::Xna::Framework::Graphics::GraphicsDevice& device, int width, int height)>;

        CnaView();
        ~CnaView() override;

        void setOnRender(Renderer renderer);
        /// Called when the device goes away while the view stays: buffers, textures and effects made for it are to be
        /// destroyed now. After that the function of setOnRender() may be called with another device.
        void setOnRelease(std::function<void()> release);
        /// The picture is out of date. Cheap: the rest of the user interface is not painted again.
        void requestRender();
        /// Samples a pixel, 4 at first; 0 for hard edges. The device may take fewer.
        void setSamples(int samples);
        [[nodiscard]] int getSamples() const;

        [[nodiscard]] std::string_view getTypeSelector() const override { return "CnaView"; }
        [[nodiscard]] bool blocksMouse() const override { return true; }
        /// @internal The picture, over the background and below the children.
        void paintUnder(detail::Painter& painter) const override;
        [[nodiscard]] bool paintsItself() const override { return true; }

    private:
        std::shared_ptr<CnaPicture> picture_;
    };
}
