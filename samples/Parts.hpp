// SPDX-License-Identifier: MIT
// Small helpers the pages share: a button with its action, a row and a flow of nodes, a titled group.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/layout/FlowPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

namespace samples
{
    inline std::shared_ptr<cnaui::scene::control::Button> button(const std::string& text, std::function<void()> action)
    {
        auto made = std::make_shared<cnaui::scene::control::Button>(text);
        made->setOnAction(std::move(action));
        return made;
    }
    inline std::shared_ptr<cnaui::scene::layout::HBox> row(std::vector<cnaui::scene::NodePtr> nodes, double spacing = 8)
    {
        auto box = std::make_shared<cnaui::scene::layout::HBox>(spacing);
        box->setAlignment(cnaui::geometry::Pos::CENTER_LEFT);
        for (auto& node : nodes)
            box->getChildren().add(std::move(node));
        return box;
    }
    inline std::shared_ptr<cnaui::scene::layout::FlowPane> flow(std::vector<cnaui::scene::NodePtr> nodes)
    {
        auto pane = std::make_shared<cnaui::scene::layout::FlowPane>(8, 8);
        pane->setAlignment(cnaui::geometry::Pos::CENTER_LEFT);
        for (auto& node : nodes)
            pane->getChildren().add(std::move(node));
        return pane;
    }
    /// A heading over a group of nodes, for pages that show several cases.
    inline std::shared_ptr<cnaui::scene::layout::VBox> group(const std::string& heading, std::vector<cnaui::scene::NodePtr> nodes)
    {
        auto box = std::make_shared<cnaui::scene::layout::VBox>(6);
        auto title = std::make_shared<cnaui::scene::control::Label>(heading);
        title->setStyle("-fx-font-weight: bold;");
        box->getChildren().add(title);
        for (auto& node : nodes)
            box->getChildren().add(std::move(node));
        return box;
    }
}
