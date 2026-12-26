// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <functional>

#include "CNAUI/detail/render/DrawList.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"

namespace cnaui::cna
{
    /// The picture of a CnaView, as the renderer sees it. The renderer owns the render target, so that nothing of the
    /// device outlives it.
    class CnaPicture final : public detail::DevicePicture
    {
    public:
        int width = 0, height = 0; ///< in pixels
        int samples = 4;
        std::uint64_t revision = 1; ///< another number whenever the picture has to be drawn again
        std::function<void(Microsoft::Xna::Framework::Graphics::GraphicsDevice&, int, int)> onRender;
        std::function<void()> onRelease;

        void draw(Microsoft::Xna::Framework::Graphics::GraphicsDevice& device)
        {
            if (onRender)
                onRender(device, width, height);
            else
                device.Clear(Microsoft::Xna::Framework::Color::Transparent);
        }
        void release()
        {
            if (onRelease)
                onRelease();
        }
    };
}
