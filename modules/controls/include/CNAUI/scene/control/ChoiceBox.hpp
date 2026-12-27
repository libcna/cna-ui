// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/detail/DefaultConverter.hpp"
#include "CNAUI/detail/ListModels.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/geometry/Enums.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/RadioMenuItem.hpp"
#include "CNAUI/scene/control/SingleSelectionModel.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"

namespace cnaui::scene::control
{
    namespace skin
    {
        template <typename T>
        class ChoiceBoxSkin;
    }

    /// Lets the user choose one of a few items from a menu.
    template <typename T>
    class ChoiceBox : public Control
    {
    public:
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        ChoiceBox() : ChoiceBox(std::make_shared<collections::ObservableList<T>>()) {}
        explicit ChoiceBox(ItemsPtr items)
            : items_(this, "items", nullptr, [this] { itemsReplaced(); }), selectionModel_(this, "selectionModel", nullptr, [this] { watchSelection(); }), value_(this, "value", T(), [this] { valueChanged(); }),
              converter_(this, "converter", detail::defaultConverter<T>()),
              showing_(this, "showing", false, [this] { this->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("showing"), isShowing()); })
        {
            this->getStyleClass().setAll("choice-box");
            this->setAccessibleRole(AccessibleRole::COMBO_BOX);
            css::setInitial(this->focusTraversableProperty(), true);
            setSelectionModel(std::make_shared<Selection>(*this));
            setItems(std::move(items));
        }
        [[nodiscard]] beans::property::Property<ItemsPtr>& itemsProperty() { return items_; }
        /// The items; an empty list while a binding gives the items null, for which JavaFX gives null and shows no items
        /// (tools/javafx-probes/NullItemsLab).
        [[nodiscard]] collections::ObservableList<T>& getItems() const { return items_.get() ? *items_.get() : *noItems_; }
        void setItems(ItemsPtr items) { items_.set(items ? std::move(items) : std::make_shared<collections::ObservableList<T>>()); }
        CNAUI_PROPERTY(std::shared_ptr<SingleSelectionModel<T>>, SelectionModel, selectionModel)
        CNAUI_PROPERTY(T, Value, value)
        CNAUI_PROPERTY(std::shared_ptr<util::StringConverter<T>>, Converter, converter)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Showing, showing)
        void show()
        {
            if (!this->isDisabled())
                setShowing(true);
        }
        void hide() { setShowing(false); }
        static constexpr event::EventType<event::Event> ON_SHOWING{event::Event::ANY, "CHOICE_BOX_ON_SHOWING"};
        static constexpr event::EventType<event::Event> ON_SHOWN{event::Event::ANY, "CHOICE_BOX_ON_SHOWN"};
        static constexpr event::EventType<event::Event> ON_HIDING{event::Event::ANY, "CHOICE_BOX_ON_HIDING"};
        static constexpr event::EventType<event::Event> ON_HIDDEN{event::Event::ANY, "CHOICE_BOX_ON_HIDDEN"};
        CNAUI_ON_EVENT(Action, event::ActionEvent, ACTION)
#define CNAUI_CHOICE_EVENT(Name, TYPE)                                                                                                                          \
    [[nodiscard]] beans::property::Property<event::EventHandler<event::Event>>& on##Name##Property() { return this->eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<event::Event> getOn##Name() const { return this->getEventHandler(TYPE); }                                               \
    void setOn##Name(event::EventHandler<event::Event> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_CHOICE_EVENT(Showing, ON_SHOWING)
        CNAUI_CHOICE_EVENT(Shown, ON_SHOWN)
        CNAUI_CHOICE_EVENT(Hiding, ON_HIDING)
        CNAUI_CHOICE_EVENT(Hidden, ON_HIDDEN)
#undef CNAUI_CHOICE_EVENT
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ChoiceBox"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override { return std::make_shared<skin::ChoiceBoxSkin<T>>(*this); }

    private:
        class Selection final : public SingleSelectionModel<T>
        {
        public:
            explicit Selection(const ChoiceBox& box) : box_(box) {}

        protected:
            [[nodiscard]] T getModelItem(int index) const override { return box_.getItems().get(index); }
            [[nodiscard]] int getItemCount() const override { return box_.getItems().size(); }

        private:
            const ChoiceBox& box_;
        };
        void setShowing(bool showing)
        {
            if (isShowing() == showing)
                return;
            this->fireEvent(event::Event(showing ? ON_SHOWING : ON_HIDING));
            showing_.store(showing);
            this->fireEvent(event::Event(showing ? ON_SHOWN : ON_HIDDEN));
        }
        void watchSelection()
        {
            selection_ = {};
            if (const auto& model = getSelectionModel())
                selection_ = model->selectedItemProperty().subscribe([this, raw = model.get()] { setValue(raw->getSelectedItem()); });
        }
        void valueChanged()
        {
            if (const auto model = getSelectionModel(); model && !detail::valuesEqual(model->getSelectedItem(), getValue()))
                detail::valuesEqual(getValue(), T()) ? model->clearSelection() : model->selectItem(getValue());
            this->fireEvent(event::ActionEvent());
        }
        void itemsReplaced()
        {
            changes_ = getItems().addListener([this](typename collections::ObservableList<T>::Change& change) {
                // The value stays, whether it still belongs to the items or not, but for the last item going when it is the
                // value (JavaFX 21, tools/javafx-probes/ComboItemsLab: clear() or removing the last item c ends the value c).
                bool valueGone = false;
                while (change.next())
                    if (change.wasRemoved())
                        for (const auto& removed : change.getRemoved())
                            valueGone = valueGone || detail::valuesEqual(removed, getValue());
                if (valueGone && getItems().isEmpty())
                    return setValue(T());
                if (const auto model = getSelectionModel(); model && !detail::valuesEqual(getValue(), T()))
                    model->selectItem(T(getValue()));
            });
            // Another list ends a selected value and selects one that was not selected if it is in it (ComboEditorLab).
            if (const auto model = getSelectionModel(); model && model->getSelectedIndex() >= 0)
                model->clearSelection();
            else if (model && !detail::valuesEqual(getValue(), T()))
                model->selectItem(T(getValue()));
        }
        css::OwnedProperty<ItemsPtr> items_;
        std::shared_ptr<collections::ObservableList<T>> noItems_ = std::make_shared<collections::ObservableList<T>>(); ///< what getItems() gives for null items
        css::OwnedProperty<std::shared_ptr<SingleSelectionModel<T>>> selectionModel_;
        css::OwnedProperty<T> value_;
        css::OwnedProperty<std::shared_ptr<util::StringConverter<T>>> converter_;
        css::StoredProperty<bool> showing_;
        util::ScopedSubscription selection_, changes_;
    };

    namespace skin
    {
        template <typename T>
        class ChoiceBoxSkin : public SkinBase<ChoiceBox<T>>
        {
        public:
            explicit ChoiceBoxSkin(ChoiceBox<T>& box)
                : SkinBase<ChoiceBox<T>>(box), label_(std::make_shared<Label>()), arrow_(std::make_shared<layout::StackPane>()), menu_(std::make_shared<ContextMenu>()),
                  measured_(std::make_shared<ContextMenu>())
            {
                auto arrow = std::make_shared<layout::Region>();
                arrow->getStyleClass().setAll("arrow");
                arrow->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
                arrow_->getStyleClass().setAll("open-button");
                arrow_->getChildren().add(arrow);
                label_->setMouseTransparent(true);
                this->getChildren().setAll(label_, arrow_);
                this->registerChangeListener(box.valueProperty(), [this] { update(); });
                this->registerChangeListener(box.converterProperty(), [this] {
                    update();
                    measurePopup();
                });
                this->registerChangeListener(box.itemsProperty(), [this] { watchItems(); });
                this->registerChangeListener(box.showingProperty(), [this] { getSkinnable().isShowing() ? open() : menu_->hide(); });
                this->keep(menu_->showingProperty().subscribe([this] {
                    if (!menu_->isShowing())
                        getSkinnable().hide();
                }));
                this->keep(box.addEventHandler(input::MouseEvent::MOUSE_PRESSED, [&box](input::MouseEvent& event) {
                    if (event.getButton() != input::MouseButton::PRIMARY)
                        return;
                    box.requestFocus();
                    box.isShowing() ? box.hide() : box.show();
                }));
                this->keep(box.addEventHandler(input::KeyEvent::KEY_PRESSED, [&box](input::KeyEvent& event) {
                    using input::KeyCode;
                    // Only the space bar opens the list, as in JavaFX; the arrow keys go on to the next control.
                    if (event.getCode() == KeyCode::SPACE)
                    {
                        box.show();
                        event.consume();
                    }
                }));
                update();
                watchItems();
            }
            ~ChoiceBoxSkin() override { menu_->hide(); }
            using SkinBase<ChoiceBox<T>>::getSkinnable;
            /// As measured in JavaFX 21 (tools/javafx-probes/ChoiceWidthLab.java): as wide as the text of the value and the
            /// button, or as the menu of the items, whichever is wider. The menu is measured with the default font and
            /// style, not with those of the scene; without items the box wants 50, whatever its font.
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                if (getSkinnable().getItems().isEmpty())
                    return 50;
                return std::max(left + label_->prefWidth(-1) + arrow_->prefWidth(-1) + right, popupWidth_);
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + std::ceil(std::max(label_->prefHeight(-1), arrow_->prefHeight(-1))) + bottom; }
            /// The text of the value cut to its dots, and the button.
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + label_->minWidth(-1) + arrow_->prefWidth(-1) + right; }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return this->control().prefWidth(-1); }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
            [[nodiscard]] double computeBaselineOffset(double top, double, double, double) const override { return top + label_->getBaselineOffset(); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double aw = arrow_->prefWidth(-1);
                label_->resizeRelocate(x, y, std::max(0.0, w - aw), h);
                arrow_->resizeRelocate(x + w - aw, y, aw, h);
            }

        private:
            [[nodiscard]] std::string text(const T& item) const { return getSkinnable().getConverter() ? getSkinnable().getConverter()->toString(item) : detail::itemText(item); }
            [[nodiscard]] bool nothing() const { return detail::valuesEqual(getSkinnable().getValue(), T()) && getSkinnable().getSelectionModel()->getSelectedIndex() < 0; }
            void update()
            {
                label_->setText(nothing() ? std::string() : text(getSkinnable().getValue()));
                this->control().requestLayout();
            }
            void watchItems()
            {
                items_ = getSkinnable().getItems().subscribe([this] { measurePopup(); });
                measurePopup();
            }
            /// The width of the menu of the items, with the style that a menu has before it is shown.
            void measurePopup()
            {
                std::vector<MenuItemPtr> items;
                for (const auto& item : getSkinnable().getItems())
                {
                    auto row = std::make_shared<RadioMenuItem>(text(item));
                    row->setMnemonicParsing(false);
                    items.push_back(std::move(row));
                }
                measured_->getItems().setAll(std::move(items));
                popupWidth_ = 0;
                if (auto* root = measured_->getScene() != nullptr ? measured_->getScene()->getRoot().get() : nullptr)
                {
                    root->applyCss();
                    popupWidth_ = root->prefWidth(-1);
                }
                this->control().requestLayout();
            }
            void open()
            {
                auto& box = getSkinnable();
                if (box.getScene() == nullptr || box.getScene()->getWindow() == nullptr || box.getItems().isEmpty())
                    return box.hide();
                std::vector<MenuItemPtr> items;
                auto group = std::make_shared<ToggleGroup>();
                for (int i = 0; i < box.getItems().size(); ++i)
                {
                    auto item = std::make_shared<RadioMenuItem>(text(box.getItems().get(i)));
                    item->setMnemonicParsing(false);
                    item->setToggleGroup(group);
                    item->setSelected(box.getSelectionModel()->isSelected(i));
                    item->setOnAction([&box, i] { box.getSelectionModel()->select(i); });
                    items.push_back(std::move(item));
                }
                menu_->getItems().setAll(std::move(items));
                menu_->show(box, geometry::Side::BOTTOM, 0, 0);
                // The keyboard starts at the item that is chosen.
                if (const int chosen = box.getSelectionModel()->getSelectedIndex(); chosen >= 0)
                    menu_->selectItemAt(chosen);
            }
            std::shared_ptr<Label> label_;
            std::shared_ptr<layout::StackPane> arrow_;
            std::shared_ptr<ContextMenu> menu_, measured_; ///< the menu that is shown, the one that is measured
            util::ScopedSubscription items_;
            double popupWidth_ = 0;
        };
    }
}
