// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/DefaultConverter.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/SingleSelectionModel.hpp"
#include "CNAUI/scene/control/skin/ComboBoxPopupControl.hpp"

namespace cnaui::scene::control
{
    namespace skin
    {
        template <typename T>
        class ComboBoxListViewSkin;
    }

    /// Lets the user choose one of several items, or enter another one if it is editable.
    template <typename T>
    class ComboBox : public ComboBoxBase<T>
    {
    public:
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        using CellFactory = typename ListView<T>::CellFactory;
        ComboBox() : ComboBox(std::make_shared<collections::ObservableList<T>>()) {}
        explicit ComboBox(ItemsPtr items)
            : items_(this, "items", nullptr, [this] { itemsReplaced(); }), selectionModel_(this, "selectionModel", nullptr, [this] { watchSelection(); }),
              converter_(this, "converter", detail::defaultConverter<T>()), cellFactory_(this, "cellFactory", nullptr), buttonCell_(this, "buttonCell", nullptr), placeholder_(this, "placeholder", nullptr),
              visibleRowCount_(this, "visibleRowCount", 10)
        {
            this->getStyleClass().add("combo-box");
            this->setAccessibleRole(AccessibleRole::COMBO_BOX);
            setSelectionModel(std::make_shared<Selection>(*this));
            setItems(std::move(items));
            replacing_ = true;
            editable_ = this->editableProperty().subscribe([this] {
                if (this->isEditable())
                    showInEditor();
            });
        }
        [[nodiscard]] beans::property::Property<ItemsPtr>& itemsProperty() { return items_; }
        /// The items; an empty list while a binding gives the items null, for which JavaFX gives null and shows no items
        /// (tools/javafx-probes/NullItemsLab).
        [[nodiscard]] collections::ObservableList<T>& getItems() const { return items_.get() ? *items_.get() : *noItems_; }
        void setItems(ItemsPtr items) { items_.set(items ? std::move(items) : std::make_shared<collections::ObservableList<T>>()); }
        CNAUI_PROPERTY(std::shared_ptr<SingleSelectionModel<T>>, SelectionModel, selectionModel)
        CNAUI_PROPERTY(std::shared_ptr<util::StringConverter<T>>, Converter, converter)
        CNAUI_PROPERTY(CellFactory, CellFactory, cellFactory)
        /// Shows the value in the control; made like the cells of the list if it is not set.
        CNAUI_PROPERTY(std::shared_ptr<ListCell<T>>, ButtonCell, buttonCell)
        CNAUI_PROPERTY(NodePtr, Placeholder, placeholder)
        CNAUI_PROPERTY(int, VisibleRowCount, visibleRowCount)
        /// The text field of an editable combo box.
        [[nodiscard]] const std::shared_ptr<TextField>& getEditor() const { return editor_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<std::shared_ptr<TextField>>& editorProperty() { return editorProperty_; }
        /// Takes the text of the editor over as the value; throws std::invalid_argument if the converter cannot read it.
        void commitValue()
        {
            if (this->isEditable() && getConverter())
                this->setValue(getConverter()->fromString(getEditor()->getText()));
        }
        void cancelEdit()
        {
            if (getConverter())
                editor_->setText(getConverter()->toString(this->getValue()));
        }
        void requestFocus() override { this->isEditable() ? editor_->requestFocus() : ComboBoxBase<T>::requestFocus(); }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ComboBox"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override { return std::make_shared<skin::ComboBoxListViewSkin<T>>(*this); }
        void valueChanged() override
        {
            if (const auto model = getSelectionModel(); model && !detail::valuesEqual(model->getSelectedItem(), this->getValue()))
            {
                if (detail::valuesEqual(this->getValue(), T()) && indexOf(this->getValue()) < 0)
                    model->clearSelection();
                else
                    model->selectItem(this->getValue());
            }
            showInEditor();
        }

    private:
        class Selection final : public SingleSelectionModel<T>
        {
        public:
            explicit Selection(const ComboBox& box) : box_(box) {}

        protected:
            [[nodiscard]] T getModelItem(int index) const override { return box_.getItems().get(index); }
            [[nodiscard]] int getItemCount() const override { return box_.getItems().size(); }

        private:
            const ComboBox& box_;
        };
        [[nodiscard]] int indexOf(const T& item) const
        {
            for (int i = 0; i < getItems().size(); ++i)
                if (detail::valuesEqual(getItems().get(i), item))
                    return i;
            return -1;
        }
        /// The editor follows the value while the combo box is editable, as in JavaFX 21 (tools/javafx-probes/ComboEditorLab).
        void showInEditor()
        {
            if (this->isEditable() && getConverter())
                editor_->setText(getConverter()->toString(this->getValue()));
        }
        void watchSelection()
        {
            selection_ = {};
            if (const auto& model = getSelectionModel())
                selection_ = model->selectedItemProperty().subscribe([this, raw = model.get()] { this->setValue(raw->getSelectedItem()); });
        }
        void itemsReplaced()
        {
            size_ = getItems().size();
            changes_ = getItems().addListener([this](typename collections::ObservableList<T>::Change& change) { itemsChanged(detail::IndexShift::of(change, std::exchange(size_, getItems().size()))); });
            if (!replacing_)
                return keepValue();
            // Another list: a selected value stays if it is in it and goes if not; a value that was not selected is selected if it
            // is in it (JavaFX 21, tools/javafx-probes/ComboItemsLab, ComboEditorLab).
            const auto model = getSelectionModel();
            if (!model)
                return;
            if (model->getSelectedIndex() >= 0)
                indexOf(this->getValue()) >= 0 ? model->selectItem(this->getValue()) : model->clearSelection();
            else if (!detail::valuesEqual(this->getValue(), T()) && indexOf(this->getValue()) >= 0)
                model->selectItem(this->getValue());
        }
        /// After other items altogether: the value stays, as in JavaFX, and is selected again if it is among them.
        void keepValue()
        {
            const auto model = getSelectionModel();
            if (!model || model->getSelectedIndex() < 0)
                return;
            const T value = this->getValue();
            if (indexOf(value) >= 0)
                return model->selectItem(value);
            selection_ = {};
            model->clearSelection();
            watchSelection();
        }
        void itemsChanged(const detail::IndexShift& shift)
        {
            const auto model = getSelectionModel();
            if (!model)
                return;
            const int old = model->getSelectedIndex();
            if (old < 0)
            {
                // An item from outside of the list may have come into it.
                if (const T item = model->getSelectedItem(); !detail::valuesEqual(item, T()) && indexOf(item) >= 0)
                    model->selectItem(item);
                return;
            }
            if (shift.everything() && !getItems().isEmpty())
                return keepValue(); // as after setAll()
            const auto now = shift.everything() ? std::nullopt : shift(old);
            if (now)
                return model->select(*now);
            const int before = shift.everything() || getItems().isEmpty() ? -1 : shift.place(old) - 1;
            before >= 0 ? model->select(before) : model->clearSelection();
        }
        css::OwnedProperty<ItemsPtr> items_;
        std::shared_ptr<collections::ObservableList<T>> noItems_ = std::make_shared<collections::ObservableList<T>>(); ///< what getItems() gives for null items
        css::OwnedProperty<std::shared_ptr<SingleSelectionModel<T>>> selectionModel_;
        css::OwnedProperty<std::shared_ptr<util::StringConverter<T>>> converter_;
        css::OwnedProperty<CellFactory> cellFactory_;
        css::OwnedProperty<std::shared_ptr<ListCell<T>>> buttonCell_;
        css::OwnedProperty<NodePtr> placeholder_;
        css::OwnedProperty<int> visibleRowCount_;
        std::shared_ptr<TextField> editor_ = std::make_shared<TextField>();
        css::StoredProperty<std::shared_ptr<TextField>> editorProperty_{this, "editor", editor_};
        int size_ = 0;
        bool replacing_ = false; ///< false while the constructor sets the first items
        util::ScopedSubscription selection_, changes_, editable_;
    };

    namespace skin
    {
        template <typename T>
        class ComboBoxListViewSkin : public ComboBoxPopupControl<T>
        {
            using Box = ComboBox<T>;

        public:
            explicit ComboBoxListViewSkin(Box& box) : ComboBoxPopupControl<T>(box), list_(std::make_shared<ListView<T>>(box.itemsProperty().get()))
            {
                list_->setFocusTraversable(false); // the keyboard stays with the combo box
                list_->getStyleClass().add("combo-box-list");
                list_->placeholderProperty().bind(box.placeholderProperty());
                this->keep(list_->addEventHandler(input::MouseEvent::MOUSE_RELEASED, [this](input::MouseEvent& event) {
                    const int index = list_->getSelectionModel()->getSelectedIndex();
                    if (event.getButton() != input::MouseButton::PRIMARY || !overCell(event))
                        return;
                    // As in JavaFX 21 (tools/javafx-probes/ComboClickOrderLab): the value and its action come before
                    // the list hides.
                    this->box().getSelectionModel()->select(index);
                    if (isHideOnClick())
                        this->box().hide();
                }));
                this->registerChangeListener(box.itemsProperty(), [this] {
                    list_->setItems(this->box().itemsProperty().get());
                    watchItems();
                });
                this->registerChangeListener(box.valueProperty(), [this] { showValue(); });
                this->registerChangeListener(box.promptTextProperty(), [this] { showValue(); });
                this->registerChangeListener(box.converterProperty(), [this] { updateCells(); });
                this->registerChangeListener(box.cellFactoryProperty(), [this] { updateCells(); });
                this->registerChangeListener(box.buttonCellProperty(), [this] { updateCells(); });
                watchItems();
                box.getEditor()->promptTextProperty().bind(box.promptTextProperty());
                updateCells();
            }
            /// Whether a click on an item closes the popup.
            CNAUI_BOOL_PROPERTY(HideOnClick, hideOnClick)
            [[nodiscard]] std::shared_ptr<layout::Region> getPopupContent() override { return list_; }
            [[nodiscard]] NodePtr getDisplayNode() const override { return cell_; }

            /// As measured in JavaFX 21 (tools/javafx-probes/ComboWidthLab.java): as wide as its list of items wants to be, which
            /// is as wide as the value with the button, rounded up, or as the widest item in a cell of a list, rounded up,
            /// with the insets of the list and 30 more, whichever is wider.
            [[nodiscard]] double computePrefWidth(double height, double top, double right, double bottom, double left) const override
            {
                const double own = ComboBoxPopupControl<T>::computePrefWidth(height, top, right, bottom, left);
                return box().isEditable() ? own : std::max(std::ceil(own), listWidth());
            }

        protected:
            [[nodiscard]] std::shared_ptr<TextField> editor() const override { return box().getEditor(); }
            void commitEditor() override
            {
                try
                {
                    box().commitValue();
                }
                catch (const std::invalid_argument&)
                {
                    box().cancelEdit();
                }
            }
            bool keyPressed(input::KeyEvent& event) override
            {
                using input::KeyCode;
                const auto model = box().getSelectionModel();
                const auto& m = event.modifiers();
                if (!model || m.control || m.alt || m.meta)
                    return false;
                // As in JavaFX 21 (tools/javafx-probes/EditableComboKeysLab) the arrows of an editable combo box
                // choose only in the open list; with the list closed they are the editor's.
                if (box().isEditable() && !box().isShowing())
                    return false;
                if (event.getCode() == KeyCode::DOWN)
                    model->selectNext();
                else if (event.getCode() == KeyCode::UP)
                    model->selectPrevious();
                else
                    return false;
                if (box().isShowing())
                    follow();
                return true;
            }
            void preparePopup(bool styled) override
            {
                follow();
                if (!styled)
                    return list_->setPrefSize(std::max(40.0, box().getWidth()), 100);
                const auto* skin = dynamic_cast<ListViewSkin<T>*>(list_->getSkin().get());
                if (skin == nullptr)
                    return;
                const int count = box().getItems().size(), rows = std::clamp(count, 1, std::max(1, box().getVisibleRowCount()));
                const auto insets = list_->getInsets();
                const double bar = count > rows ? skin->flow().lengthBar().prefWidth(-1) : 0;
                const double width = std::ceil(skin->flow().getMaxCellBreadth(100)) + bar + insets.getLeft() + insets.getRight();
                list_->setPrefSize(std::max(width, box().getWidth()), std::ceil(skin->flow().getCellsLength(rows)) + insets.getTop() + insets.getBottom());
            }

        private:
            [[nodiscard]] Box& box() const { return static_cast<Box&>(this->control()); }
            [[nodiscard]] static bool overCell(const input::MouseEvent& event)
            {
                for (auto* node = dynamic_cast<Node*>(event.getTarget()); node != nullptr; node = node->getParent())
                    if (const auto* cell = dynamic_cast<const CellBase*>(node))
                        return !cell->isEmpty();
                return false;
            }
            void watchItems()
            {
                items_ = box().getItems().subscribe([this] {
                    widest_ = -1;
                    this->control().requestLayout();
                });
                widest_ = -1;
                this->control().requestLayout();
            }
            /// The width that the list of the first items wants, measured with a cell of a list in the font of the box, so
            /// that the box keeps its size whatever it shows.
            [[nodiscard]] double listWidth() const
            {
                if (widest_ >= 0 && styled_)
                    return widest_;
                styled_ = this->control().getScene() != nullptr;
                probeList_->applyCss();
                probe_->showValue(T(), true);
                double widest = probe_->prefWidth(-1);
                for (int i = 0; i < std::min(100, box().getItems().size()); ++i)
                {
                    probe_->showValue(box().getItems().get(i), false);
                    widest = std::max(widest, probe_->prefWidth(-1));
                }
                const auto insets = probeList_->getInsets();
                widest_ = std::ceil(widest) + insets.getLeft() + insets.getRight() + LIST_EXTRA;
                return widest_;
            }
            void follow()
            {
                const int index = box().getSelectionModel() ? box().getSelectionModel()->getSelectedIndex() : -1;
                if (index < 0)
                    return list_->getSelectionModel()->clearSelection();
                list_->getSelectionModel()->clearAndSelect(index);
                if (const auto* skin = dynamic_cast<ListViewSkin<T>*>(list_->getSkin().get()))
                    skin->flow().scrollTo(index);
            }
            class DefaultCell final : public ListCell<T>
            {
            public:
                explicit DefaultCell(const Box& box) : box_(box) {}

            protected:
                void updateItem(const T& item, bool empty) override
                {
                    ListCell<T>::updateItem(item, empty);
                    this->showItem(item, empty);
                    if constexpr (!std::is_convertible_v<T, NodePtr>)
                        if (!empty && box_.getConverter())
                            this->setText(box_.getConverter()->toString(item));
                }

            private:
                const Box& box_;
            };
            void updateCells()
            {
                const auto make = [this](ListView<T>& view) -> std::shared_ptr<ListCell<T>> {
                    if (box().getCellFactory())
                        if (auto cell = box().getCellFactory()(view))
                            return cell;
                    return std::make_shared<DefaultCell>(box());
                };
                list_->setCellFactory(make);
                cell_ = box().getButtonCell() ? box().getButtonCell() : make(*list_);
                cell_->setMouseTransparent(true);
                probe_ = make(*list_);
                probeList_ = std::make_shared<layout::StackPane>(probe_);
                probeList_->getStyleClass().setAll("list-view"); // so that the cell has the style of a cell of a list
                probeList_->setManaged(false);
                probeList_->setVisible(false);
                widest_ = -1;
                this->helpers_ = {probeList_};
                showValue();
                this->updateDisplayArea();
            }
            void showValue()
            {
                const bool empty = detail::valuesEqual(box().getValue(), T()) && (!box().getSelectionModel() || box().getSelectionModel()->getSelectedIndex() < 0);
                cell_->showValue(box().getValue(), empty);
                if (empty && !box().getPromptText().empty())
                    cell_->setText(box().getPromptText());
                this->control().requestLayout();
            }
            std::shared_ptr<ListView<T>> list_;
            css::OwnedProperty<bool> hideOnClick_{this, "hideOnClick", true};
            std::shared_ptr<ListCell<T>> cell_, probe_; ///< the shown one, and one for measuring
            std::shared_ptr<layout::StackPane> probeList_; ///< holds the one for measuring as a list would
            /// What a list of JavaFX wants more than its widest cell and its insets, as measured at every size of the font.
            static constexpr double LIST_EXTRA = 30;
            mutable double widest_ = -1;
            mutable bool styled_ = false;
            util::ScopedSubscription items_;
        };
    }
}
