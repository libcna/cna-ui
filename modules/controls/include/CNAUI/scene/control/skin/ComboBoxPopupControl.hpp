// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>
#include <stdexcept>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/ComboBoxBase.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/stage/Popup.hpp"

namespace cnaui::scene::control::skin
{
    /// Skin of controls like ComboBox: the value or an editor, an arrow, and a popup below.
    template <typename T>
    class ComboBoxPopupControl : public SkinBase<ComboBoxBase<T>>
    {
    public:
        explicit ComboBoxPopupControl(ComboBoxBase<T>& control) : SkinBase<ComboBoxBase<T>>(control), arrow_(std::make_shared<layout::StackPane>())
        {
            auto arrow = std::make_shared<layout::Region>();
            arrow->getStyleClass().setAll("arrow");
            arrow->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
            arrow_->getStyleClass().setAll("arrow-button");
            arrow_->getChildren().add(arrow);
            this->registerChangeListener(control.showingProperty(), [this] { getSkinnable().isShowing() ? open() : close(); });
            this->registerChangeListener(control.editableProperty(), [this] { updateDisplayArea(); });
            this->keep(control.addEventHandler(input::MouseEvent::MOUSE_PRESSED, [this](input::MouseEvent& event) {
                auto& c = getSkinnable();
                if (event.getButton() != input::MouseButton::PRIMARY)
                    return;
                const bool onArrow = arrow_->getBoundsInParent().contains(geometry::Point2D(event.getX(), event.getY()));
                if (c.isEditable() && !onArrow)
                    return;
                if (c.isEditable())
                    editor()->requestFocus();
                else if (c.isFocusTraversable())
                    c.requestFocus();
                c.isShowing() ? c.hide() : c.show();
            }));
            this->keep(control.addEventFilter(input::KeyEvent::KEY_PRESSED, [this](input::KeyEvent& event) {
                using input::KeyCode;
                auto& c = getSkinnable();
                const auto code = event.getCode();
                if (c.isShowing() && popupKeyPressed(event))
                    return event.consume();
                if (code == KeyCode::F4 || (event.isAltDown() && (code == KeyCode::DOWN || code == KeyCode::UP)))
                    c.isShowing() ? c.hide() : c.show();
                else if (c.isShowing() && code == KeyCode::ESCAPE)
                    c.hide();
                else if (code == KeyCode::ENTER && (c.isShowing() || c.isEditable()))
                {
                    c.isEditable() ? commitEditor() : void();
                    c.hide();
                }
                else if (!keyPressed(event))
                    return;
                event.consume();
            }));
        }
        ~ComboBoxPopupControl() override
        {
            state_ = {};
            if (popup_)
                popup_->hide();
        }
        using SkinBase<ComboBoxBase<T>>::getSkinnable;
        /// The editor of an editable control, else nothing.
        [[nodiscard]] std::shared_ptr<TextField> getEditor() const { return getSkinnable().isEditable() ? editor() : nullptr; }
        void show() { getSkinnable().show(); }
        void hide() { getSkinnable().hide(); }
        /// What the popup shows.
        [[nodiscard]] virtual std::shared_ptr<layout::Region> getPopupContent() = 0;
        /// What the control shows while it is not editable.
        [[nodiscard]] virtual NodePtr getDisplayNode() const = 0;

        // As measured in JavaFX 21 a combo box is at least 50 wide, whatever its font and whatever it shows.
        [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
        {
            const double display = shown()->prefWidth(-1);
            return std::max(50.0, left + (roundsDisplay() ? std::ceil(display) : display) + arrowWidth() + right);
        }
        [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + std::ceil(std::max(shown()->prefHeight(-1), arrow_->prefHeight(-1))) + bottom; }
        [[nodiscard]] double computeMinWidth(double, double, double, double, double) const override { return 50; }
        [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
        [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return this->control().prefWidth(-1); }
        [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
        [[nodiscard]] double computeBaselineOffset(double top, double, double, double) const override { return top + shown()->getBaselineOffset(); }
        void layoutChildren(double x, double y, double w, double h) override
        {
            const double aw = arrowWidth();
            shown()->resizeRelocate(x, y, std::max(0.0, w - aw), h);
            arrow_->resizeRelocate(x + w - aw, y, aw, h);
        }

    protected:
        /// The editor of an editable control.
        [[nodiscard]] virtual std::shared_ptr<TextField> editor() const = 0;
        /// Takes the text of the editor over as the value. Text that means nothing is replaced.
        virtual void commitEditor() = 0;
        /// Keys for the open popup; they come before all others.
        virtual bool popupKeyPressed(input::KeyEvent&) { return false; }
        /// Keys that the control handles itself.
        virtual bool keyPressed(input::KeyEvent&) { return false; }
        /// Called before the popup is shown, and when it has its styles, to give the content its size.
        virtual void preparePopup(bool styled) { (void)styled; }
        /// To be called by the constructor of the final class.
        void updateDisplayArea()
        {
            editorWatch_ = {};
            std::vector<NodePtr> children{shown(), arrow_};
            children.insert(children.end(), helpers_.begin(), helpers_.end());
            this->getChildren().setAll(std::move(children));
            if (getSkinnable().isEditable())
                editorWatch_ = editor()->focusedProperty().subscribe([this, raw = editor().get()] {
                    // As in JavaFX 21 (tools/javafx-probes/ComboCloseCommitLab), a window that hides takes the focus
                    // away without reading the typed text.
                    const auto* scene = getSkinnable().getScene();
                    const bool shows = scene != nullptr && scene->getWindow() != nullptr && scene->getWindow()->isShowing();
                    if (!raw->isFocused() && getSkinnable().isEditable() && shows)
                        commitEditor();
                });
            this->control().requestLayout();
        }
        [[nodiscard]] stage::PopupWindow* popup() const { return popup_.get(); }
        /// Invisible children, for example for measuring.
        std::vector<NodePtr> helpers_;

        /// The width that the button with the arrow takes: as measured in JavaFX 21 (DatePickerLab, ComboWidthLab), its
        /// padding in whole pixels and the arrow rounded up, 27 for a padding of 8.7 and an arrow of 8.6.
        [[nodiscard]] double arrowWidth() const
        {
            double inner = 0;
            for (const auto& child : arrow_->getChildrenUnmodifiable())
                if (child->isManaged())
                    inner = std::max(inner, arrow_->snapSize(child->prefWidth(-1)));
            return arrow_->snappedLeftInset() + inner + arrow_->snappedRightInset();
        }
        /// Whether the preferred width counts the value or the editor in whole pixels; a date picker does not.
        [[nodiscard]] virtual bool roundsDisplay() const { return true; }
        [[nodiscard]] double arrowButtonExactWidth() const { return arrow_->prefWidth(-1); }
        /// The button with the arrow, whose only child is the arrow.
        [[nodiscard]] layout::StackPane& arrowButton() const { return *arrow_; }
        [[nodiscard]] double arrowButtonHeight() const { return std::ceil(arrow_->prefHeight(-1)); }

    private:
        class ContentPopup final : public stage::PopupWindow
        {
        public:
            explicit ContentPopup(const std::shared_ptr<Parent>& content)
            {
                setSceneInternal(std::make_shared<Scene>(content, -1, -1, paint::Paint()));
                setAutoHide(true);
            }
        };
        [[nodiscard]] NodePtr shown() const { return getSkinnable().isEditable() ? NodePtr(editor()) : getDisplayNode(); }
        void open()
        {
            auto& c = getSkinnable();
            if (c.getScene() == nullptr || c.getScene()->getWindow() == nullptr)
                return c.hide();
            if (!popup_)
            {
                popup_ = std::make_shared<ContentPopup>(getPopupContent());
                state_ = popup_->showingProperty().subscribe([this] {
                    if (!popup_->isShowing())
                        getSkinnable().hide();
                });
            }
            preparePopup(false);
            place();
            preparePopup(true); // now there are styles, so that cells can be measured
            popup_->sizeToScene();
            place();
        }
        void place()
        {
            auto& c = getSkinnable();
            const auto box = c.localToScreen(c.getLayoutBounds());
            const auto x = [&] { return cnaui::detail::isRightToLeft(c) ? box.getMaxX() - popup_->getWidth() : box.getMinX(); };
            popup_->show(c, box.getMinX(), box.getMaxY());
            if (x() != box.getMinX())
                popup_->show(c, x(), box.getMaxY());
            if (popup_->getY() < box.getMaxY() - 0.5) // no room below
                popup_->show(c, x(), box.getMinY() - popup_->getHeight());
        }
        void close()
        {
            if (popup_)
                popup_->hide();
        }
        std::shared_ptr<layout::StackPane> arrow_;
        std::shared_ptr<ContentPopup> popup_;
        util::ScopedSubscription state_, editorWatch_;
    };
}
