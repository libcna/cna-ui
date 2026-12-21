// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/SelectionMode.hpp"
#include "CNAUI/scene/control/skin/VirtualFlow.hpp"

namespace cnaui::detail
{
    /// What the keyboard and the mouse need to know about a control with rows.
    class RowOperations
    {
    public:
        virtual ~RowOperations() = default;
        [[nodiscard]] virtual int count() const = 0;
        [[nodiscard]] virtual bool multiple() const = 0;
        [[nodiscard]] virtual bool isSelected(int index) const = 0;
        [[nodiscard]] virtual int focused() const = 0;
        virtual void focus(int index) = 0;
        virtual void clearAndSelect(int index) = 0;
        virtual void select(int index) = 0;
        virtual void deselect(int index) = 0;
        /// Selects only these, the last one last.
        virtual void selectOnly(const std::vector<int>& indices) = 0;
        virtual void selectAll() = 0;
        virtual bool edit(int index) = 0;
    };

    /// Selection by mouse and keyboard in lists, tables and trees.
    class RowBehavior
    {
    public:
        RowBehavior(scene::control::Control& control, scene::control::skin::VirtualFlow& flow, std::unique_ptr<RowOperations> rows);
        void setVertical(bool vertical) { vertical_ = vertical; }
        /// Handles the key and returns whether it meant something.
        bool keyPressed(scene::input::KeyEvent& event);
        /// Selects or focuses a row in the way the keyboard does.
        void moveTo(int index, bool range = false, bool focusOnly = false) { move(index, range, focusOnly); }

    private:
        void pressed(scene::input::MouseEvent& event);
        void move(int index, bool range, bool focusOnly);
        void page(bool down, bool range, bool focusOnly);
        scene::control::Control& control_;
        scene::control::skin::VirtualFlow& flow_;
        std::unique_ptr<RowOperations> rows_;
        int anchor_ = -1;
        bool vertical_ = true;
        std::vector<util::ScopedSubscription> subscriptions_;
    };

    /// RowOperations for a selection model and a focus model.
    template <typename Selection, typename Focus>
    class ModelRows : public RowOperations
    {
    public:
        void focus(int index) override
        {
            if (auto* model = focusModel())
                model->focus(index);
        }
        [[nodiscard]] int focused() const override
        {
            auto* model = focusModel();
            return model ? model->getFocusedIndex() : -1;
        }
        [[nodiscard]] bool multiple() const override { return selection() && selection()->getSelectionMode() == scene::control::SelectionMode::MULTIPLE; }
        [[nodiscard]] bool isSelected(int index) const override { return selection() && selection()->isSelected(index); }
        void clearAndSelect(int index) override
        {
            if (selection())
                selection()->clearAndSelect(index);
        }
        void select(int index) override
        {
            if (selection())
                selection()->select(index);
        }
        void deselect(int index) override
        {
            if (selection())
                selection()->clearSelection(index);
        }
        void selectOnly(const std::vector<int>& indices) override
        {
            if (!selection())
                return;
            for (const int old : std::vector<int>(selection()->getSelectedIndices().asVector()))
                if (std::ranges::find(indices, old) == indices.end())
                    selection()->clearSelection(old);
            selection()->selectIndices(indices);
        }
        void selectAll() override
        {
            if (selection())
                selection()->selectAll();
        }

    protected:
        [[nodiscard]] virtual Selection* selection() const = 0;
        [[nodiscard]] virtual Focus* focusModel() const = 0;
    };
}
