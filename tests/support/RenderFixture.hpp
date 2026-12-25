// SPDX-License-Identifier: MIT
#pragma once

#include <gtest/gtest.h>

#include <functional>
#include <memory>
#include <vector>

#include "CNAUI/detail/render/Painter.hpp"
#include "CnaRenderer.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsAdapter.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTarget2D.hpp"

namespace cnaui::test
{
    /// Pixels read back from the device.
    struct Picture
    {
        int width = 0, height = 0;
        std::vector<Microsoft::Xna::Framework::Color> pixels;
        [[nodiscard]] const Microsoft::Xna::Framework::Color& at(int x, int y) const { return pixels[static_cast<std::size_t>(y * width + x)]; }
        [[nodiscard]] int red(int x, int y) const { return at(x, y).getRProperty(); }
        [[nodiscard]] int green(int x, int y) const { return at(x, y).getGProperty(); }
        [[nodiscard]] int blue(int x, int y) const { return at(x, y).getBProperty(); }
        /// Writes a binary PPM for a look with the eyes.
        void save(const std::string& path) const;
    };

    /// A real CNA device that draws into an offscreen target.
    class RenderTest : public ::testing::Test
    {
    protected:
        /// @param reach a device of the profile Reach instead of HiDef, which refuses more render states
        static Microsoft::Xna::Framework::Graphics::GraphicsDevice& device(bool reach = false);
        static cna::CnaRenderer& renderer(bool reach = false);
        /// @param depth a target with a depth buffer
        static Picture render(const detail::DrawList& list, int width, int height,
                              const Microsoft::Xna::Framework::Color& background = Microsoft::Xna::Framework::Color::Black, bool reach = false, bool depth = false);
        /// @param lit shapes in space lit by the renderer where it can (decision 19), as a game's frame is
        static Picture paint(int width, int height, const std::function<void(detail::Painter&)>& painter, double scale = 1.0, bool reach = false, bool depth = false,
                             bool lit = false);
    };
}
