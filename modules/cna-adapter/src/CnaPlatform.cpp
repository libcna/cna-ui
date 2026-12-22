// SPDX-License-Identifier: MIT
#include "NativeWindows.hpp"
#include "CnaPlatform.hpp"

#include <algorithm>

#include "CNAUI/scene/ImageCursor.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"
#include "Microsoft/Xna/Framework/Input/Mouse.hpp"
#include "Microsoft/Xna/Framework/Input/TextInputEXT.hpp"
#include "Microsoft/Xna/Framework/Rectangle.hpp"

namespace cnaui::cna
{
    using namespace Microsoft::Xna::Framework::Input;
    using scene::Cursor;

    CnaPlatform::~CnaPlatform()
    {
        if (startedTextInput_)
            TextInputEXT::StopTextInput();
    }

    std::vector<detail::HostPlatform::Monitor> CnaPlatform::monitorsOf(CNA::Platform::IPlatform& platform)
    {
        std::vector<Monitor> result;
        if (auto* displays = platform.GetDisplays())
            for (const auto& display : displays->GetDisplays())
                if (display.width > 0 && display.height > 0)
                {
                    const geometry::Bounds all(display.x, display.y, display.width, display.height);
                    std::optional<geometry::Bounds> visual;
                    if (const auto free = native::usableBounds(platform, display.id))
                        if (const auto part = all.intersected(geometry::Bounds((*free)[0], (*free)[1], (*free)[2], (*free)[3])); !part.isEmpty())
                            visual = part;
                    result.push_back({all, display.contentScale > 0 ? static_cast<double>(display.contentScale) : 1.0, visual});
                }
        return result;
    }

    std::vector<std::uint8_t> CnaPlatform::iconBytes(const std::vector<detail::Pixel>& pixels)
    {
        std::vector<std::uint8_t> bytes;
        bytes.reserve(pixels.size() * 4);
        for (const detail::Pixel pixel : pixels)
        {
            const std::uint32_t alpha = pixel >> 24;
            for (const int shift : {0, 8, 16})
                bytes.push_back(static_cast<std::uint8_t>(alpha == 0 ? 0 : std::min<std::uint32_t>(255, ((pixel >> shift) & 0xFF) * 255 / alpha)));
            bytes.push_back(static_cast<std::uint8_t>(alpha));
        }
        return bytes;
    }

    void CnaPlatform::setCursor(const Cursor& cursor)
    {
        if (cursor == nullptr && !changedCursor_)
            return; // leave the game's own pointer alone
        changedCursor_ = cursor != nullptr;
        auto made = std::make_unique<MouseCursor>();
        if (cursor.picture())
            if (const auto& image = cursor.picture()->image.getValue(); image && !image->isError() && device() != nullptr)
            {
                // Pointers have colors that are not multiplied with their opacity.
                const int width = static_cast<int>(image->getWidth()), height = static_cast<int>(image->getHeight());
                std::vector<std::uint8_t> bytes;
                for (int y = 0; y < height; ++y)
                    for (int x = 0; x < width; ++x)
                        for (const int shift : {16, 8, 0, 24})
                            bytes.push_back(static_cast<std::uint8_t>(image->getPixelReader()->getArgb(x, y) >> shift));
                Microsoft::Xna::Framework::Graphics::Texture2D texture(*device(), width, height);
                texture.SetData(bytes.data(), static_cast<int>(bytes.size()));
                *made = MouseCursor::FromTexture2D(texture, static_cast<int>(cursor.picture()->hotspotX.getValue()), static_cast<int>(cursor.picture()->hotspotY.getValue()));
            }
        const auto shape = [&]() -> MouseCursor& {
            switch (cursor.value())
            {
            case Cursor::Value::CROSSHAIR: return MouseCursor::getCrosshairProperty();
            case Cursor::Value::TEXT: return MouseCursor::getIBeamProperty();
            case Cursor::Value::WAIT: return MouseCursor::getWaitProperty();
            case Cursor::Value::SW_RESIZE:
            case Cursor::Value::NE_RESIZE: return MouseCursor::getSizeNESWProperty();
            case Cursor::Value::SE_RESIZE:
            case Cursor::Value::NW_RESIZE: return MouseCursor::getSizeNWSEProperty();
            case Cursor::Value::N_RESIZE:
            case Cursor::Value::S_RESIZE:
            case Cursor::Value::V_RESIZE: return MouseCursor::getSizeNSProperty();
            case Cursor::Value::W_RESIZE:
            case Cursor::Value::E_RESIZE:
            case Cursor::Value::H_RESIZE: return MouseCursor::getSizeWEProperty();
            case Cursor::Value::HAND:
            case Cursor::Value::OPEN_HAND:
            case Cursor::Value::CLOSED_HAND: return MouseCursor::getHandProperty();
            case Cursor::Value::DISAPPEAR: return MouseCursor::getNoProperty();
            case Cursor::Value::MOVE: return MouseCursor::getSizeAllProperty();
            case Cursor::Value::Custom: return *made;
            default: return MouseCursor::getArrowProperty();
            }
        };
        Mouse::SetCursor(shape());
        pictureCursor_ = std::move(made); // the pointer before it is not shown any more
    }

    void CnaPlatform::setTextInput(const std::optional<geometry::Bounds>& area)
    {
        if (!area)
        {
            if (startedTextInput_)
                TextInputEXT::StopTextInput();
            startedTextInput_ = false;
            return;
        }
        if (!TextInputEXT::IsTextInputActive())
        {
            TextInputEXT::StartTextInput();
            startedTextInput_ = true;
        }
        TextInputEXT::SetInputRectangle({static_cast<int>(x_ + area->getMinX() * scale_), static_cast<int>(y_ + area->getMinY() * scale_), std::max(1, static_cast<int>(area->getWidth() * scale_)),
                                         static_cast<int>(area->getHeight() * scale_)});
    }
}
