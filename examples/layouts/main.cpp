// SPDX-License-Identifier: MIT
// The layout panes: HBox and VBox, GridPane, BorderPane, FlowPane, TilePane, StackPane and AnchorPane.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/layout/AnchorPane.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/FlowPane.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/layout/TilePane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using geometry::Insets;
using geometry::Pos;

class Layouts : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto tabs = std::make_shared<TabPane>();
        tabs->setTabClosingPolicy(TabPane::TabClosingPolicy::UNAVAILABLE);
        tabs->getTabs().addAll(tab("Boxes", boxes()), tab("Grid", grid()), tab("Border", border()), tab("Flow and tiles", flow()), tab("Stack and anchors", anchors()));
        stage.setScene(std::make_shared<scene::Scene>(tabs, 560, 340));
        stage.setTitle("Layouts");
        stage.show();
    }

private:
    static std::shared_ptr<Tab> tab(const std::string& text, const scene::NodePtr& content) { return std::make_shared<Tab>(text, content); }
    /// A coloured box that can grow.
    static std::shared_ptr<Label> box(const std::string& text, const std::string& color)
    {
        auto result = std::make_shared<Label>(text);
        result->setStyle("-fx-background-color: " + color + "; -fx-text-fill: white; -fx-padding: 8;");
        result->setAlignment(Pos::CENTER);
        result->setMaxSize(Region::USE_COMPUTED_SIZE, Region::USE_COMPUTED_SIZE);
        return result;
    }
    static std::shared_ptr<Label> growing(const std::string& text, const std::string& color)
    {
        auto result = box(text, color);
        result->setMaxSize(1e6, 1e6);
        return result;
    }

    static scene::NodePtr boxes()
    {
        auto middle = growing("Hgrow: takes the rest", "seagreen");
        HBox::setHgrow(middle, Priority::ALWAYS);
        auto row = std::make_shared<HBox>(8);
        row->getChildren().addAll(box("HBox", "steelblue"), middle, box("last", "steelblue"));
        auto tall = growing("Vgrow: as high as possible", "indianred");
        VBox::setVgrow(tall, Priority::ALWAYS);
        auto column = std::make_shared<VBox>(8);
        column->setPadding(Insets(10));
        column->getChildren().addAll(row, tall, box("last row of the VBox", "steelblue"));
        return column;
    }
    static scene::NodePtr grid()
    {
        auto form = std::make_shared<GridPane>();
        form->setHgap(8);
        form->setVgap(8);
        form->setPadding(Insets(10));
        auto labels = std::make_shared<ColumnConstraints>(), fields = std::make_shared<ColumnConstraints>();
        labels->setHalignment(geometry::HPos::RIGHT);
        fields->setHgrow(Priority::ALWAYS);
        form->getColumnConstraints().addAll(labels, fields);
        int row = 0;
        for (const char* name : {"First name", "Last name", "Town"})
        {
            form->add(std::make_shared<Label>(name), 0, row);
            form->add(std::make_shared<TextField>(), 1, row++);
        }
        auto wide = growing("This cell spans two columns", "slateblue");
        GridPane::setVgrow(wide, Priority::ALWAYS);
        form->add(wide, 0, row++, 2, 1);
        auto save = std::make_shared<Button>("Save");
        GridPane::setHalignment(save, geometry::HPos::RIGHT);
        form->add(save, 1, row);
        return form;
    }
    static scene::NodePtr border()
    {
        auto pane = std::make_shared<BorderPane>();
        pane->setTop(growing("top", "steelblue"));
        pane->setBottom(growing("bottom", "steelblue"));
        pane->setLeft(growing("left", "seagreen"));
        pane->setRight(growing("right", "seagreen"));
        pane->setCenter(growing("center", "indianred"));
        BorderPane::setMargin(pane->getCenter(), Insets(6));
        return pane;
    }
    static scene::NodePtr flow()
    {
        auto words = std::make_shared<FlowPane>(6, 6);
        for (const char* word : {"A", "FlowPane", "puts", "its", "children", "one", "after", "the", "other", "and", "wraps", "when", "the", "line", "is", "full"})
            words->getChildren().add(box(word, "steelblue"));
        auto tiles = std::make_shared<TilePane>(6, 6);
        for (int i = 1; i <= 12; ++i)
            tiles->getChildren().add(growing(i == 7 ? "widest tile" : std::to_string(i), "seagreen"));
        auto both = std::make_shared<VBox>(16);
        both->setPadding(Insets(10));
        both->getChildren().addAll(words, tiles);
        return both;
    }
    static scene::NodePtr anchors()
    {
        auto pane = std::make_shared<AnchorPane>();
        auto stack = std::make_shared<StackPane>();
        auto badge = box("StackPane.alignment", "slateblue");
        StackPane::setAlignment(badge, Pos::TOP_RIGHT);
        stack->getChildren().addAll(growing("anchored to all four sides", "indianred"), badge);
        AnchorPane::setTopAnchor(stack, 10.0);
        AnchorPane::setLeftAnchor(stack, 10.0);
        AnchorPane::setRightAnchor(stack, 10.0);
        AnchorPane::setBottomAnchor(stack, 60.0);
        auto ok = std::make_shared<Button>("bottom right");
        AnchorPane::setRightAnchor(ok, 10.0);
        AnchorPane::setBottomAnchor(ok, 15.0);
        pane->getChildren().addAll(stack, ok);
        return pane;
    }
};

int main(int argc, char** argv) { return application::Application::launch<Layouts>(argc, argv); }
