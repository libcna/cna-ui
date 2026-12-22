// SPDX-License-Identifier: MIT
#include "CnaPlatform.hpp"

#include <algorithm>

#include "Microsoft/Xna/Framework/Input/Mouse.hpp"
#include "Microsoft/Xna/Framework/Input/MouseCursor.hpp"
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

    void CnaPlatform::setCursor(Cursor cursor)
    {
        if (cursor == Cursor::DEFAULT && !changedCursor_)
            return; // leave the game's own pointer alone
        changedCursor_ = cursor != Cursor::DEFAULT;
        const auto shape = [&]() -> MouseCursor& {
            switch (cursor)
            {
            case Cursor::CROSSHAIR: return MouseCursor::getCrosshairProperty();
            case Cursor::TEXT: return MouseCursor::getIBeamProperty();
            case Cursor::WAIT: return MouseCursor::getWaitProperty();
            case Cursor::SW_RESIZE:
            case Cursor::NE_RESIZE: return MouseCursor::getSizeNESWProperty();
            case Cursor::SE_RESIZE:
            case Cursor::NW_RESIZE: return MouseCursor::getSizeNWSEProperty();
            case Cursor::N_RESIZE:
            case Cursor::S_RESIZE:
            case Cursor::V_RESIZE: return MouseCursor::getSizeNSProperty();
            case Cursor::W_RESIZE:
            case Cursor::E_RESIZE:
            case Cursor::H_RESIZE: return MouseCursor::getSizeWEProperty();
            case Cursor::HAND:
            case Cursor::OPEN_HAND:
            case Cursor::CLOSED_HAND: return MouseCursor::getHandProperty();
            case Cursor::DISAPPEAR: return MouseCursor::getNoProperty();
            case Cursor::MOVE: return MouseCursor::getSizeAllProperty();
            default: return MouseCursor::getArrowProperty();
            }
        };
        Mouse::SetCursor(shape());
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
