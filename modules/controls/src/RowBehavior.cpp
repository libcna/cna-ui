// SPDX-License-Identifier: MIT
#include "CNAUI/detail/RowBehavior.hpp"

namespace cnaui::detail
{
    using scene::control::CellBase;
    using scene::input::KeyCode;
    using scene::input::KeyEvent;
    using scene::input::MouseButton;
    using scene::input::MouseEvent;

    RowBehavior::RowBehavior(scene::control::Control& control, scene::control::skin::VirtualFlow& flow, std::unique_ptr<RowOperations> rows)
        : control_(control), flow_(flow), rows_(std::move(rows))
    {
        subscriptions_.emplace_back(flow.addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) { pressed(event); }));
        subscriptions_.emplace_back(control.addEventHandler(KeyEvent::KEY_PRESSED, [this](KeyEvent& event) {
            if (control_.isFocused() && keyPressed(event))
                event.consume();
        }));
    }

    void RowBehavior::pressed(MouseEvent& event)
    {
        const CellBase* cell = nullptr; // the outermost one: a row, not a cell in it
        for (auto* node = dynamic_cast<scene::Node*>(event.getTarget()); node != nullptr && node != &flow_; node = node->getParent())
            if (const auto* found = dynamic_cast<const CellBase*>(node))
                cell = found;
        if (cell != nullptr && cell->isEditing())
            return;
        if (control_.isFocusTraversable())
            control_.requestFocus();
        const int index = cell != nullptr ? cell->getIndex() : -1;
        if (index < 0 || index >= rows_->count())
            return;
        const auto& m = event.modifiers();
        if (event.getButton() == MouseButton::SECONDARY)
        {
            if (!rows_->isSelected(index)) // a context menu is for the selection
                rows_->clearAndSelect(index);
            return;
        }
        if (event.getButton() != MouseButton::PRIMARY)
            return;
        const bool toggle = m.control || m.meta;
        if (m.shift && rows_->multiple())
            move(index, true, false);
        else if (toggle)
        {
            if (rows_->isSelected(index))
            {
                rows_->deselect(index);
                rows_->focus(index);
            }
            else if (rows_->multiple())
                rows_->select(index);
            else
                rows_->clearAndSelect(index);
            anchor_ = index;
        }
        else
        {
            const bool again = rows_->isSelected(index);
            rows_->clearAndSelect(index);
            anchor_ = index;
            if (event.getClickCount() == 2 || (again && event.getClickCount() == 1))
                (void)rows_->edit(index);
        }
        flow_.scrollTo(index);
    }

    void RowBehavior::move(int index, bool range, bool focusOnly)
    {
        if (index < 0 || index >= rows_->count())
            return;
        if (range && rows_->multiple())
        {
            if (anchor_ < 0 || anchor_ >= rows_->count())
                anchor_ = std::max(0, rows_->focused());
            std::vector<int> indices;
            for (int i = anchor_; i != index; i += anchor_ < index ? 1 : -1)
                indices.push_back(i);
            indices.push_back(index);
            rows_->selectOnly(indices);
        }
        else if (focusOnly && rows_->multiple())
            rows_->focus(index);
        else
        {
            rows_->clearAndSelect(index);
            anchor_ = index;
        }
        flow_.scrollTo(index);
    }

    void RowBehavior::page(bool down, bool range, bool focusOnly)
    {
        const int focused = rows_->focused(), edge = down ? flow_.getLastFullyVisibleIndex() : flow_.getFirstFullyVisibleIndex();
        if (edge < 0)
            return;
        int target = edge;
        if (down ? focused >= edge : focused <= edge) // already there: show the next page
        {
            const int step = std::max(1, flow_.getLastFullyVisibleIndex() - flow_.getFirstFullyVisibleIndex());
            target = std::clamp(focused + (down ? step : -step), 0, rows_->count() - 1);
        }
        move(target, range, focusOnly);
    }

    bool RowBehavior::keyPressed(KeyEvent& event)
    {
        const auto& m = event.modifiers();
        const bool range = m.shift, only = m.control || m.meta;
        const int count = rows_->count(), focused = rows_->focused();
        if (count == 0 || m.alt)
            return false;
        const KeyCode code = event.getCode();
        if (code == (vertical_ ? KeyCode::UP : KeyCode::LEFT))
            move(focused < 0 ? count - 1 : focused - 1, range, only);
        else if (code == (vertical_ ? KeyCode::DOWN : KeyCode::RIGHT))
            move(focused + 1, range, only);
        else
            switch (code)
            {
            case KeyCode::HOME: move(0, range, only); break;
            case KeyCode::END: move(count - 1, range, only); break;
            case KeyCode::PAGE_UP: page(false, range, only); break;
            case KeyCode::PAGE_DOWN: page(true, range, only); break;
            case KeyCode::SPACE:
                if (focused < 0)
                    return false;
                if (only && rows_->isSelected(focused))
                    rows_->deselect(focused);
                else
                    rows_->select(focused);
                anchor_ = focused;
                break;
            case KeyCode::A:
                if (!only || !rows_->multiple())
                    return false;
                rows_->selectAll();
                break;
            case KeyCode::F2:
            case KeyCode::ENTER: return focused >= 0 && rows_->edit(focused);
            default: return false;
            }
        return true;
    }
}
