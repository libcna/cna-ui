// SPDX-License-Identifier: MIT
#include <algorithm>
#include <stdexcept>
#include <utility>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/skin/ButtonSkin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/control/skin/ToggleButtonSkin.hpp"
#include "CNAUI/scene/control/skin/RadioButtonSkin.hpp"
#include "CNAUI/scene/control/skin/CheckBoxSkin.hpp"

namespace cnaui::scene::control
{
    using event::ActionEvent;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;

    namespace
    {
        css::PseudoClass pseudo(const char* name) { return css::PseudoClass::getPseudoClass(name); }
    }

    ButtonBase::ButtonBase(const std::string& text, NodePtr graphic)
        : Labeled(text, std::move(graphic)), armed_(this, "armed", false, [this] { pseudoClassStateChanged(pseudo("armed"), isArmed()); })
    {
        css::setInitial(focusTraversableProperty(), true);
        setMnemonicParsing(true);
    }
    void ButtonBase::arm() { armed_.store(true); }
    void ButtonBase::disarm() { armed_.store(false); }
    SkinPtr ButtonBase::createDefaultSkin() { return std::make_shared<skin::ButtonSkin>(*this); }

    // ---- Button -------------------------------------------------------------------------------

    Button::Button(const std::string& text, NodePtr graphic)
        : ButtonBase(text, std::move(graphic)), defaultButton_(this, "defaultButton", false,
                                                               [this] {
                                                                   pseudoClassStateChanged(pseudo("default"), isDefaultButton());
                                                                   updateAccelerator(getScene(), true);
                                                               }),
          cancelButton_(this, "cancelButton", false, [this] {
              pseudoClassStateChanged(pseudo("cancel"), isCancelButton());
              updateAccelerator(getScene(), true);
          })
    {
        getStyleClass().add("button");
        setAccessibleRole(AccessibleRole::BUTTON);
        // The text is in the middle through the style sheet; a button that was never styled tells CENTER_LEFT, as in JavaFX.
    }
    Button::~Button() = default;

    void Button::fire()
    {
        if (!isDisabled())
            fireEvent(ActionEvent());
    }

    void Button::updateAccelerator(Scene* scene, bool add)
    {
        if (scene == nullptr)
            return;
        const auto put = [&](KeyCode code, bool wanted) {
            auto& accelerators = scene->getAccelerators();
            const input::KeyCombination key{code};
            if (wanted && add)
                accelerators.put(key, [weak = weak_from_this()] {
                    if (const auto button = std::static_pointer_cast<Button>(weak.lock()))
                        button->fire();
                });
            else if (wanted)
                accelerators.remove(key);
        };
        put(KeyCode::ENTER, isDefaultButton());
        put(KeyCode::ESCAPE, isCancelButton());
    }

    void Button::sceneChanged(Scene* oldScene)
    {
        ButtonBase::sceneChanged(oldScene);
        updateAccelerator(oldScene, false);
        updateAccelerator(getScene(), true);
    }

    // ---- Toggles ------------------------------------------------------------------------------

    void ToggleGroup::add(Toggle& toggle)
    {
        if (!toggles_.contains(&toggle))
            toggles_.add(&toggle);
    }
    void ToggleGroup::remove(Toggle& toggle)
    {
        const auto previous = std::exchange(leaving_, &toggle);
        toggles_.remove(&toggle);
        leaving_ = previous;
    }
    void ToggleGroup::ToggleList::onProposedChange(const std::vector<Toggle*>& items, int from, int to)
    {
        // As observed in JavaFX: a toggle that is in the list already is refused, unless the whole list is replaced.
        const bool whole = from == 0 && to == size();
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            Toggle* toggle = items[i];
            if (toggle == nullptr)
                throw std::invalid_argument("Toggle cannot be null"); // JavaFX takes it and fails in its listener
            // JavaFX takes the same toggle twice in one change, and then has it twice in the list.
            if ((!whole && contains(toggle)) || std::find(items.begin(), items.begin() + static_cast<std::ptrdiff_t>(i), toggle) != items.begin() + static_cast<std::ptrdiff_t>(i))
                throw std::invalid_argument("Duplicate toggles are not allow in a ToggleGroup.");
            if (toggle->getToggleGroup().get() != &owner_ && owner_.weak_from_this().expired())
                throw std::logic_error("ToggleGroup: only a group held by a std::shared_ptr can be given to a toggle");
        }
    }
    void ToggleGroup::ToggleList::onChanged(Change& change)
    {
        // The order of the reports is that of JavaFX: one toggle after the other, the removed ones first, and all
        // before the listeners of the list.
        while (change.next())
        {
            if (change.wasPermutated())
                continue;
            for (Toggle* toggle : change.getRemoved())
            {
                if (contains(toggle))
                    continue;
                if (owner_.getSelectedToggle() == toggle)
                {
                    owner_.selectedToggle_.store(nullptr);
                    if (toggle != owner_.leaving_ && toggle->getToggleGroup().get() == &owner_)
                    {
                        const bool changing = std::exchange(owner_.changing_, true);
                        toggle->setSelected(false);
                        owner_.changing_ = changing;
                    }
                }
                if (toggle != owner_.leaving_ && toggle->getToggleGroup().get() == &owner_)
                    toggle->setToggleGroup(nullptr);
            }
            for (Toggle* toggle : change.getAddedSubList())
            {
                if (toggle->getToggleGroup().get() != &owner_)
                {
                    if (const auto other = toggle->getToggleGroup())
                        other->toggles_.remove(toggle); // as if it was removed there: it leaves its selection behind
                    toggle->setToggleGroup(owner_.shared_from_this());
                }
                if (toggle->isSelected() && contains(toggle))
                    owner_.selectToggle(toggle);
            }
        }
    }
    void ToggleGroup::selectToggle(Toggle* toggle)
    {
        if (changing_)
            return;
        // A toggle of another group, or of none, is not selected, as in JavaFX 21 (tools/javafx-probes/ToggleGroupLab).
        if (toggle != nullptr && !toggles_.contains(toggle) && toggle->getToggleGroup().get() != this)
            return;
        // The order of the reports is that of JavaFX: the toggles that go off, the group, the toggle that goes on;
        // without a new toggle the group comes first.
        if (toggle != nullptr && !toggle->isSelected() && toggles_.contains(toggle))
            return toggle->setSelected(true); // which comes back here, before the toggle tells its listeners
        if (toggle == nullptr)
            selectedToggle_.store(nullptr);
        changing_ = true;
        for (Toggle* other : std::vector<Toggle*>(toggles_.asVector()))
            if (other != toggle && other->isSelected())
                other->setSelected(false);
        if (toggle != nullptr && !toggle->isSelected()) // one that is joining
            toggle->setSelected(true);
        changing_ = false;
        selectedToggle_.store(toggle);
    }
    void ToggleGroup::selectionChanged(Toggle& toggle)
    {
        if (changing_)
            return;
        if (toggle.isSelected())
            selectToggle(&toggle);
        else if (getSelectedToggle() == &toggle)
            selectedToggle_.store(nullptr);
    }

    ToggleButton::ToggleButton(const std::string& text, NodePtr graphic)
        : ButtonBase(text, std::move(graphic)), selected_(this, "selected", false,
                                                          [this] {
                                                              pseudoClassStateChanged(pseudo("selected"), isSelected());
                                                              if (joinedGroup_)
                                                                  joinedGroup_->selectionChanged(*this);
                                                          }),
          toggleGroup_(this, "toggleGroup", nullptr, [this] {
              if (const auto old = std::exchange(joinedGroup_, getToggleGroup()); old)
                  old->remove(*this);
              if (joinedGroup_)
                  joinedGroup_->add(*this);
          })
    {
        getStyleClass().add("toggle-button");
        setAccessibleRole(AccessibleRole::TOGGLE_BUTTON);
        // As observed in JavaFX: of a group in which a toggle is selected, Tab stops only at that one; the arrow
        // keys reach the others. The scene asks through this property, because it does not know toggles.
        getProperties()["cnaui.in-tab-order"] = std::function<bool()>([this] {
            const auto& group = getToggleGroup();
            return !group || group->getSelectedToggle() == nullptr || group->getSelectedToggle() == static_cast<Toggle*>(this);
        });
        css::setInitial(alignmentProperty(), geometry::Pos::CENTER);
    }
    ToggleButton::~ToggleButton()
    {
        // The group tells its listeners that nothing is selected any more. One of them may select this toggle
        // again, as "one stays on" does; it must not come back into the group then.
        if (const auto group = std::exchange(joinedGroup_, nullptr))
            group->remove(*this);
    }
    void ToggleButton::fire()
    {
        if (isDisabled())
            return;
        setSelected(!isSelected());
        fireEvent(ActionEvent());
    }

    namespace
    {
        /// Skin of members of a toggle group, radio buttons and toggle buttons alike: the arrow keys move to the neighbours and
        /// select them (tools/javafx-probes/ArrowLab).
        template <typename Base>
        class GroupSkin final : public Base
        {
        public:
            template <typename... Arguments>
            explicit GroupSkin(ToggleButton& button, Arguments... arguments) : Base(button, arguments...)
            {
                this->keep(button.addEventHandler(KeyEvent::KEY_PRESSED, [&button](KeyEvent& event) {
                    const auto group = button.getToggleGroup();
                    const KeyCode code = detail::logicalKey(button, event.getCode());
                    if (!group || !code.isArrowKey())
                        return;
                    const int step = code == KeyCode::UP || code == KeyCode::LEFT ? -1 : 1;
                    const auto& toggles = group->getToggles();
                    // Around the group, as in JavaFX: after the last one comes the first. The toggle is selected
                    // before it gets the focus.
                    const int count = toggles.size(), from = toggles.indexOf(&button);
                    for (int tried = 1; tried < count; ++tried)
                        if (auto* next = dynamic_cast<ToggleButton*>(toggles.get(((from + step * tried) % count + count) % count)); next != nullptr && !next->isDisabled() && next->isVisible())
                        {
                            next->setSelected(true);
                            next->requestFocus();
                            break;
                        }
                    event.consume();
                }));
            }
        };
    }
    skin::ToggleButtonSkin::ToggleButtonSkin(ToggleButton& control) : PublicSkin(control, [&control] { return std::make_shared<control::GroupSkin<skin::ButtonSkin>>(control); }) {}
    SkinPtr ToggleButton::createDefaultSkin() { return std::make_shared<skin::ToggleButtonSkin>(*this); }

    RadioButton::RadioButton(const std::string& text) : ToggleButton(text)
    {
        getStyleClass().setAll("radio-button");
        setAccessibleRole(AccessibleRole::RADIO_BUTTON);
        css::setInitial(alignmentProperty(), geometry::Pos::CENTER_LEFT);
    }
    void RadioButton::fire()
    {
        if (!getToggleGroup() || !isSelected())
            ToggleButton::fire();
    }
    skin::RadioButtonSkin::RadioButtonSkin(RadioButton& control) : PublicSkin(control, [&control] { return std::make_shared<control::GroupSkin<skin::MarkedButtonSkin>>(control, "radio", "dot"); }) {}
    SkinPtr RadioButton::createDefaultSkin() { return std::make_shared<skin::RadioButtonSkin>(*this); }

    CheckBox::CheckBox(const std::string& text)
        : ButtonBase(text), selected_(this, "selected", false, [this] { pseudoClassStateChanged(pseudo("selected"), isSelected()); }),
          indeterminate_(this, "indeterminate", false,
                         [this] {
                             pseudoClassStateChanged(pseudo("indeterminate"), isIndeterminate());
                             pseudoClassStateChanged(pseudo("determinate"), !isIndeterminate());
                         }),
          allowIndeterminate_(this, "allowIndeterminate", false)
    {
        getStyleClass().add("check-box");
        setAccessibleRole(AccessibleRole::CHECK_BOX);
        pseudoClassStateChanged(pseudo("determinate"), true);
    }
    void CheckBox::fire()
    {
        if (isDisabled())
            return;
        if (isAllowIndeterminate())
        {
            // unchecked, undefined, checked: the order of JavaFX
            if (!isSelected() && !isIndeterminate())
                setIndeterminate(true);
            else if (isIndeterminate())
            {
                setSelected(true);
                setIndeterminate(false);
            }
            else
                setSelected(false);
        }
        else
        {
            setSelected(isIndeterminate() || !isSelected());
            setIndeterminate(false);
        }
        fireEvent(ActionEvent());
    }
    skin::CheckBoxSkin::CheckBoxSkin(CheckBox& control) : PublicSkin(control, [&control] { return std::make_shared<skin::MarkedButtonSkin>(control, "box", "mark"); }) {}
    SkinPtr CheckBox::createDefaultSkin() { return std::make_shared<skin::CheckBoxSkin>(*this); }

    Hyperlink::Hyperlink(const std::string& text, NodePtr graphic)
        : ButtonBase(text, std::move(graphic)), visited_(this, "visited", false, [this] { pseudoClassStateChanged(pseudo("visited"), isVisited()); })
    {
        getStyleClass().add("hyperlink");
        setAccessibleRole(AccessibleRole::HYPERLINK);
        css::setInitial(cursorProperty(), Cursor::HAND);
        setMnemonicParsing(false);
    }
    void Hyperlink::fire()
    {
        if (isDisabled())
            return;
        setVisited(true);
        fireEvent(ActionEvent());
    }
}

// ---- Skins ------------------------------------------------------------------------------------

namespace cnaui::scene::control::skin
{
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;

    ButtonSkin::ButtonSkin(ButtonBase& control) : LabeledSkin(control)
    {
        ButtonBase& b = control;
        keep(b.addEventHandler(MouseEvent::MOUSE_PRESSED, [&b](MouseEvent& event) {
            if (b.isFocusTraversable())
                b.requestFocus();
            const auto& m = event.modifiers();
            if (event.getButton() == MouseButton::PRIMARY && !event.isMiddleButtonDown() && !event.isSecondaryButtonDown() && !m.shift && !m.control && !m.alt && !m.meta)
                b.arm();
        }));
        keep(b.addEventHandler(MouseEvent::MOUSE_RELEASED, [this, &b](MouseEvent&) {
            if (!keyDown_ && b.isArmed())
            {
                const auto keep = b.shared_from_this(); // the action may remove the button
                b.fire();
                b.disarm();
            }
        }));
        keep(b.addEventHandler(MouseEvent::MOUSE_EXITED, [this, &b](MouseEvent&) {
            if (!keyDown_ && b.isArmed())
                b.disarm();
        }));
        keep(b.addEventHandler(MouseEvent::MOUSE_ENTERED, [this, &b](MouseEvent&) {
            if (!keyDown_ && b.isPressed())
                b.arm();
        }));
        keep(b.addEventHandler(KeyEvent::KEY_PRESSED, [this, &b](KeyEvent& event) {
            if (event.getCode() == KeyCode::SPACE)
            {
                if (!b.isPressed() && !b.isArmed())
                {
                    keyDown_ = true;
                    b.arm();
                }
                event.consume();
            }
            else if (event.getCode() == KeyCode::ENTER)
            {
                const auto keep = b.shared_from_this();
                b.fire();
                event.consume();
            }
        }));
        keep(b.addEventHandler(KeyEvent::KEY_RELEASED, [this, &b](KeyEvent& event) {
            if (event.getCode() != KeyCode::SPACE || !keyDown_)
                return;
            const auto keep = b.shared_from_this();
            keyDown_ = false;
            const bool armed = b.isArmed();
            b.disarm();
            event.consume();
            if (armed)
                b.fire();
        }));
        registerChangeListener(b.focusedProperty(), [this, &b] {
            if (keyDown_ && !b.isFocused())
            {
                keyDown_ = false;
                b.disarm();
            }
        });
    }

    MarkedButtonSkin::MarkedButtonSkin(ButtonBase& control, const std::string& boxClass, const std::string& markClass) : ButtonSkin(control)
    {
        // The box and the mark are StackPanes that the mouse finds, as in JavaFX 21 (MarkTargetLab): the mark is the target
        // of what the mouse does over the box, and the events reach the button through them.
        auto mark = std::make_shared<layout::StackPane>();
        mark->getStyleClass().add(markClass);
        auto box = std::make_shared<layout::StackPane>(mark);
        box->getStyleClass().setAll(boxClass);
        box_ = box;
        extraChildren_ = {box};
        updateChildren();
    }
    double MarkedButtonSkin::boxWidth() const { return control().snapSize(box_->prefWidth(-1)); }
    // The distance between the box and the text is the padding of the label, which the style sheet sets, as in JavaFX.
    double MarkedButtonSkin::gap() const { return 0; }
    double MarkedButtonSkin::computeMinWidth(double height, double top, double right, double bottom, double left) const
    {
        return ButtonSkin::computeMinWidth(height, top, right, bottom, left) + boxWidth() + gap();
    }
    double MarkedButtonSkin::computePrefWidth(double height, double top, double right, double bottom, double left) const
    {
        return ButtonSkin::computePrefWidth(height, top, right, bottom, left) + boxWidth() + gap();
    }
    double MarkedButtonSkin::computeMinHeight(double width, double top, double right, double bottom, double left) const
    {
        return std::max(ButtonSkin::computeMinHeight(width, top, right, bottom, left), top + box_->minHeight(-1) + bottom);
    }
    double MarkedButtonSkin::computePrefHeight(double width, double top, double right, double bottom, double left) const
    {
        const double inner = width < 0 ? -1 : width - boxWidth() - gap();
        return std::max(ButtonSkin::computePrefHeight(inner, top, right, bottom, left), top + box_->prefHeight(-1) + bottom);
    }
    double MarkedButtonSkin::computeBaselineOffset(double top, double right, double bottom, double left) const
    {
        const double text = ButtonSkin::computePrefHeight(-1, 0, 0, 0, 0);
        return ButtonSkin::computeBaselineOffset(top, right, bottom, left) + std::max(0.0, box_->prefHeight(-1) - text) / 2;
    }
    void MarkedButtonSkin::layoutChildren(double x, double y, double w, double h)
    {
        const double bw = boxWidth(), bh = control().snapSize(box_->prefHeight(-1)), g = gap();
        const double labelWidth = std::min(ButtonSkin::computePrefWidth(-1, 0, 0, 0, 0), std::max(0.0, w - bw - g));
        const double free = std::max(0.0, w - bw - g - labelWidth);
        const auto hpos = button().getAlignment().getHpos();
        const double start = x + (hpos == geometry::HPos::CENTER ? free / 2 : hpos == geometry::HPos::RIGHT ? free : 0);
        const double maxHeight = std::max(bh, ButtonSkin::computePrefHeight(labelWidth, 0, 0, 0, 0));
        const auto vpos = button().getAlignment().getVpos();
        const double top = y + (vpos == geometry::VPos::TOP ? 0 : vpos == geometry::VPos::BOTTOM ? h - maxHeight : (h - maxHeight) / 2);
        layoutLabelInArea(start + bw + g, top, control().snapSize(labelWidth), std::min(h, maxHeight));
        box_->resizeRelocate(std::round(start), std::round(top + (maxHeight - bh) / 2), bw, bh);
    }
}

namespace cnaui::scene::control
{
    void ButtonBase::executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters)
    {
        if (action != AccessibleAction::FIRE)
            return Labeled::executeAccessibleAction(action, parameters);
        if (!isDisabled())
            fire();
    }
    std::any ToggleButton::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        return attribute == AccessibleAttribute::SELECTED ? std::any(isSelected()) : ButtonBase::queryAccessibleAttribute(attribute, parameters);
    }
    std::any CheckBox::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        if (attribute == AccessibleAttribute::SELECTED)
            return isSelected();
        if (attribute == AccessibleAttribute::INDETERMINATE)
            return isIndeterminate();
        return ButtonBase::queryAccessibleAttribute(attribute, parameters);
    }
    std::any Hyperlink::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        return attribute == AccessibleAttribute::VISITED ? std::any(isVisited()) : ButtonBase::queryAccessibleAttribute(attribute, parameters);
    }
}
