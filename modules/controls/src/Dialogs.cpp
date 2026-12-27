// SPDX-License-Identifier: MIT
#include <algorithm>
#include <array>
#include <cmath>

#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/Alert.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ChoiceDialog.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/TextInputDialog.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/control/skin/ButtonBarSkin.hpp"

namespace cnaui::scene::control
{
    using ButtonData = ButtonBar::ButtonData;

    // ---- ButtonBar ----------------------------------------------------------------------------


    namespace
    {
        constexpr const char* DATA_KEY = "cnaui.ButtonBar.data";
        constexpr const char* UNIFORM_KEY = "cnaui.ButtonBar.uniform";
        constexpr double GAP = 10;

        /// Holds parts that its owner places: it has the style class that JavaFX gives such a container and lays out
        /// nothing by itself.
        struct Holder final : layout::Pane
        {
            void layoutChildren() override {}
        };
        class ButtonBarSkin final : public SkinBase<ButtonBar>
        {
        public:
            explicit ButtonBarSkin(ButtonBar& bar) : SkinBase(bar)
            {
                keep(bar.getButtons().subscribe([this] { update(); }));
                registerChangeListener(bar.buttonOrderProperty(), [this] { this->control().requestLayout(); });
                registerChangeListener(bar.buttonMinWidthProperty(), [this] { this->control().requestLayout(); });
                update();
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                const auto items = arrange();
                double width = 0;
                int count = 0;
                for (const auto& each : items)
                    if (each.gap == Gap::NONE)
                    {
                        width += each.width;
                        ++count;
                    }
                // As measured in JavaFX 21 (BarsLab, ButtonBarGapLab): 10 between the buttons; a gap between them adds
                // 20, a big gap before them 10 before one button and 20 before several.
                width += std::max(0, count - 1) * GAP;
                for (std::size_t i = 0; i < items.size(); ++i)
                    if (items[i].gap != Gap::NONE)
                        width += i == 0 && count == 1 ? GAP : 2 * GAP;
                return left + width + right;
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override
            {
                double height = 0;
                for (const auto& button : getSkinnable().getButtons())
                    if (button->isManaged())
                        height = std::max(height, std::ceil(button->prefHeight(-1)));
                return top + height + bottom;
            }
            [[nodiscard]] double computeMinWidth(double h, double t, double r, double b, double l) const override { return computePrefWidth(h, t, r, b, l); }
            [[nodiscard]] double computeMinHeight(double w, double t, double r, double b, double l) const override { return computePrefHeight(w, t, r, b, l); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const auto items = arrange();
                // 10 between all parts, a small gap 10 wide, big gaps sharing what is left but at least 10 each; without a
                // big gap the parts stand in the middle (JavaFX 21, ButtonBarGapLab).
                double fixed = std::max(0, static_cast<int>(items.size()) - 1) * GAP;
                int big = 0;
                for (const auto& each : items)
                {
                    fixed += each.gap == Gap::NONE ? each.width : each.gap == Gap::SMALL ? GAP : 0;
                    big += each.gap == Gap::BIG;
                }
                const double bigWidth = big > 0 ? std::max(GAP, (w - fixed) / big) : 0;
                container_->resizeRelocate(x, y, w, h); // the buttons stand in it, as in JavaFX: .button-bar > .container
                double at = big > 0 || getSkinnable().getButtonOrder().empty() ? std::max(0.0, big > 0 ? 0.0 : w - fixed) : std::round((w - fixed) / 2);
                for (std::size_t i = 0; i < items.size(); ++i)
                {
                    const auto& each = items[i];
                    if (i > 0)
                        at += GAP;
                    if (each.gap != Gap::NONE)
                    {
                        at += each.gap == Gap::SMALL ? GAP : bigWidth;
                        continue;
                    }
                    const double height = std::min(h, std::ceil(each.node->prefHeight(each.width)));
                    each.node->resizeRelocate(std::round(at), std::round((h - height) / 2), each.width, height);
                    at += each.width;
                }
            }

        private:
            enum class Gap { NONE, SMALL, BIG };
            struct Item
            {
                Node* node; ///< null for a gap
                double width;
                Gap gap = Gap::NONE;
            };
            std::shared_ptr<layout::Pane> container_ = std::make_shared<Holder>();
            void update()
            {
                container_->getStyleClass().setAll("container");
                container_->getChildren().setAll(getSkinnable().getButtons().asVector());
                getChildren().setAll(container_);
                control().requestLayout();
            }
            /// The buttons and gaps from the left to the right.
            [[nodiscard]] std::vector<Item> arrange() const
            {
                const auto& bar = getSkinnable();
                double uniform = bar.getButtonMinWidth();
                std::vector<Node*> nodes;
                for (const auto& button : const_cast<ButtonBar&>(bar).getButtons())
                    if (button->isManaged())
                    {
                        nodes.push_back(button.get());
                        if (ButtonBar::isButtonUniformSize(button))
                            uniform = std::max(uniform, std::ceil(button->prefWidth(-1)));
                    }
                const auto item = [&](Node* node) { return Item{node, ButtonBar::isButtonUniformSize(node->shared_from_this()) ? uniform : std::max(bar.getButtonMinWidth(), std::ceil(node->prefWidth(-1)))}; };
                std::vector<Item> result;
                const std::string& order = bar.getButtonOrder();
                if (order.empty())
                {
                    for (auto* node : nodes)
                        result.push_back(item(node));
                    return result;
                }
                const auto code = [](Node* node) { return ButtonBar::getButtonData(node->shared_from_this()).getTypeCode()[0]; };
                // A button whose kind has no place in the order, such as one with the data BIG_GAP, stands with the others
                // (U), as in JavaFX 21 (SmallControlsLab).
                const auto placed = [&](char c) { return c != '_' && c != '+' && order.find(c) != std::string::npos; };
                const bool others = order.find('U') != std::string::npos;
                for (const char c : order)
                {
                    if (c == '_' || c == '+')
                    {
                        const Gap gap = c == '+' ? Gap::BIG : Gap::SMALL;
                        if (!result.empty() && result.back().gap != Gap::NONE)
                            result.back().gap = std::max(result.back().gap, gap); // gaps next to each other are one
                        else
                            result.push_back({nullptr, 0, gap});
                        continue;
                    }
                    for (auto* node : nodes)
                        if (code(node) == c || (c == 'U' && !placed(code(node))))
                            result.push_back(item(node));
                }
                if (!others)
                    for (auto* node : nodes)
                        if (!placed(code(node)))
                            result.push_back(item(node));
                // Gaps at the end go, and at the start unless they are big.
                while (!result.empty() && result.back().gap != Gap::NONE)
                    result.pop_back();
                if (!result.empty() && result.front().gap == Gap::SMALL)
                    result.erase(result.begin());
                return result;
            }
        };
    }

    ButtonBar::ButtonBar(std::string buttonOrder) : buttonOrder_(this, "buttonOrder", std::move(buttonOrder)), buttonMinWidth_(this, "buttonMinWidth", 85)
    {
        getStyleClass().setAll("button-bar");
        setFocusTraversable(false);
    }
    const char* ButtonBar::defaultOrder()
    {
#if defined(_WIN32)
        return BUTTON_ORDER_WINDOWS;
#elif defined(__APPLE__)
        return BUTTON_ORDER_MAC_OS;
#else
        return BUTTON_ORDER_LINUX;
#endif
    }
    skin::ButtonBarSkin::ButtonBarSkin(ButtonBar& control) : PublicSkin(control, [&control] { return std::make_shared<control::ButtonBarSkin>(control); }) {}
    SkinPtr ButtonBar::createDefaultSkin() { return std::make_shared<skin::ButtonBarSkin>(*this); }
    void ButtonBar::setButtonData(const NodePtr& button, ButtonData data)
    {
        button->getProperties().insert_or_assign(DATA_KEY, data);
        if (auto* parent = button->getParent())
            parent->requestLayout();
    }
    ButtonData ButtonBar::getButtonData(const NodePtr& button)
    {
        const auto& all = button->getProperties();
        const auto value = all.find(DATA_KEY);
        const auto* data = value != all.end() ? std::any_cast<ButtonData>(&value->second) : nullptr;
        return data != nullptr ? *data : ButtonData::OTHER;
    }
    void ButtonBar::setButtonUniformSize(const NodePtr& button, bool uniform) { button->getProperties().insert_or_assign(UNIFORM_KEY, uniform); }
    bool ButtonBar::isButtonUniformSize(const NodePtr& button)
    {
        const auto& all = button->getProperties();
        const auto value = all.find(UNIFORM_KEY);
        const auto* uniform = value != all.end() ? std::any_cast<bool>(&value->second) : nullptr;
        return uniform == nullptr || *uniform;
    }

    // ---- ButtonType ---------------------------------------------------------------------------

    ButtonType::ButtonType(std::string text, ButtonData data) : data_(std::make_shared<const Data>(Data{std::move(text), data})) {}
    const ButtonType ButtonType::APPLY("Apply", ButtonData::APPLY);
    const ButtonType ButtonType::OK("OK", ButtonData::OK_DONE);
    const ButtonType ButtonType::CANCEL("Cancel", ButtonData::CANCEL_CLOSE);
    const ButtonType ButtonType::CLOSE("Close", ButtonData::CANCEL_CLOSE);
    const ButtonType ButtonType::YES("Yes", ButtonData::YES);
    const ButtonType ButtonType::NO("No", ButtonData::NO);
    const ButtonType ButtonType::FINISH("Finish", ButtonData::FINISH);
    const ButtonType ButtonType::NEXT("Next", ButtonData::NEXT_FORWARD);
    const ButtonType ButtonType::PREVIOUS("Previous", ButtonData::BACK_PREVIOUS);

    // ---- DialogPane ---------------------------------------------------------------------------

    DialogPane::DialogPane()
        : header_(this, "header", nullptr, [this] { rebuild(); }), headerText_(this, "headerText", "", [this] { rebuild(); }), graphic_(this, "graphic", nullptr, [this] { rebuild(); }),
          content_(this, "content", nullptr, [this] { rebuild(); }), contentText_(this, "contentText", "", [this] { contentLabel_->setText(getContentText()); }),
          expandableContent_(this, "expandableContent", nullptr, [this] { rebuild(); }), expanded_(this, "expanded", false, [this] { rebuild(); }), contentLabel_(std::make_shared<Label>())
    {
        getStyleClass().setAll("dialog-pane");
        setAccessibleRole(AccessibleRole::DIALOG);
        contentLabel_->getStyleClass().add("content");
        contentLabel_->setWrapText(true);
        contentLabel_->setPrefWidth(360);
        buttonTypes_.subscribe([this] { updateButtons(); });
        rebuild();
    }

    NodePtr DialogPane::lookupButton(const ButtonType& type) const
    {
        for (const auto& [each, node] : buttons_)
            if (each == type)
                return node;
        return nullptr;
    }
    NodePtr DialogPane::createButton(const ButtonType& type)
    {
        auto button = std::make_shared<Button>(type.getText());
        const auto data = type.getButtonData();
        ButtonBar::setButtonData(button, data);
        button->setCancelButton(data.isCancelButton());
        button->addEventHandler(event::ActionEvent::ACTION, [this, type](event::ActionEvent& event) {
            if (!event.isConsumed() && dialog_ != nullptr)
                dialog_->finish(type);
        });
        return button;
    }
    NodePtr DialogPane::createButtonBar()
    {
        auto bar = std::make_shared<ButtonBar>();
        bar->setMaxWidth(1e9);
        return bar;
    }
    NodePtr DialogPane::createDetailsButton()
    {
        auto link = std::make_shared<Hyperlink>(isExpanded() ? "Hide Details" : "Show Details");
        link->getStyleClass().setAll("hyperlink", "details-button");
        link->getStyleClass().add(isExpanded() ? "less" : "more");
        link->setOnAction([this, raw = link.get()] {
            raw->setVisited(false);
            setExpanded(!isExpanded());
        });
        return link;
    }

    void DialogPane::updateButtons()
    {
        const auto old = std::move(buttons_);
        buttons_.clear();
        bool hasDefault = false;
        for (const auto& type : buttonTypes_)
        {
            const auto known = std::ranges::find_if(old, [&](const auto& each) { return each.first == type; });
            auto node = known != old.end() ? known->second : createButton(type);
            if (auto* button = dynamic_cast<Button*>(node.get()))
            {
                const bool chosen = !hasDefault && type.getButtonData().isDefaultButton();
                button->setDefaultButton(chosen);
                hasDefault = hasDefault || chosen;
            }
            buttons_.emplace_back(type, std::move(node));
        }
        rebuild();
    }

    void DialogPane::rebuild()
    {
        const auto part = [](std::shared_ptr<layout::Region> region, const char* name) {
            region->getStyleClass().setAll(name);
            return region;
        };
        // Header: the text at the left, the graphic at the right.
        if (getHeader())
            top_ = getHeader();
        else if (!getHeaderText().empty())
        {
            auto panel = std::make_shared<layout::GridPane>();
            panel->getStyleClass().setAll("header-panel");
            auto text = std::make_shared<Label>(getHeaderText());
            text->setWrapText(true);
            text->setMaxSize(1e9, 1e9);
            layout::GridPane::setHgrow(text, layout::Priority::ALWAYS);
            layout::GridPane::setVgrow(text, layout::Priority::ALWAYS);
            auto holder = std::make_shared<layout::StackPane>();
            holder->getStyleClass().setAll("graphic-container");
            NodePtr graphic = getGraphic();
            if (!graphic) // has a look only in alerts
                graphic = part(std::make_shared<layout::StackPane>(part(std::make_shared<layout::Region>(), "mark")), "alert-icon");
            holder->getChildren().add(graphic);
            panel->add(text, 0, 0);
            panel->add(holder, 1, 0);
            top_ = panel;
        }
        else
            top_ = nullptr;
        // Without a header the graphic stands beside the content, as in JavaFX.
        side_ = nullptr;
        if (!top_)
        {
            NodePtr graphic = getGraphic();
            const auto& classes = getStyleClass();
            if (!graphic && classes.contains("alert") && (classes.contains("information") || classes.contains("warning") || classes.contains("confirmation") || classes.contains("error")))
                graphic = part(std::make_shared<layout::StackPane>(part(std::make_shared<layout::Region>(), "mark")), "alert-icon");
            if (graphic)
            {
                auto holder = std::make_shared<layout::StackPane>();
                holder->getStyleClass().setAll("graphic-container");
                holder->getChildren().add(graphic);
                side_ = holder;
            }
        }
        middle_ = getContent() ? getContent() : NodePtr(contentLabel_);
        if (getContent() && !getContent()->getStyleClass().contains("content"))
            getContent()->getStyleClass().add("content");

        details_ = getExpandableContent() ? createDetailsButton() : nullptr;
        if (!bar_)
            bar_ = createButtonBar();
        if (auto* bar = dynamic_cast<ButtonBar*>(bar_.get()))
        {
            std::vector<NodePtr> nodes;
            if (details_)
            {
                ButtonBar::setButtonData(details_, ButtonData::HELP_2);
                ButtonBar::setButtonUniformSize(details_, false);
                nodes.push_back(details_);
            }
            for (const auto& [type, node] : buttons_)
                nodes.push_back(node);
            bar->getButtons().setAll(std::move(nodes));
        }
        bar_->setVisible(!buttons_.empty() || details_);
        std::vector<NodePtr> children;
        if (top_)
            children.push_back(top_);
        if (side_)
            children.push_back(side_);
        children.push_back(middle_);
        if (getExpandableContent())
        {
            if (!getExpandableContent()->getStyleClass().contains("expandable-content"))
                getExpandableContent()->getStyleClass().add("expandable-content");
            getExpandableContent()->setVisible(isExpanded());
            children.push_back(getExpandableContent());
        }
        children.push_back(bar_);
        getChildren().setAll(std::move(children));
        if (getScene() != nullptr && getScene()->getWindow() != nullptr && getScene()->getWindow()->isShowing() && getScene()->getRoot().get() == this)
            getScene()->getWindow()->sizeToScene();
    }

    std::vector<Node*> DialogPane::parts() const
    {
        std::vector<Node*> result;
        for (const auto& node : {top_, middle_, getExpandableContent(), bar_})
            if (node && node->isVisible() && node->isManaged())
                result.push_back(node.get());
        return result;
    }
    double DialogPane::sideWidth() const { return side_ ? std::ceil(side_->prefWidth(-1)) : 0; }
    double DialogPane::partHeight(const Node& part, double width) const
    {
        if (&part != middle_.get() || !side_)
            return std::ceil(part.prefHeight(width));
        return std::max(std::ceil(part.prefHeight(std::max(0.0, width - sideWidth()))), std::ceil(side_->prefHeight(-1)));
    }
    double DialogPane::computeMinWidth(double) const { return computePrefWidth(-1); }
    double DialogPane::computeMinHeight(double width) const { return computePrefHeight(width); }
    double DialogPane::computePrefWidth(double) const
    {
        double width = 0;
        for (const auto* part : parts())
            width = std::max(width, std::ceil(part->prefWidth(-1)) + (part == middle_.get() ? sideWidth() : 0));
        return width + getInsets().getLeft() + getInsets().getRight();
    }
    double DialogPane::computePrefHeight(double width) const
    {
        const double inner = (width < 0 ? computePrefWidth(-1) : width) - getInsets().getLeft() - getInsets().getRight();
        double height = 0;
        for (const auto* part : parts())
            height += partHeight(*part, inner);
        return height + getInsets().getTop() + getInsets().getBottom();
    }
    void DialogPane::layoutChildren()
    {
        const auto insets = getInsets();
        const double w = std::max(0.0, getWidth() - insets.getLeft() - insets.getRight());
        const auto all = parts();
        double fixed = insets.getTop() + insets.getBottom();
        const Node* growing = getExpandableContent() && isExpanded() ? getExpandableContent().get() : middle_.get();
        for (const auto* part : all)
            if (part != growing)
                fixed += partHeight(*part, w);
        double y = insets.getTop();
        for (auto* part : all)
        {
            const double h = part == growing ? std::max(0.0, getHeight() - fixed) : partHeight(*part, w);
            const double side = part == middle_.get() ? sideWidth() : 0;
            if (side > 0)
                side_->resizeRelocate(insets.getLeft(), y, side, h);
            part->resizeRelocate(insets.getLeft() + side, y, std::max(0.0, w - side), h);
            y += h;
        }
    }
    void DialogPane::focusFirst()
    {
        const std::function<Node*(Node&)> search = [&](Node& node) -> Node* {
            if (!node.isVisible() || node.isDisabled())
                return nullptr;
            if (node.isFocusTraversable())
                return &node;
            if (auto* parent = dynamic_cast<Parent*>(&node))
                for (const auto& child : parent->getChildrenUnmodifiable())
                    if (auto* found = search(*child))
                        return found;
            return nullptr;
        };
        if (auto* found = search(*middle_))
            return found->requestFocus();
        for (const auto& [type, node] : buttons_)
            if (const auto* button = dynamic_cast<Button*>(node.get()); button != nullptr && button->isDefaultButton())
                return node->requestFocus();
        // No default button: the one that stands first, at the left, which need not be the first of the list. In
        // JavaFX the first key goes there.
        Node* first = nullptr;
        for (const auto& [type, node] : buttons_)
            if (first == nullptr || node->localToScene(geometry::Point2D(0, 0)).getX() < first->localToScene(geometry::Point2D(0, 0)).getX())
                first = node.get();
        if (first != nullptr)
            first->requestFocus();
    }

    // ---- Dialog -------------------------------------------------------------------------------

    DialogBase::DialogBase()
        : dialogPane_(this, "dialogPane", nullptr, [this] {
              if (installed_)
                  installed_->setDialog(nullptr);
              installed_ = getDialogPane();
              if (!installed_)
                  return;
              installed_->setDialog(this);
              stage_.setScene(std::make_shared<Scene>(installed_));
          })
    {
        stage_.initModality(stage::Modality::APPLICATION_MODAL);
        stage_.setResizable(false);
        stage_.setOnCloseRequest([this](stage::WindowEvent& event) {
            event.consume();
            close();
        });
        stage_.addEventHandler(stage::WindowEvent::WINDOW_HIDDEN, [this](stage::WindowEvent&) {
            fireEvent(DialogEvent(DialogEvent::DIALOG_HIDDEN));
            // Not now: this may be the last owner, and the stage is in the middle of hiding.
            if (shownSelf_)
                cnaui::detail::UiThread::instance().post([self = std::move(shownSelf_)] {});
        });
        setDialogPane(std::make_shared<DialogPane>());
    }
    DialogBase::~DialogBase()
    {
        if (installed_)
            installed_->setDialog(nullptr);
        if (stage_.isShowing())
        {
            closing_ = true;
            stage_.hide();
        }
    }
    void DialogBase::open()
    {
        const bool placed = !std::isnan(stage_.getX()) || !std::isnan(stage_.getY()); // a dialog that was never shown has no place
        forgetResult();
        fireEvent(DialogEvent(DialogEvent::DIALOG_SHOWING));
        const auto scene = stage_.getScene();
        // Like the window it belongs to: the style sheets of its scene, those alone (JavaFX 21, PopupSheetsLab); the
        // dialog's own are those of its pane.
        if (stage_.getOwner() != nullptr && stage_.getOwner()->getScene())
        {
            const auto& from = stage_.getOwner()->getScene()->getStylesheets();
            if (!std::ranges::equal(scene->getStylesheets(), from))
                scene->getStylesheets().setAll(std::vector<std::string>(from.begin(), from.end()));
        }
        scene->setOnKeyPressed([this](input::KeyEvent& event) { // no cancel button has used it
            if (event.getCode() != input::KeyCode::ESCAPE)
                return;
            event.consume();
            close();
        });        // As observed in JavaFX: a dialog that the application has not placed appears in the middle of its owner;
        // without an owner it is where a stage would be, in the middle of the screen and a third from its top.
        if (const auto* owner = stage_.getOwner(); !placed && owner != nullptr && owner->isShowing())
        {
            stage_.sizeToScene();
            stage_.setX(std::round(owner->getX() + (owner->getWidth() - stage_.getWidth()) / 2));
            stage_.setY(std::round(owner->getY() + (owner->getHeight() - stage_.getHeight()) / 2));
        }
    }
    void DialogBase::show()
    {
        if (isShowing())
            return stage_.toFront();
        open();
        shownSelf_ = weak_from_this().lock();
        stage_.show();
        getDialogPane()->focusFirst();
        fireEvent(DialogEvent(DialogEvent::DIALOG_SHOWN));
    }
    void DialogBase::waitUntilClosed()
    {
        if (isShowing())
            throw std::logic_error("Dialog.showAndWait: the dialog is already showing");
        open();
        const util::ScopedSubscription shown(stage_.addEventHandler(stage::WindowEvent::WINDOW_SHOWN, [this](stage::WindowEvent&) {
            getDialogPane()->focusFirst();
            fireEvent(DialogEvent(DialogEvent::DIALOG_SHOWN));
        }));
        stage_.showAndWait();
    }
    void DialogBase::finish(const std::optional<ButtonType>& button)
    {
        if (!isShowing() || closing_)
            return;
        auto used = button;
        if (!used && !hasResult())
        {
            const auto& types = getDialogPane()->getButtonTypes();
            for (const auto& type : types) // the button that means the same as closing the window
                if (type.getButtonData() == ButtonData::CANCEL_CLOSE || (!used && type.getButtonData().isCancelButton()))
                    used = type;
            if (!used && types.size() != 1)
                return;
        }
        closing_ = true;
        if (used || !hasResult())
            takeResult(used);
        closing_ = false;
        closeNow();
    }
    void DialogBase::closeNow()
    {
        if (closing_)
            return;
        closing_ = true;
        fireEvent(DialogEvent(DialogEvent::DIALOG_HIDING));
        DialogEvent request(DialogEvent::DIALOG_CLOSE_REQUEST);
        fireEvent(request);
        closing_ = false;
        if (!request.isConsumed())
            stage_.hide();
    }

    // ---- Dialogs for common questions ---------------------------------------------------------

    Alert::Alert(AlertType type, const std::string& contentText, std::vector<ButtonType> buttons) : alertType_(this, "alertType", type, [this] { typeChanged(); })
    {
        getDialogPane()->getStyleClass().add("alert");
        setContentText(contentText);
        ownButtons_ = !buttons.empty();
        if (ownButtons_)
            getButtonTypes().setAll(std::move(buttons));
        typeChanged();
    }
    void Alert::typeChanged()
    {
        struct Look
        {
            const char *style, *text;
            std::vector<ButtonType> buttons;
        };
        const std::array<Look, 5> looks{{{"", "", {}},
                                         {"information", "Message", {ButtonType::OK}},
                                         {"warning", "Warning", {ButtonType::OK}},
                                         {"confirmation", "Confirmation", {ButtonType::OK, ButtonType::CANCEL}},
                                         {"error", "Error", {ButtonType::OK}}}};
        const auto& look = looks[static_cast<std::size_t>(getAlertType())];
        auto& classes = getDialogPane()->getStyleClass();
        for (const auto& each : looks)
            if (*each.style != '\0')
                classes.remove(each.style);
        if (*look.style != '\0')
            classes.add(look.style);
        // What the application has set itself stays.
        if (getTitle() == shownTitle_)
            setTitle(shownTitle_ = look.text);
        if (getHeaderText() == shownHeader_)
            setHeaderText(shownHeader_ = look.text);
        if (!ownButtons_ && getButtonTypes().asVector() == shownButtons_)
            getButtonTypes().setAll(shownButtons_ = look.buttons);
    }

    void showDialogInput(DialogPane& pane, const NodePtr& input)
    {
        auto grid = std::make_shared<layout::GridPane>();
        auto label = std::make_shared<Label>();
        label->textProperty().bind(pane.contentTextProperty());
        label->managedProperty().bind(label->textProperty().isNotEmpty());
        label->visibleProperty().bind(label->managedProperty());
        label->setMinWidth(layout::Region::USE_PREF_SIZE);
        grid->setHgap(10);
        grid->setMaxWidth(1e9);
        grid->setAlignment(geometry::Pos::CENTER_LEFT);
        layout::GridPane::setHgrow(input, layout::Priority::ALWAYS);
        grid->add(label, 0, 0);
        grid->add(input, 1, 0);
        pane.setContent(grid);
    }

    TextInputDialog::TextInputDialog(const std::string& defaultValue) : editor_(std::make_shared<TextField>(defaultValue)), defaultValue_(defaultValue)
    {
        editor_->setMaxWidth(1e9);
        setTitle("Confirmation");
        setHeaderText("Confirmation");
        getDialogPane()->getStyleClass().add("text-input-dialog");
        getDialogPane()->getButtonTypes().addAll(ButtonType::OK, ButtonType::CANCEL);
        showDialogInput(*getDialogPane(), editor_);
        setResultConverter([this](const std::optional<ButtonType>& button) {
            return button && button->getButtonData() == ButtonData::OK_DONE ? std::optional(editor_->getText()) : std::nullopt;
        });
    }
}
