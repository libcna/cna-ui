// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNA/Platform/IPlatform.hpp"
#include "CNAUI/detail/UiHost.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Input/MouseCursor.hpp"

namespace cnaui::cna
{
    /// The services of the mouse pointer and of text input, which a game and a standalone window
    /// have in common.
    class CnaPlatform : public detail::HostPlatform
    {
    public:
        ~CnaPlatform() override;
        void setCursor(const scene::Cursor& cursor) override;
        void setTextInput(const std::optional<geometry::Bounds>& area) override;

        /// The monitors that a platform of CNA tells, the primary one first.
        [[nodiscard]] static std::vector<Monitor> monitorsOf(CNA::Platform::IPlatform& platform);
        /// The bytes of an icon out of the pixels of a texture: colors not multiplied with their opacity.
        [[nodiscard]] static std::vector<std::uint8_t> iconBytes(const std::vector<detail::Pixel>& pixels);

    protected:
        /// Place of the user interface in the back buffer.
        double x_ = 0, y_ = 0, scale_ = 1;
        /// nullptr before there is one.
        [[nodiscard]] virtual Microsoft::Xna::Framework::Graphics::GraphicsDevice* device() = 0;

    private:
        bool startedTextInput_ = false;
        bool changedCursor_ = false;
        /// The pointer made from an image, which has to exist as long as it is shown.
        std::unique_ptr<Microsoft::Xna::Framework::Input::MouseCursor> pictureCursor_;
    };
}
