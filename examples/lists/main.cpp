// SPDX-License-Identifier: MIT
// A list with cells of its own, and the controls that choose one value.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/ComboBox.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/Spinner.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/shape/Circle.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using collections::FXCollections;

struct Planet
{
    std::string name;
    double radius = 0;
    std::string color;
    bool operator==(const Planet&) const = default;
};

class PlanetCell : public ListCell<Planet>
{
protected:
    void updateItem(const Planet& planet, bool empty) override
    {
        ListCell::updateItem(planet, empty);
        setText(empty ? "" : planet.name);
        setGraphic(empty ? nullptr : std::make_shared<scene::shape::Circle>(std::sqrt(planet.radius) / 25, scene::paint::Color::web(planet.color)));
        setGraphicTextGap(10);
    }
};

class Lists : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto planets = std::make_shared<ListView<Planet>>(FXCollections::observableArrayList<Planet>(
            Planet{"Mercury", 2440, "#9a9a9a"}, Planet{"Venus", 6052, "#d9b36c"}, Planet{"Earth", 6371, "#3f7fd0"}, Planet{"Mars", 3390, "#c1542d"},
            Planet{"Jupiter", 69911, "#c99b72"}, Planet{"Saturn", 58232, "#e0c68a"}, Planet{"Uranus", 25362, "#8fd3dc"}, Planet{"Neptune", 24622, "#3b5fc4"}));
        planets->setCellFactory([](ListView<Planet>&) { return std::make_shared<PlanetCell>(); });
        planets->getSelectionModel()->setSelectionMode(SelectionMode::MULTIPLE);
        planets->setPrefWidth(180);

        auto numbers = std::make_shared<ListView<int>>();
        std::vector<int> many(1000000);
        for (int i = 0; i < 1000000; ++i)
            many[static_cast<std::size_t>(i)] = i;
        numbers->getItems().setAll(std::move(many));
        numbers->setPrefWidth(110);

        auto font = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("Serif", "Sans", "Monospaced"));
        font->setPromptText("Font");
        auto size = std::make_shared<ComboBox<int>>(FXCollections::observableArrayList<int>(8, 10, 12, 14, 18, 24, 36));
        size->setEditable(true);
        size->setValue(12);
        size->getEditor()->setPrefColumnCount(4);
        auto unit = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("Pixels", "Points", "Millimetres"));
        unit->setValue("Points");
        auto count = std::make_shared<Spinner<int>>(0, 100, 5);
        count->setEditable(true);
        count->getEditor()->setPrefColumnCount(5);

        auto form = std::make_shared<GridPane>();
        form->setHgap(8);
        form->setVgap(8);
        form->addRow(0, std::make_shared<Label>("Font"), font);
        form->addRow(1, std::make_shared<Label>("Size"), size);
        form->addRow(2, std::make_shared<Label>("Unit"), unit);
        form->addRow(3, std::make_shared<Label>("Copies"), count);

        auto root = std::make_shared<HBox>(12, planets, numbers, form);
        root->setPadding(geometry::Insets(12));
        stage.setScene(std::make_shared<scene::Scene>(root, 540, 260));
        stage.setTitle("Lists");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<Lists>(argc, argv); }
