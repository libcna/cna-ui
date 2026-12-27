// SPDX-License-Identifier: MIT
// Accessibility (javafx.scene): what a node is and can do for somebody who cannot see it. A node of one's own answers
// queryAccessibleAttribute and executeAccessibleAction; the program asks any node through the same calls, and walks a Parent.
#include <any>
#include <format>

#include <CNAUI/scene/AccessibleAction.hpp>
#include <CNAUI/scene/AccessibleAttribute.hpp>
#include <CNAUI/scene/AccessibleRole.hpp>
#include <CNAUI/scene/Parent.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using samples::button;
using samples::row;

namespace
{
    using ToggleState = AccessibleAttribute::ToggleState;

    /// A lamp of three states: off, on and blinking. To somebody who cannot see it, it is a check box whose toggle state is
    /// unchecked, checked or indeterminate, and which FIRE turns to the next state.
    class Lamp : public layout::StackPane
    {
    public:
        Lamp()
        {
            getChildren().add(bulb_);
            setAccessibleRole(AccessibleRole::CHECK_BOX);
            setAccessibleText("lamp");
            setAccessibleHelp("off, on or blinking");
            show();
            setOnMouseClicked([this](auto&) { next(); });
        }
        void next()
        {
            state_ = state_ == ToggleState::UNCHECKED ? ToggleState::CHECKED : state_ == ToggleState::CHECKED ? ToggleState::INDETERMINATE : ToggleState::UNCHECKED;
            show();
        }
        std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::TOGGLE_STATE)
                return state_;
            if (attribute == AccessibleAttribute::SELECTED)
                return state_ == ToggleState::CHECKED;
            if (attribute == AccessibleAttribute::INDETERMINATE)
                return state_ == ToggleState::INDETERMINATE;
            return layout::StackPane::queryAccessibleAttribute(attribute, parameters);
        }
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override
        {
            if (action == AccessibleAction::FIRE)
                return next();
            layout::StackPane::executeAccessibleAction(action, parameters);
        }

    private:
        void show() { bulb_->setFill(state_ == ToggleState::UNCHECKED ? paint::Color::web("#495057") : state_ == ToggleState::CHECKED ? paint::Color::GOLD : paint::Color::ORANGERED); }
        std::shared_ptr<shape::Circle> bulb_ = std::make_shared<shape::Circle>(14);
        ToggleState state_ = ToggleState::UNCHECKED;
    };

    std::string stateName(const std::any& answer)
    {
        if (const auto* state = std::any_cast<ToggleState>(&answer))
            return *state == ToggleState::CHECKED ? "CHECKED" : *state == ToggleState::INDETERMINATE ? "INDETERMINATE" : "UNCHECKED";
        return "none";
    }
    std::string textOf(const std::any& answer)
    {
        const auto* text = std::any_cast<std::string>(&answer);
        return text ? "'" + *text + "'" : "none";
    }
    std::string roleName(const std::any& answer)
    {
        const auto* role = std::any_cast<AccessibleRole>(&answer);
        if (!role)
            return "none";
        switch (*role)
        {
        case AccessibleRole::CHECK_BOX: return "CHECK_BOX";
        case AccessibleRole::BUTTON: return "BUTTON";
        case AccessibleRole::TEXT: return "TEXT";
        case AccessibleRole::PARENT: return "PARENT";
        case AccessibleRole::NODE: return "NODE";
        default: return "another role";
        }
    }
    /// The nodes under a Parent, through getChildrenUnmodifiable().
    int countNodes(const Parent& parent)
    {
        int count = 0;
        for (const auto& child : parent.getChildrenUnmodifiable())
        {
            ++count;
            if (const auto* inner = dynamic_cast<const Parent*>(child.get()))
                count += countNodes(*inner);
        }
        return count;
    }
}

CNAUI_SAMPLE("javafx.scene", "AccessibleRole",
             "Accessibility: a lamp of one's own is, for somebody who cannot see it, a CHECK_BOX (its AccessibleRole) whose TOGGLE_STATE "
             "(an AccessibleAttribute) is an AccessibleAttribute.ToggleState, and which the AccessibleAction FIRE turns on. The program asks the "
             "lamp, a check box and a button the same questions, and fires them all the same way. Click the lamp, or fire it from here.",
             [](samples::Context& context) -> NodePtr {
                 auto lamp = std::make_shared<Lamp>();
                 auto check = std::make_shared<control::CheckBox>("a check box");
                 check->setAllowIndeterminate(true);
                 auto plain = std::make_shared<control::Button>("a button");
                 plain->setOnAction([&context] { context.log("the button was fired"); });
                 const std::vector<std::pair<std::string, Node*>> nodes{{"lamp", lamp.get()}, {"check box", check.get()}, {"button", plain.get()}};
                 auto content = std::make_shared<layout::VBox>(12, row({lamp, check, plain}, 24));
                 content->getChildren().add(row({button("ask every node", [nodes, &context] {
                                                     for (const auto& [name, node] : nodes)
                                                         context.log(std::format("{}: ROLE {}, TEXT {}, TOGGLE_STATE {}", name, roleName(node->queryAccessibleAttribute(AccessibleAttribute::ROLE)),
                                                                                 textOf(node->queryAccessibleAttribute(AccessibleAttribute::TEXT)),
                                                                                 stateName(node->queryAccessibleAttribute(AccessibleAttribute::TOGGLE_STATE))));
                                                 }),
                                                 button("FIRE every node", [nodes] {
                                                     for (const auto& [name, node] : nodes)
                                                         node->executeAccessibleAction(AccessibleAction::FIRE);
                                                 }),
                                                 button("count the nodes of this page", [content, &context] {
                                                     context.log(std::format("{} nodes under the page's Parent", countNodes(*content)));
                                                 })}));
                 return content;
             })
