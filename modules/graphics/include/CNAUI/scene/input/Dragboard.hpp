// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/input/TransferMode.hpp"

namespace cnaui::scene::input
{
    /// The data of a drag-and-drop gesture. It is returned by startDragAndDrop() and lives until
    /// the gesture has ended.
    class Dragboard final : public Clipboard
    {
    public:
        explicit Dragboard(std::set<TransferMode> modes) : modes_(std::move(modes)) {}
        /// What the source of the gesture allows.
        [[nodiscard]] const std::set<TransferMode>& getTransferModes() const { return modes_; }

        /// A picture that follows the pointer. The offset is the place of the pointer in it.
        void setDragView(ImagePtr image, double offsetX, double offsetY)
        {
            view_ = std::move(image);
            offsetX_ = offsetX;
            offsetY_ = offsetY;
        }
        void setDragView(ImagePtr image) { view_ = std::move(image); }
        [[nodiscard]] const ImagePtr& getDragView() const { return view_; }
        void setDragViewOffsetX(double offset) { offsetX_ = offset; }
        [[nodiscard]] double getDragViewOffsetX() const { return offsetX_; }
        void setDragViewOffsetY(double offset) { offsetY_ = offset; }
        [[nodiscard]] double getDragViewOffsetY() const { return offsetY_; }

    private:
        std::set<TransferMode> modes_;
        ImagePtr view_;
        double offsetX_ = 0, offsetY_ = 0;
    };
}
