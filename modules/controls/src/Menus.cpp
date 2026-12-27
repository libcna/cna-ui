// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <set>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/MnemonicText.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/control/skin/ButtonSkin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/control/skin/ContextMenuSkin.hpp"
#include "CNAUI/scene/control/skin/MenuBarSkin.hpp"
#include "CNAUI/scene/control/skin/MenuButtonSkin.hpp"
#include "CNAUI/scene/control/skin/SplitMenuButtonSkin.hpp"
#include "CNAUI/scene/control/skin/TooltipSkin.hpp"
#include "Styles.hpp"

namespace cnaui::scene::control
{
    using event::ActionEvent;
    using geometry::Side;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;

    namespace
    {
        css::PseudoClass pseudo(const char* name) { return css::PseudoClass::getPseudoClass(name); }
        void swapGroup(std::shared_ptr<ToggleGroup>& joined, const std::shared_ptr<ToggleGroup>& next, Toggle& toggle)
        {
            if (const auto old = std::exchange(joined, next))
                old->remove(toggle);
            if (joined)
                joined->add(toggle);
        }
    }

    // ---- Items --------------------------------------------------------------------------------

    MenuItem::MenuItem(const std::string& text, NodePtr graphic)
        : text_(this, "text", text), graphic_(this, "graphic", std::move(graphic)), id_(this, "id", ""), style_(this, "style", ""), disable_(this, "disable", false), visible_(this, "visible", true),
          mnemonicParsing_(this, "mnemonicParsing", true), accelerator_(this, "accelerator", input::KeyCombination()), userData_(this, "userData", std::any()), styleClass_{"menu-item"},
          parentMenu_(this, "parentMenu", nullptr), parentPopup_(this, "parentPopup", nullptr)
    {
    }
    void MenuItem::fire()
    {
        const auto keep = weak_from_this().lock();
        fireEvent(ActionEvent());
    }
    void MenuItem::buildEventDispatchChain(event::EventDispatchChain& chain)
    {
        chain.prepend(*this, weak_from_this().lock());
        if (auto* parent = getParentMenu())
            parent->buildEventDispatchChain(chain);
    }

    CheckMenuItem::CheckMenuItem(const std::string& text, NodePtr graphic) : MenuItem(text, std::move(graphic)), selected_(this, "selected", false) { getStyleClass().add("check-menu-item"); }

    RadioMenuItem::RadioMenuItem(const std::string& text, NodePtr graphic)
        : MenuItem(text, std::move(graphic)), selected_(this, "selected", false,
                                                        [this] {
                                                            if (joinedGroup_)
                                                                joinedGroup_->selectionChanged(*this);
                                                        }),
          toggleGroup_(this, "toggleGroup", nullptr, [this] { swapGroup(joinedGroup_, getToggleGroup(), *this); })
    {
        getStyleClass().add("radio-menu-item");
    }
    RadioMenuItem::~RadioMenuItem()
    {
        if (const auto group = std::exchange(joinedGroup_, nullptr)) // see ~ToggleButton
            group->remove(*this);
    }

    namespace
    {
        /// What choosing an item in a menu or by its accelerator does: a check item turns over, a radio item is selected, then
        /// the action. fire() alone sends only the action, as in JavaFX 21 (tools/javafx-probes/MenuItemLab).
        void choose(MenuItem& item)
        {
            if (auto* check = dynamic_cast<CheckMenuItem*>(&item))
                check->setSelected(!check->isSelected());
            else if (auto* radio = dynamic_cast<RadioMenuItem*>(&item))
                radio->setSelected(radio->getToggleGroup() || !radio->isSelected());
            item.fire();
        }
    }

    CustomMenuItem::CustomMenuItem(NodePtr content, bool hideOnClick) : content_(this, "content", std::move(content)), hideOnClick_(this, "hideOnClick", hideOnClick)
    {
        getStyleClass().add("custom-menu-item");
    }
    SeparatorMenuItem::SeparatorMenuItem() : CustomMenuItem(std::make_shared<Separator>(), false) { getStyleClass().add("separator-menu-item"); }

    Menu::Menu(const std::string& text, NodePtr graphic) : MenuItem(text, std::move(graphic)), showing_(this, "showing", false)
    {
        getStyleClass().add("menu");
        items_.addListener([this](collections::ObservableList<MenuItemPtr>::Change& change) {
            while (change.next())
            {
                for (const auto& item : change.getRemoved())
                    if (item->getParentMenu() == this)
                        item->parentMenu_.store(nullptr);
                for (const auto& item : change.getAddedSubList())
                {
                    // An item is in one menu: added to another it leaves the first, as in JavaFX 21
                    // (tools/javafx-probes/MenuItemLab; JavaFX also logs a warning).
                    if (Menu* before = item->getParentMenu(); before != nullptr && before != this)
                        before->getItems().remove(item);
                    item->parentMenu_.store(this);
                }
            }
        });
    }
    Menu::~Menu()
    {
        for (const auto& item : items_)
            item->parentMenu_.store(nullptr);
    }
    void Menu::show()
    {
        if (opener_.show && !isDisable() && !isShowing())
            opener_.show();
    }
    void Menu::hide()
    {
        if (opener_.hide && isShowing())
            opener_.hide();
    }
    void Menu::setShowingInternal(bool showing)
    {
        if (showing == isShowing())
            return;
        if (showing)
            fireEvent(event::Event(MENU_VALIDATION_EVENT));
        fireEvent(event::Event(showing ? ON_SHOWING : ON_HIDING));
        showing_.store(showing);
        fireEvent(event::Event(showing ? ON_SHOWN : ON_HIDDEN));
    }

    // ---- ContextMenu --------------------------------------------------------------------------

    /// The rows of a menu. It has the keyboard while the menu is open.
    ///
    /// As measured in JavaFX 21 (tools/javafx-probes/MenuWidthLab.java): a row holds, from left to right, a container of
    /// the mark of a check or radio item, a container of the graphic, the text and, at the right edge, the arrow of a
    /// submenu or the accelerator. Every row has the same columns, each as wide as the widest of its parts rounded up;
    /// a row is as wide as its padding in whole pixels and the columns.
    class ContextMenu::Box final : public layout::Region
    {
        struct Columns
        {
            double left = 0, graphic = 0, label = 0, right = 0;
            [[nodiscard]] double sum() const { return left + graphic + label + right; }
            bool operator==(const Columns&) const = default;
        };

        /// Holds the mark of a check or radio item. Like that of JavaFX, it is as large as its padding: the mark takes
        /// no room and is drawn around the corner where the padding ends at the top left.
        struct MarkContainer final : layout::Pane
        {
        protected:
            [[nodiscard]] double computePrefWidth(double) const override { return getInsets().getLeft() + getInsets().getRight(); }
            [[nodiscard]] double computePrefHeight(double) const override { return getInsets().getTop() + getInsets().getBottom(); }
            void layoutChildren() override
            {
                for (const auto& child : getChildren())
                    if (auto* mark = dynamic_cast<layout::Region*>(child.get()))
                    {
                        const double w = mark->prefWidth(-1), h = mark->prefHeight(-1);
                        mark->resizeRelocate(std::round(getInsets().getLeft() - w / 2), std::round(getInsets().getTop() - h / 2), w, h);
                    }
            }
        };

        /// One item: a mark, a graphic, the text and an accelerator or arrow, or the content of a custom item.
        struct Row final : layout::Region
        {
            Row(const MenuItemPtr& forItem, const Columns& shared) : item(forItem), columns(&shared)
            {
                getStyleClass().setAll(item->getStyleClass().asVector());
                setStyle(item->getStyle());
                setId(item->getId());
                setDisable(item->isDisable());
                if (const auto* custom = dynamic_cast<const CustomMenuItem*>(item.get()))
                {
                    if ((content = custom->getContent()))
                        getChildren().add(content);
                    return;
                }
                const auto* check = dynamic_cast<const CheckMenuItem*>(item.get());
                const auto* radio = dynamic_cast<const RadioMenuItem*>(item.get());
                if (check != nullptr || radio != nullptr)
                {
                    const bool on = check != nullptr ? check->isSelected() : radio->isSelected();
                    auto mark = std::make_shared<layout::Region>();
                    mark->getStyleClass().setAll(check != nullptr ? "check" : "radio");
                    mark->setVisible(on);
                    pseudoClassStateChanged(pseudo("checked"), on);
                    auto box = std::make_shared<MarkContainer>();
                    box->getStyleClass().setAll("left-container");
                    box->getChildren().add(mark);
                    left = box;
                    getChildren().add(left);
                }
                if (const auto& shown = item->getGraphic())
                {
                    auto box = std::make_shared<layout::StackPane>();
                    box->getStyleClass().setAll("graphic-container");
                    box->getChildren().add(shown);
                    graphic = box;
                    getChildren().add(graphic);
                }
                label = std::make_shared<Label>(item->getText());
                label->setMnemonicParsing(item->isMnemonicParsing());
                getChildren().add(label);
                if (dynamic_cast<const Menu*>(item.get()) != nullptr)
                {
                    auto box = std::make_shared<layout::StackPane>();
                    box->getStyleClass().setAll("right-container");
                    auto arrow = std::make_shared<layout::Region>();
                    arrow->getStyleClass().setAll("arrow");
                    box->getChildren().add(arrow);
                    right = box;
                }
                else if (!item->getAccelerator().isNull())
                {
                    auto text = std::make_shared<Label>(item->getAccelerator().getDisplayText());
                    text->getStyleClass().add("accelerator-text");
                    right = text;
                }
                if (right)
                    getChildren().add(right);
                for (const auto& child : getChildren())
                    child->setMouseTransparent(true);
            }
            MenuItemPtr item;
            const Columns* columns;
            NodePtr content;
            std::shared_ptr<layout::Region> left, graphic, right;
            std::shared_ptr<Label> label;

            /// How wide the parts of this row want to be.
            [[nodiscard]] Columns wanted() const
            {
                const auto width = [](const std::shared_ptr<layout::Region>& part) { return part ? part->prefWidth(-1) : 0.0; };
                return {width(left), width(graphic), width(label), width(right)};
            }
            /// The width of this row with the columns of its menu.
            [[nodiscard]] double widthWith(const Columns& shared) const
            {
                const double insets = snappedLeftInset() + snappedRightInset();
                return insets + (content ? content->prefWidth(-1) : label ? shared.sum() : 0);
            }

        protected:
            [[nodiscard]] double computePrefWidth(double) const override { return widthWith(*columns); }
            [[nodiscard]] double computePrefHeight(double) const override
            {
                const double insets = snappedTopInset() + snappedBottomInset();
                if (content || !label)
                    return insets + (content ? content->prefHeight(-1) : 0);
                double height = 0;
                for (const auto& part : {left, graphic, std::static_pointer_cast<layout::Region>(label), right})
                    if (part)
                        height = std::max(height, part->prefHeight(-1));
                return insets + std::ceil(height);
            }
            void layoutChildren() override
            {
                const double x = snappedLeftInset(), y = snappedTopInset(), w = innerWidth(), h = innerHeight();
                using geometry::HPos, geometry::VPos;
                if (content)
                    return layoutInArea(*content, x, y, w, h, 0, {}, true, true, HPos::LEFT, VPos::CENTER);
                // Each part as wide and high as it wants, in the middle of the height.
                const auto place = [&](layout::Region& part, double at, double room) {
                    const double pw = std::min(part.prefWidth(-1), std::max(0.0, room)), ph = part.prefHeight(-1);
                    part.resizeRelocate(std::round(at), std::round(y + (h - ph) / 2), pw, ph);
                };
                const double end = x + w;
                double rightStart = end;
                if (right)
                {
                    rightStart = end - std::min(right->prefWidth(-1), w);
                    place(*right, rightStart, end - rightStart);
                }
                if (left)
                    place(*left, x, columns->left);
                if (graphic)
                    place(*graphic, x + columns->left, columns->graphic);
                const double text = x + columns->left + columns->graphic;
                place(*label, text, rightStart - text);
            }
        };

    public:
        Box()
        {
            css::setInitial(focusTraversableProperty(), true);
            addEventHandler(KeyEvent::KEY_PRESSED, [this](KeyEvent& event) {
                if (event.isAltDown() ? mnemonicPressed(event) : keyPressed(event.getCode()))
                    event.consume();
            });
        }
        ContextMenu* owner = nullptr;
        std::function<void(int)> sideways;

        void setItems(collections::ObservableList<MenuItemPtr>& items)
        {
            items_ = &items;
            listChanges_ = items.subscribe([this] { rebuild(); });
            rebuild();
        }
        void select(int index)
        {
            if (index == selected_)
                return;
            if (selected_ >= 0)
                rows_[static_cast<std::size_t>(selected_)]->pseudoClassStateChanged(pseudo("focused"), false);
            closeSubmenu();
            selected_ = index;
            if (selected_ >= 0)
                rows_[static_cast<std::size_t>(selected_)]->pseudoClassStateChanged(pseudo("focused"), true);
        }
        void selectFirst()
        {
            select(-1);
            step(1);
        }
        void selectItemAt(int index)
        {
            if (index >= 0 && index < static_cast<int>(rows_.size()))
                select(index);
        }
        void closeSubmenu()
        {
            hover_ = {};
            if (submenu_ && submenu_->isShowing())
                submenu_->hide();
        }

    protected:
        [[nodiscard]] double computePrefWidth(double) const override
        {
            const Columns shared = measureColumns();
            double width = 0;
            for (const auto& row : rows_)
                width = std::max(width, row->widthWith(shared));
            return snappedLeftInset() + std::ceil(width) + snappedRightInset();
        }
        [[nodiscard]] double computePrefHeight(double) const override
        {
            double height = 0;
            for (const auto& row : rows_)
                height += row->prefHeight(-1);
            return snappedTopInset() + height + snappedBottomInset();
        }
        void layoutChildren() override
        {
            if (const Columns shared = measureColumns(); shared != columns_)
            {
                columns_ = shared;
                for (const auto& row : rows_)
                    row->requestLayout();
            }
            double y = snappedTopInset();
            for (const auto& row : rows_)
            {
                const double height = row->prefHeight(-1);
                row->resizeRelocate(snappedLeftInset(), y, innerWidth(), height);
                y += height;
            }
        }

    private:
        /// The columns that the rows share, each as wide as its widest part, rounded up.
        [[nodiscard]] Columns measureColumns() const
        {
            Columns widest;
            for (const auto& row : rows_)
            {
                const Columns wanted = row->wanted();
                widest = {std::max(widest.left, wanted.left), std::max(widest.graphic, wanted.graphic), std::max(widest.label, wanted.label),
                          std::max(widest.right, wanted.right)};
            }
            return {std::ceil(widest.left), std::ceil(widest.graphic), std::ceil(widest.label), std::ceil(widest.right)};
        }
        void rebuild()
        {
            select(-1);
            itemChanges_.clear();
            rows_.clear();
            const auto watch = [this](auto& property) { itemChanges_.emplace_back(property.subscribe([this, &property] {
                (void)property.getValue();
                rebuild(); })); };
            for (const auto& item : *items_)
            {
                watch(item->visibleProperty());
                watch(item->disableProperty());
                watch(item->textProperty());
                watch(item->graphicProperty());
                watch(item->acceleratorProperty());
                if (auto* check = dynamic_cast<CheckMenuItem*>(item.get()))
                    watch(check->selectedProperty());
                if (auto* radio = dynamic_cast<RadioMenuItem*>(item.get()))
                    watch(radio->selectedProperty());
                if (!item->isVisible())
                    continue;
                auto row = std::make_shared<Row>(item, columns_);
                const int index = static_cast<int>(rows_.size());
                row->addEventHandler(MouseEvent::MOUSE_ENTERED, [this, index](MouseEvent&) {
                    if (!selectable(index))
                        return select(-1);
                    select(index);
                    if (submenuAt(index) != nullptr)
                        hover_ = detail::UiThread::instance().schedule(std::chrono::milliseconds(200), [this, index] {
                            if (selected_ == index)
                                openSubmenu(false);
                        });
                });
                row->addEventHandler(MouseEvent::MOUSE_RELEASED, [this, index](MouseEvent&) {
                    select(index);
                    activate(false);
                });
                rows_.push_back(row);
            }
            getChildren().setAll(std::vector<NodePtr>(rows_.begin(), rows_.end()));
        }
        [[nodiscard]] bool selectable(int index) const
        {
            const auto& item = rows_[static_cast<std::size_t>(index)]->item;
            return !item->isDisable() && dynamic_cast<const SeparatorMenuItem*>(item.get()) == nullptr;
        }
        [[nodiscard]] Menu* submenuAt(int index) const { return index < 0 ? nullptr : dynamic_cast<Menu*>(rows_[static_cast<std::size_t>(index)]->item.get()); }
        /// The arrow keys mark disabled items too, as in JavaFX 21 (MenuKeysLab), though those do nothing; separators they pass.
        [[nodiscard]] bool markable(int index) const { return dynamic_cast<const SeparatorMenuItem*>(rows_[static_cast<std::size_t>(index)]->item.get()) == nullptr; }
        void step(int by)
        {
            const int count = static_cast<int>(rows_.size());
            int at = selected_ < 0 && by < 0 ? count : selected_;
            for (int i = 0; i < count; ++i)
            {
                at = (at + by + count) % count;
                if (markable(at))
                    return select(at);
            }
        }
        bool mnemonicPressed(const KeyEvent& event)
        {
            for (std::size_t i = 0; i < rows_.size(); ++i)
                if (const auto& item = *rows_[i]->item; selectable(static_cast<int>(i)) && detail::MnemonicText(item.getText(), item.isMnemonicParsing()).key.match(event))
                {
                    select(static_cast<int>(i));
                    activate(true);
                    return true;
                }
            return false;
        }
        bool keyPressed(KeyCode code)
        {
            switch (detail::logicalKey(*this, code))
            {
            case KeyCode::DOWN: step(1); return true;
            case KeyCode::UP: step(-1); return true;
            // As in JavaFX 21 (MenuKeysLab), Home, End and the page keys move nothing.
            case KeyCode::HOME:
            case KeyCode::END:
            case KeyCode::PAGE_UP:
            case KeyCode::PAGE_DOWN: return true;
            case KeyCode::ENTER:
            case KeyCode::SPACE: activate(true); return true;
            case KeyCode::RIGHT:
                if (submenuAt(selected_) != nullptr)
                    openSubmenu(true);
                else if (sideways)
                    sideways(1);
                return true;
            case KeyCode::LEFT:
                if (sideways)
                    sideways(-1);
                return true;
            case KeyCode::TAB: return true;
            default: return false;
            }
        }
        void activate(bool byKey)
        {
            if (selected_ < 0 || !selectable(selected_))
                return;
            const auto item = rows_[static_cast<std::size_t>(selected_)]->item;
            if (submenuAt(selected_) != nullptr)
                return openSubmenu(byKey);
            const auto keep = shared_from_this();
            ContextMenu* menu = owner;
            const auto chosen = menu->onChosen;
            if (const auto* custom = dynamic_cast<const CustomMenuItem*>(item.get()); custom == nullptr || custom->isHideOnClick())
            {
                menu->hide();
                if (chosen)
                    chosen();
            }
            choose(*item);
        }
        void openSubmenu(bool selectFirst)
        {
            const auto menu = std::static_pointer_cast<Menu>(rows_[static_cast<std::size_t>(selected_)]->item);
            if (menu->isShowing() || menu->isDisable())
                return;
            menu->setShowingInternal(true); // may fill the menu
            submenu_ = std::make_shared<ContextMenu>();
            submenu_->showItemsOf(menu->getItems());
            submenu_->onChosen = [this] {
                const auto chosen = owner->onChosen;
                owner->hide();
                if (chosen)
                    chosen();
            };
            submenu_->setSideways([this](int by) {
                if (by < 0)
                    closeSubmenu();
                else if (sideways)
                    sideways(by);
            });
            submenuState_ = submenu_->showingProperty().subscribe([menu, popup = submenu_.get()] {
                if (!popup->isShowing())
                    menu->setShowingInternal(false);
            });
            submenu_->show(*rows_[static_cast<std::size_t>(selected_)], Side::RIGHT, 0, -4);
            if (selectFirst)
                submenu_->selectFirst();
        }

        collections::ObservableList<MenuItemPtr>* items_ = nullptr;
        std::vector<std::shared_ptr<Row>> rows_;
        Columns columns_;
        int selected_ = -1;
        util::ScopedSubscription listChanges_, hover_;
        std::vector<util::ScopedSubscription> itemChanges_;
        std::shared_ptr<ContextMenu> submenu_;
        util::ScopedSubscription submenuState_;
    };

    ContextMenu::ContextMenu() : ContextMenu(std::make_shared<Box>()) {}
    ContextMenu::ContextMenu(const std::shared_ptr<Box>& box) : PopupControl(box), box_(box)
    {
        getStyleClass().add("context-menu");
        box_->owner = this;
        box_->setItems(items_);
        setAutoHide(true);
        setConsumeAutoHidingEvents(false); // as in JavaFX: the click that closes a menu also reaches what is under it
        items_.addListener([this](collections::ObservableList<MenuItemPtr>::Change& change) {
            while (change.next())
            {
                for (const auto& item : change.getRemoved())
                    if (item->getParentPopup() == this)
                        item->parentPopup_.store(nullptr);
                for (const auto& item : change.getAddedSubList())
                    item->parentPopup_.store(this);
            }
        });
    }
    ContextMenu::~ContextMenu()
    {
        ContextMenu::hide();
        for (const auto& item : items_)
            if (item->getParentPopup() == this)
                item->parentPopup_.store(nullptr);
    }
    ContextMenu::SkinPtr ContextMenu::createDefaultSkin() { return std::make_shared<skin::ContextMenuSkin>(*this); }
    skin::ContextMenuSkin::ContextMenuSkin(ContextMenu& control) : PopupSkin(control), node_(control.box_) {}
    void ContextMenu::showItemsOf(collections::ObservableList<MenuItemPtr>& items)
    {
        box_->setItems(items);
    }
    void ContextMenu::setSideways(std::function<void(int)> action) { box_->sideways = std::move(action); }
    void ContextMenu::selectFirst() { box_->selectFirst(); }
    void ContextMenu::selectItemAt(int index) { box_->selectItemAt(index); }
    void ContextMenu::hide()
    {
        box_->closeSubmenu();
        PopupControl::hide();
        box_->select(-1);
    }
    void ContextMenu::show(Node& anchor, double screenX, double screenY)
    {
        PopupControl::show(anchor, screenX, screenY);
        box_->requestFocus();
    }
    void ContextMenu::show(Node& anchor, Side side, double dx, double dy)
    {
        const auto box = anchor.localToScreen(anchor.getLayoutBounds());
        // The first call shows the popup and thereby measures it.
        const bool mirrored = detail::isRightToLeft(anchor);
        if (mirrored && (side == Side::LEFT || side == Side::RIGHT))
            side = side == Side::LEFT ? Side::RIGHT : Side::LEFT;
        const double y = side == Side::BOTTOM ? box.getMaxY() : box.getMinY();
        show(anchor, box.getMinX(), y + dy);
        if (side == Side::LEFT || side == Side::RIGHT)
        {
            const double left = box.getMinX() - getWidth() - dx, right = box.getMaxX() + dx;
            show(anchor, side == Side::RIGHT ? right : left, y + dy);
            if (side == Side::RIGHT && getX() < right - 0.5) // no room there
                show(anchor, left, y + dy);
            else if (side == Side::LEFT && mirrored && getX() > left + 0.5)
                show(anchor, right, y + dy);
            return;
        }
        const double x = mirrored ? box.getMaxX() - getWidth() - dx : box.getMinX() + dx;
        show(anchor, x, y + dy);
        if (side == Side::TOP || getY() < y + dy - 0.5)
            show(anchor, x, box.getMinY() - getHeight() - dy);
    }

    // ---- MenuBar ------------------------------------------------------------------------------

    namespace
    {
        class MenuBarSkin final : public SkinBase<MenuBar>
        {
            /// Holds parts that its owner places: it has the style class that JavaFX gives such a container and lays out
            /// nothing by itself.
            struct Holder final : layout::Pane
            {
                void layoutChildren() override {}
            };
            /// As in JavaFX 21 (tools/javafx-probes/MenuBarArrowLab): the label and after it an arrow button, which style
            /// sheets make as narrow as nothing.
            struct Title final : layout::Region
            {
                explicit Title(const MenuPtr& forMenu) : menu(forMenu), label(std::make_shared<Label>()), arrow(std::make_shared<layout::StackPane>())
                {
                    // As in JavaFX, the title of a menu in a bar is a menu-button with the classes of its menu.
                    auto classes = menu->getStyleClass().asVector();
                    std::erase(classes, "menu-item");
                    classes.insert(classes.begin(), "menu-button");
                    getStyleClass().setAll(std::move(classes));
                    setId(menu->getId());
                    label->textProperty().bind(menu->textProperty());
                    label->mnemonicParsingProperty().bind(menu->mnemonicParsingProperty());
                    label->setGraphic(menu->getGraphic());
                    label->setMouseTransparent(true);
                    disableProperty().bind(menu->disableProperty());
                    auto mark = std::make_shared<layout::StackPane>();
                    mark->getStyleClass().setAll("arrow");
                    arrow->getStyleClass().setAll("arrow-button");
                    arrow->getChildren().add(mark);
                    arrow->setMouseTransparent(true);
                    getChildren().setAll(label, arrow);
                }
                void mnemonicFired() override { opened(); }
                std::function<void()> opened;
                std::shared_ptr<input::Mnemonic> mnemonic;
                MenuPtr menu;
                std::shared_ptr<Label> label;
                std::shared_ptr<layout::StackPane> arrow;

            protected:
                [[nodiscard]] double computePrefWidth(double) const override
                {
                    return snappedLeftInset() + label->prefWidth(-1) + arrow->prefWidth(-1) + snappedRightInset();
                }
                [[nodiscard]] double computePrefHeight(double) const override
                {
                    return snappedTopInset() + std::max(label->prefHeight(-1), arrow->prefHeight(-1)) + snappedBottomInset();
                }
                [[nodiscard]] double computeMinWidth(double) const override { return snappedLeftInset() + label->minWidth(-1) + arrow->minWidth(-1) + snappedRightInset(); }
                [[nodiscard]] double computeMinHeight(double width) const override { return computePrefHeight(width); }
                void layoutChildren() override
                {
                    const double x = snappedLeftInset(), y = snappedTopInset(), h = getHeight() - y - snappedBottomInset();
                    const double aw = snapSize(arrow->prefWidth(-1)), lw = std::max(0.0, getWidth() - x - snappedRightInset() - aw);
                    label->resizeRelocate(x, y, lw, h);
                    arrow->resizeRelocate(x + lw, y, aw, h);
                }
            };

        public:
            explicit MenuBarSkin(MenuBar& bar)
                : SkinBase(bar), spacing(&bar, &bar, "spacing", "-fx-spacing", 0.0, [&bar] { bar.requestLayout(); }),
                  containerAlignment(&bar, &bar, "containerAlignment", "-fx-alignment", geometry::Pos::TOP_LEFT, [&bar] { bar.requestLayout(); }), popup_(std::make_shared<ContextMenu>())
            {
                popup_->setSideways([this](int by) { neighbour(by); });
                keep(popup_->showingProperty().subscribe([this] {
                    if (!popup_->isShowing() && open_ >= 0)
                    {
                        // A press outside the menu closes it before it reaches what was pressed; if that is the title of
                        // this menu, the press must not open it again (as in JavaFX, MenuBarClickLab). It is forgotten
                        // once the press has been handled.
                        closed_ = open_;
                        detail::UiThread::instance().post([this, alive = std::weak_ptr<bool>(alive_)] {
                            if (!alive.expired())
                                closed_ = -1;
                        });
                        const auto title = titles_[static_cast<std::size_t>(std::exchange(open_, -1))];
                        title->pseudoClassStateChanged(pseudo("showing"), false);
                        title->pseudoClassStateChanged(pseudo("hover"), title->isHover());
                        title->menu->setShowingInternal(false);
                    }
                }));
                keep(bar.getMenus().subscribe([this] { rebuild(); }));
                keep(bar.sceneProperty().subscribe([this] { updateAccelerators(); }));
                rebuild();
            }
            ~MenuBarSkin() override { release(); }
            void dispose() override
            {
                popup_->hide();
                release();
                SkinBase::dispose();
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                double width = 0;
                for (const auto& title : titles_)
                    width += title->isVisible() ? std::ceil(title->prefWidth(-1)) + (width > 0 ? spacing.get() : 0) : 0;
                return left + width + right;
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override
            {
                double height = 0;
                for (const auto& title : titles_)
                    height = std::max(height, title->prefHeight(-1));
                return top + height + bottom;
            }
            // As measured in JavaFX: the titles as narrow as they can be, which is with their texts cut to the dots.
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override
            {
                double width = 0;
                for (const auto& title : titles_)
                    width += title->isVisible() ? std::ceil(title->minWidth(-1)) + (width > 0 ? spacing.get() : 0) : 0;
                return left + width + right;
            }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return control().prefHeight(-1); }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return control().prefHeight(-1); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double free = std::max(0.0, w - computePrefWidth(-1, 0, 0, 0, 0));
                const auto pos = containerAlignment.get().getHpos();
                x += pos == geometry::HPos::RIGHT ? free : pos == geometry::HPos::CENTER ? std::floor(free / 2) : 0;
                // The titles stand in a container, as in JavaFX: .menu-bar > .container > .menu-button
                container_->resizeRelocate(x, y, std::max(0.0, w - free), h);
                double at = 0;
                for (const auto& title : titles_)
                {
                    if (!title->isVisible())
                        continue;
                    const double width = std::ceil(title->prefWidth(-1));
                    title->resizeRelocate(at, 0, width, h);
                    at += width + spacing.get();
                }
            }
            css::StyleableProperty<double> spacing;
            css::StyleableProperty<geometry::Pos> containerAlignment;

        private:
            void rebuild()
            {
                popup_->hide();
                release();
                titles_.clear();
                for (const auto& menu : getSkinnable().getMenus())
                {
                    const int index = static_cast<int>(titles_.size());
                    auto title = std::make_shared<Title>(menu);
                    title->visibleProperty().bind(menu->visibleProperty());
                    title->addEventHandler(MouseEvent::MOUSE_PRESSED, [this, index](MouseEvent& event) {
                        if (event.getButton() != MouseButton::PRIMARY)
                            return;
                        if (open_ == index)
                            popup_->hide(); // the title of the open menu closes it
                        else if (closed_ != index)
                            open(index, false);
                    });
                    title->addEventHandler(MouseEvent::MOUSE_ENTERED, [this, index](MouseEvent&) {
                        if (open_ >= 0 && open_ != index)
                            open(index, false);
                    });
                    title->opened = [this, index] { open(index, false); }; // by its mnemonic: no item marked, as in JavaFX 21
                    menu->setOpener({[this, index] { open(index, false); }, [this] { popup_->hide(); }});
                    titles_.push_back(std::move(title));
                }
                container_->getStyleClass().setAll("container");
                container_->getChildren().setAll(std::vector<NodePtr>(titles_.begin(), titles_.end()));
                getChildren().setAll(container_);
                updateAccelerators();
            }
            void open(int index, bool markFirst)
            {
                const auto title = titles_[static_cast<std::size_t>(index)];
                if (title->menu->isDisable() || !title->menu->isVisible() || title->getScene() == nullptr)
                    return;
                popup_->hide();
                title->menu->setShowingInternal(true); // may fill the menu
                if (title->menu->getItems().isEmpty())
                    return title->menu->setShowingInternal(false);
                unlight();
                open_ = index;
                // The title of the open menu is lit, as in JavaFX 21 (MenuKeysLab), also when the keyboard opened it.
                title->pseudoClassStateChanged(pseudo("showing"), true);
                title->pseudoClassStateChanged(pseudo("hover"), true);
                popup_->showItemsOf(title->menu->getItems());
                popup_->show(*title, Side::BOTTOM, 0, 0);
                if (markFirst)
                    popup_->selectFirst();
            }
            /// The next menu that can open, from @p from by @p by, round the bar; -1 if there is none.
            [[nodiscard]] int next(int from, int by) const
            {
                const int count = static_cast<int>(titles_.size());
                for (int i = 1, at = from; i <= count; ++i)
                {
                    at = (at + by + count) % count;
                    if (const auto& title = titles_[static_cast<std::size_t>(at)]; !title->menu->isDisable() && title->menu->isVisible())
                        return at;
                }
                return -1;
            }
            /// To the menu beside the open one, with no item marked, as in JavaFX 21 (MenuKeysLab).
            void neighbour(int by)
            {
                if (const int at = open_ >= 0 ? next(open_, by) : -1; at >= 0)
                    open(at, false);
            }
            // F10 lights the first title without opening its menu, as in JavaFX 21 (MenuKeysLab): left and right light
            // another, down opens the lit one with its first item marked, F10 again, Escape or a press of the mouse leave.
            // The focus stays where it was.
            void light(int index)
            {
                unlight();
                if (index < 0)
                    return;
                lit_ = index;
                titles_[static_cast<std::size_t>(index)]->pseudoClassStateChanged(pseudo("hover"), true);
            }
            void unlight()
            {
                if (lit_ < 0)
                    return;
                const auto& title = titles_[static_cast<std::size_t>(std::exchange(lit_, -1))];
                title->pseudoClassStateChanged(pseudo("hover"), title->isHover());
            }
            void barKey(KeyEvent& event)
            {
                if (open_ >= 0)
                    return;
                const bool plain = !event.isShiftDown() && !event.isControlDown() && !event.isAltDown() && !event.isMetaDown();
                const KeyCode code = event.getCode();
                if (code == KeyCode::F10 && plain)
                {
                    lit_ >= 0 ? unlight() : light(next(-1, 1));
                    event.consume();
                    return;
                }
                if (lit_ < 0 || !plain)
                    return;
                switch (detail::logicalKey(control(), code))
                {
                case KeyCode::LEFT:
                case KeyCode::KP_LEFT: light(next(lit_, -1)); break;
                case KeyCode::RIGHT:
                case KeyCode::KP_RIGHT: light(next(lit_, 1)); break;
                case KeyCode::DOWN:
                case KeyCode::KP_DOWN: open(lit_, true); break;
                case KeyCode::ESCAPE: unlight(); break;
                case KeyCode::UP:
                case KeyCode::KP_UP:
                case KeyCode::ENTER:
                case KeyCode::SPACE: break;
                default: return;
                }
                event.consume();
            }

            // Accelerators of all items and Alt+letter for the menus, as long as the bar is in a scene.
            void updateAccelerators()
            {
                removeAccelerators();
                changes_.clear();
                auto* scene = control().getScene();
                if (scene == nullptr)
                    return;
                scene_ = scene;
                barKeys_ = scene->addEventFilter(KeyEvent::KEY_PRESSED, [this](KeyEvent& event) { barKey(event); });
                barPresses_ = scene->addEventFilter(MouseEvent::MOUSE_PRESSED, [this](MouseEvent&) { unlight(); });
                for (const auto& title : titles_)
                {
                    if (const detail::MnemonicText text(title->menu->getText(), title->menu->isMnemonicParsing()); !text.key.isNull())
                    {
                        title->mnemonic = std::make_shared<input::Mnemonic>(title, text.key);
                        scene->addMnemonic(title->mnemonic);
                    }
                    collect(*title->menu);
                }
            }
            void collect(Menu& menu)
            {
                changes_.emplace_back(menu.getItems().subscribe([this] { updateLater(); }));
                for (const auto& item : menu.getItems())
                {
                    changes_.emplace_back(item->acceleratorProperty().subscribe([this, raw = item.get()] {
                        (void)raw->getAccelerator();
                        updateLater();
                    }));
                    if (!item->getAccelerator().isNull())
                        add(item->getAccelerator(), [weak = std::weak_ptr(item)] {
                            const auto chosen = weak.lock();
                            if (!chosen)
                                return;
                            chosen->fireEvent(event::Event(MenuItem::MENU_VALIDATION_EVENT));
                            if (!chosen->isDisable())
                                choose(*chosen);
                        });
                    if (auto* sub = dynamic_cast<Menu*>(item.get()))
                        collect(*sub);
                }
            }
            /// Not at once: the caller is one of the subscriptions that go away.
            void updateLater()
            {
                later_ = detail::UiThread::instance().schedule(std::chrono::milliseconds(0), [this] { updateAccelerators(); });
            }
            void add(const input::KeyCombination& key, std::function<void()> action)
            {
                control().getScene()->getAccelerators().put(key, std::move(action));
                keys_.insert(key);
            }
            void removeAccelerators()
            {
                unlight();
                barKeys_ = {};
                barPresses_ = {};
                if (auto* scene = std::exchange(scene_, nullptr))
                {
                    for (const auto& key : keys_)
                        scene->getAccelerators().remove(key);
                    for (const auto& title : titles_)
                        if (title->mnemonic)
                            scene->removeMnemonic(title->mnemonic);
                }
                keys_.clear();
            }
            void release()
            {
                removeAccelerators();
                for (const auto& title : titles_)
                    title->menu->setOpener({});
            }

            // Before the popup, which uses them while it is destroyed.
            int open_ = -1;
            int lit_ = -1;    ///< the title that F10 lit while no menu is open
            int closed_ = -1; ///< the menu that the press being handled closed
            std::shared_ptr<bool> alive_ = std::make_shared<bool>(true); ///< for what is posted
            std::vector<std::shared_ptr<Title>> titles_;
            std::shared_ptr<layout::Pane> container_ = std::make_shared<Holder>();
            std::shared_ptr<ContextMenu> popup_;
            Scene* scene_ = nullptr; ///< valid: a scene leaves its nodes before it is destroyed
            std::set<input::KeyCombination> keys_;
            std::vector<util::ScopedSubscription> changes_;
            util::ScopedSubscription later_, barKeys_, barPresses_;
        };
    }

    MenuBar::MenuBar() { getStyleClass().setAll("menu-bar"); setAccessibleRole(AccessibleRole::MENU_BAR); }
    skin::MenuBarSkin::MenuBarSkin(MenuBar& control) : PublicSkin(control, [&control] { return std::make_shared<control::MenuBarSkin>(control); }) {}
    css::StyleableProperty<double>& skin::MenuBarSkin::spacingProperty() const { return static_cast<control::MenuBarSkin&>(parts()).spacing; }
    css::StyleableProperty<geometry::Pos>& skin::MenuBarSkin::containerAlignmentProperty() const { return static_cast<control::MenuBarSkin&>(parts()).containerAlignment; }
    SkinPtr MenuBar::createDefaultSkin() { return std::make_shared<skin::MenuBarSkin>(*this); }

    // ---- MenuButton ---------------------------------------------------------------------------

    namespace
    {
        /// A label and an arrow at the end. As in JavaFX 21 (tools/javafx-probes/MenuButtonLabelLab), the text is in a
        /// label of its own, which style sheets reach as `.menu-button > .label`: it mirrors the text and the graphic, and
        /// their arrangement and the fill of the text when the program has set them, not when a style sheet has; its font
        /// comes to it through the style sheets. Its padding makes the room before the arrow.
        template <typename Base>
        class MenuButtonSkin final : public Base
        {
        public:
            explicit MenuButtonSkin(MenuButton& button) : Base(button), label_(std::make_shared<Label>()), arrow_(std::make_shared<layout::StackPane>())
            {
                constexpr bool split = std::is_same_v<Base, skin::ButtonSkin>;
                auto arrow = std::make_shared<layout::Region>();
                arrow->getStyleClass().setAll("arrow");
                arrow->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
                arrow_->getStyleClass().setAll("arrow-button");
                arrow_->getChildren().add(arrow);
                arrow_->setMouseTransparent(!split);
                mirror(button.textProperty(), label_->textProperty());
                mirror(button.graphicProperty(), label_->graphicProperty());
                mirrorSet(button.alignmentProperty(), label_->alignmentProperty());
                mirrorSet(button.contentDisplayProperty(), label_->contentDisplayProperty());
                mirrorSet(button.underlineProperty(), label_->underlineProperty());
                mirrorSet(button.wrapTextProperty(), label_->wrapTextProperty());
                mirrorSet(button.graphicTextGapProperty(), label_->graphicTextGapProperty());
                mirrorSet(button.textOverrunProperty(), label_->textOverrunProperty());
                mirrorSet(button.ellipsisStringProperty(), label_->ellipsisStringProperty());
                mirrorSet(button.lineSpacingProperty(), label_->lineSpacingProperty());
                mirrorSet(button.textAlignmentProperty(), label_->textAlignmentProperty());
                mirrorSet(button.mnemonicParsingProperty(), label_->mnemonicParsingProperty());
                mirrorSet(button.textFillProperty(), label_->textFillProperty());
                this->updateChildren();
                const auto press = [&button](MouseEvent& event) {
                    event.consume();
                    if (event.getButton() != MouseButton::PRIMARY)
                        return;
                    button.requestFocus();
                    button.isShowing() ? button.hide() : button.show();
                };
                this->keep(split ? arrow_->addEventHandler(MouseEvent::MOUSE_PRESSED, press) : button.addEventHandler(MouseEvent::MOUSE_PRESSED, press));
                this->keep(button.addEventHandler(KeyEvent::KEY_PRESSED, [&button](KeyEvent& event) {
                    const auto code = event.getCode();
                    if (code == KeyCode::DOWN || code == KeyCode::UP || (!split && (code == KeyCode::SPACE || code == KeyCode::ENTER)))
                    {
                        button.show();
                        event.consume();
                    }
                }));
            }
            [[nodiscard]] double computeMinWidth(double, double, double r, double, double l) const override { return l + label_->minWidth(-1) + arrowWidth() + r; }
            [[nodiscard]] double computePrefWidth(double, double, double r, double, double l) const override { return l + label_->prefWidth(-1) + arrowWidth() + r; }
            [[nodiscard]] double computePrefHeight(double w, double t, double r, double b, double l) const override
            {
                const double inner = w < 0 ? -1 : std::max(0.0, w - l - r - arrowWidth());
                return t + std::max(label_->prefHeight(inner), arrow_->isManaged() ? arrow_->prefHeight(-1) : 0.0) + b;
            }
            [[nodiscard]] double computeMinHeight(double w, double t, double r, double b, double l) const override { return computePrefHeight(w, t, r, b, l); } // as high as it wants to be, as in JavaFX
            [[nodiscard]] double computeMaxWidth(double h, double, double, double, double) const override { return this->getSkinnable().prefWidth(h); }
            [[nodiscard]] double computeMaxHeight(double w, double, double, double, double) const override { return this->getSkinnable().prefHeight(w); }
            [[nodiscard]] double computeBaselineOffset(double t, double, double, double) const override { return t + label_->getBaselineOffset(); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double aw = arrowWidth();
                label_->resizeRelocate(x, y, std::max(0.0, w - aw), h);
                arrow_->resizeRelocate(x + w - aw, y, aw, h);
            }

        protected:
            void updateChildren() override
            {
                // also when the button's graphic changes: the graphic belongs to the label
                if (label_ && arrow_)
                    this->getChildren().setAll(label_, arrow_);
            }

        private:
            template <typename T>
            void mirror(beans::property::Property<T>& from, beans::property::Property<T>& to)
            {
                this->keep(from.subscribe([&to](const T& value) { to.set(value); }));
            }
            /// Mirrors a value that the program has set; one that a style sheet gives the button stays away from the label.
            template <typename T>
            void mirrorSet(beans::property::Property<T>& from, beans::property::Property<T>& to)
            {
                this->keep(from.subscribe([&from, &to](const T& value) {
                    const auto* styleable = dynamic_cast<const css::StyleableBase*>(&from);
                    if (styleable == nullptr || styleable->getStyleOrigin() == css::StyleOrigin::USER)
                        to.set(value);
                }));
            }
            [[nodiscard]] double arrowWidth() const
            {
                if (!arrow_->isVisible() || !arrow_->isManaged())
                    return 0;
                return this->control().snapSize(arrow_->prefWidth(-1));
            }
            std::shared_ptr<Label> label_;
            std::shared_ptr<layout::StackPane> arrow_;
        };
    }

    MenuButton::MenuButton(const std::string& text, NodePtr graphic)
        : ButtonBase(text, std::move(graphic)), showing_(this, "showing", false, [this] { pseudoClassStateChanged(pseudo("showing"), isShowing()); }), popupSide_(this, "popupSide", Side::BOTTOM)
    {
        getStyleClass().setAll("menu-button");
        setAccessibleRole(AccessibleRole::MENU_BUTTON);
    }
    MenuButton::~MenuButton()
    {
        popupState_ = {};
        if (popup_)
            popup_->hide();
    }
    void MenuButton::fire() { show(); }
    void MenuButton::show()
    {
        if (isDisabled() || isShowing() || getScene() == nullptr || getScene()->getWindow() == nullptr)
            return;
        fireEvent(event::Event(ON_SHOWING)); // may fill the menu
        if (items_.isEmpty())
            return;
        if (!popup_)
        {
            popup_ = std::make_shared<ContextMenu>();
            popup_->setConsumeAutoHidingEvents(true); // a click on the button closes its menu and does not open it again
            popup_->showItemsOf(items_);
            popupState_ = popup_->showingProperty().subscribe([this] {
                if (!popup_->isShowing())
                    setShowing(false);
            });
        }
        showing_.store(true);
        popup_->show(*this, getPopupSide(), 0, 0);
        fireEvent(event::Event(ON_SHOWN));
    }
    void MenuButton::hide()
    {
        if (popup_)
            popup_->hide();
    }
    void MenuButton::setShowing(bool showing)
    {
        if (showing == isShowing())
            return;
        fireEvent(event::Event(ON_HIDING));
        showing_.store(showing);
        fireEvent(event::Event(ON_HIDDEN));
    }
    skin::MenuButtonSkin::MenuButtonSkin(MenuButton& control) : PublicSkin(control, [&control] { return std::make_shared<control::MenuButtonSkin<skin::LabeledSkin>>(control); }) {}
    SkinPtr MenuButton::createDefaultSkin() { return std::make_shared<skin::MenuButtonSkin>(*this); }

    SplitMenuButton::SplitMenuButton() { getStyleClass().setAll("split-menu-button"); setAccessibleRole(AccessibleRole::SPLIT_MENU_BUTTON); }
    void SplitMenuButton::fire()
    {
        if (!isDisabled())
            fireEvent(ActionEvent());
    }
    skin::SplitMenuButtonSkin::SplitMenuButtonSkin(SplitMenuButton& control) : PublicSkin(control, [&control] { return std::make_shared<control::MenuButtonSkin<skin::ButtonSkin>>(control); }) {}
    SkinPtr SplitMenuButton::createDefaultSkin() { return std::make_shared<skin::SplitMenuButtonSkin>(*this); }

    // ---- Tooltip ------------------------------------------------------------------------------

    struct Tooltip::Watch
    {
        Node* node;
        std::shared_ptr<Tooltip> tooltip;
        double x = 0, y = 0;
        util::ScopedSubscription timer;
        std::vector<util::ScopedSubscription> handlers;

        ~Watch() { hide(); }
        void hide()
        {
            timer = {};
            tooltip->activated_.store(false);
            if (tooltip->isShowing() && tooltip->getOwnerNode() == node)
                tooltip->hide();
        }
        void wait()
        {
            tooltip->activated_.store(true);
            timer = detail::UiThread::instance().schedule(std::chrono::milliseconds(static_cast<long long>(tooltip->getShowDelay().toMillis())), [this] {
                if (node->getScene() == nullptr || node->getScene()->getWindow() == nullptr || !node->isHover())
                    return;
                tooltip->show(*node, x + 10, y + 7); // where JavaFX puts it
                timer = detail::UiThread::instance().schedule(std::chrono::milliseconds(static_cast<long long>(tooltip->getShowDuration().toMillis())), [this] { hide(); });
            });
        }
    };

    Tooltip::Tooltip(const std::string& text) : Tooltip(std::make_shared<Label>(), text) {}
    Tooltip::Tooltip(const std::shared_ptr<Label>& label, const std::string& text)
        : PopupControl(label), label_(label), showDelay_(this, "showDelay", util::Duration::seconds(1)), showDuration_(this, "showDuration", util::Duration::seconds(5)),
          hideDelay_(this, "hideDelay", util::Duration::millis(200)), activated_(this, "activated", false)
    {
        getStyleClass().add("tooltip");
        label_->setMouseTransparent(true);
        label_->setText(text);
    }

    Tooltip::SkinPtr Tooltip::createDefaultSkin() { return std::make_shared<skin::TooltipSkin>(*this); }
    skin::TooltipSkin::TooltipSkin(Tooltip& control) : PopupSkin(control), node_(control.label_) {}

    void Tooltip::install(Node& node, const std::shared_ptr<Tooltip>& tooltip)
    {
        uninstall(node);
        if (!tooltip)
            return;
        auto watch = std::make_shared<Watch>();
        watch->node = &node;
        watch->tooltip = tooltip;
        const auto follow = [w = watch.get()](MouseEvent& event) {
            w->x = event.getScreenX();
            w->y = event.getScreenY();
            if (!w->tooltip->isShowing())
                w->wait();
        };
        watch->handlers.emplace_back(node.addEventHandler(MouseEvent::MOUSE_ENTERED, follow));
        watch->handlers.emplace_back(node.addEventHandler(MouseEvent::MOUSE_MOVED, follow));
        watch->handlers.emplace_back(node.addEventHandler(MouseEvent::MOUSE_EXITED, [w = watch.get()](MouseEvent&) {
            w->timer = {};
            w->tooltip->activated_.store(false);
            if (w->tooltip->isShowing())
                w->timer = detail::UiThread::instance().schedule(std::chrono::milliseconds(static_cast<long long>(w->tooltip->getHideDelay().toMillis())), [w] { w->hide(); });
        }));
        watch->handlers.emplace_back(node.addEventFilter(MouseEvent::MOUSE_PRESSED, [w = watch.get()](MouseEvent&) { w->hide(); }));
        node.getProperties()["cnaui.tooltip"] = std::move(watch);
    }
    void Tooltip::uninstall(Node& node) { node.getProperties().erase("cnaui.tooltip"); }
}
