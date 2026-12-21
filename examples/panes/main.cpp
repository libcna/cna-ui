// SPDX-License-Identifier: MIT
// A tool bar, a split pane, an accordion and tabs.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Accordion.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Separator.hpp>
#include <CNAUI/scene/control/SplitMenuButton.hpp>
#include <CNAUI/scene/control/SplitPane.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/control/ToolBar.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class PanesExample : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("Notes", std::make_shared<TextArea>("Drag the divider at the left.")),
                                              std::make_shared<Tab>("Empty", std::make_shared<Label>("Nothing here yet")));
        auto add = std::make_shared<Button>("New tab");
        add->setOnAction([tabs, count = 0](const event::ActionEvent&) mutable {
            const std::string name = "Page " + std::to_string(++count);
            auto tab = std::make_shared<Tab>(name, std::make_shared<Label>("This is " + name));
            tabs->getTabs().add(tab);
            tabs->getSelectionModel()->select(tab);
        });
        const auto side = [tabs](const std::string& name, geometry::Side where) {
            auto item = std::make_shared<MenuItem>(name);
            item->setOnAction([tabs, where] { tabs->setSide(where); });
            return item;
        };
        auto place = std::make_shared<MenuButton>("Tabs at", nullptr, side("Top", geometry::Side::TOP), side("Bottom", geometry::Side::BOTTOM), side("Left", geometry::Side::LEFT), side("Right", geometry::Side::RIGHT));
        auto save = std::make_shared<SplitMenuButton>(std::make_shared<MenuItem>("Save as..."), std::make_shared<MenuItem>("Save all"));
        save->setText("Save");

        auto options = std::make_shared<VBox>(8, std::make_shared<CheckBox>("Word wrap"), std::make_shared<CheckBox>("Line numbers"));
        auto accordion = std::make_shared<Accordion>(std::make_shared<TitledPane>("Options", options), std::make_shared<TitledPane>("About", std::make_shared<Label>("CNAUI panes")));
        for (const auto& pane : accordion->getPanes())
            pane->setExpanded(false);
        accordion->setExpandedPane(accordion->getPanes().get(0));

        auto split = std::make_shared<SplitPane>(accordion, tabs);
        split->setDividerPositions(0.33);
        SplitPane::setResizableWithParent(*accordion, false);
        auto root = std::make_shared<BorderPane>();
        root->setTop(std::make_shared<ToolBar>(add, std::make_shared<Separator>(geometry::Orientation::VERTICAL), place, save));
        root->setCenter(split);
        stage.setScene(std::make_shared<scene::Scene>(root, 520, 320));
        stage.setTitle("Panes");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<PanesExample>(argc, argv); }
