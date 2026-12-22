// SPDX-License-Identifier: MIT
// Sketch.java in this directory, ported to CNAUI. The statements are in the same order as in the original, so the
// two files can be read next to each other. docs/development/porting.md explains the differences.
#include <algorithm>
#include <any>
#include <array>
#include <cmath>

#include <CNAUI/animation/Animation.hpp>
#include <CNAUI/animation/KeyFrame.hpp>
#include <CNAUI/animation/KeyValue.hpp>
#include <CNAUI/animation/Timeline.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/property/ObjectProperty.hpp>
#include <CNAUI/beans/property/SimpleObjectProperty.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/collections/ListChangeListener.hpp>
#include <CNAUI/collections/ObservableList.hpp>
#include <CNAUI/geometry/Insets.hpp>
#include <CNAUI/geometry/Orientation.hpp>
#include <CNAUI/geometry/Point2D.hpp>
#include <CNAUI/scene/Cursor.hpp>
#include <CNAUI/scene/Node.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/ColorPicker.hpp>
#include <CNAUI/scene/control/ContextMenu.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/ListCell.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/MenuItem.hpp>
#include <CNAUI/scene/control/Separator.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/SplitPane.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>
#include <CNAUI/scene/control/ToggleGroup.hpp>
#include <CNAUI/scene/control/ToolBar.hpp>
#include <CNAUI/scene/control/Tooltip.hpp>
#include <CNAUI/scene/input/KeyCode.hpp>
#include <CNAUI/scene/input/MouseButton.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Line.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/shape/Shape.hpp>
#include <CNAUI/stage/Stage.hpp>
#include <CNAUI/util/Duration.hpp>

using namespace cnaui::animation;
using namespace cnaui::application;
using namespace cnaui::beans::binding;
using namespace cnaui::beans::property;
using namespace cnaui::collections;
using namespace cnaui::geometry;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::input;
using namespace cnaui::scene::layout;
using namespace cnaui::scene::paint;
using namespace cnaui::scene::shape;
using namespace cnaui::stage;
using namespace cnaui::util;

class Sketch : public Application
{
    enum class Tool { SELECT, RECTANGLE, CIRCLE, LINE };
    // An enum of C++ knows neither its values nor their names.
    static constexpr std::array<std::pair<Tool, const char*>, 4> TOOLS{{{Tool::SELECT, "Select"}, {Tool::RECTANGLE, "Rectangle"}, {Tool::CIRCLE, "Circle"}, {Tool::LINE, "Line"}}};
    using ShapePtr = std::shared_ptr<Shape>;

    std::shared_ptr<ObservableList<ShapePtr>> shapes = FXCollections::observableArrayList<ShapePtr>();
    SimpleObjectProperty<ShapePtr> selected;
    std::shared_ptr<Pane> canvas = std::make_shared<Pane>();
    std::shared_ptr<ColorPicker> color = std::make_shared<ColorPicker>(Color::CORNFLOWERBLUE);
    std::shared_ptr<Slider> width = std::make_shared<Slider>(1, 12, 3);
    Tool tool = Tool::RECTANGLE;
    std::optional<Point2D> startPoint; // "start" is the method below; Java keeps fields and methods apart
    ShapePtr drawn;
    std::shared_ptr<Timeline> pulse;

public:
    void start(Stage& stage) override
    {
        // Tools: exactly one is on.
        auto tools = std::make_shared<ToggleGroup>();
        auto toolBar = std::make_shared<ToolBar>();
        for (const auto& [each, name] : TOOLS)
        {
            auto button = std::make_shared<ToggleButton>(name);
            button->setToggleGroup(tools);
            button->setUserData(each);
            button->setSelected(each == tool);
            button->setTooltip(std::make_shared<Tooltip>("Tool: " + button->getText()));
            toolBar->getItems().add(button);
        }
        tools->selectedToggleProperty().addListener([this](const auto&, const auto& old, const auto& toggle) {
            if (toggle == nullptr)
                old->setSelected(true); // one stays on
            else
                tool = std::any_cast<Tool>(toggle->getUserData());
            canvas->setCursor(tool == Tool::SELECT ? Cursor::DEFAULT : Cursor::CROSSHAIR);
        });
        width->setShowTickMarks(true);
        width->setMajorTickUnit(1);
        width->setPrefWidth(120);
        auto widthLabel = std::make_shared<Label>();
        widthLabel->textProperty().bind(Bindings::format("%.0f px", width->valueProperty()));
        auto clear = std::make_shared<Button>("Clear");
        clear->disableProperty().bind(Bindings::isEmpty(*shapes));
        clear->setOnAction([this] { shapes->clear(); });
        toolBar->getItems().addAll(std::make_shared<Separator>(Orientation::VERTICAL), color, width, widthLabel, std::make_shared<Separator>(Orientation::VERTICAL), clear);

        // The canvas shows the shapes of the list, in its order.
        canvas->setStyle("-fx-background-color: white;");
        canvas->setCursor(Cursor::CROSSHAIR);
        shapes->addListener([this](ListChangeListener<ShapePtr>::Change&) {
            canvas->getChildren().setAll(std::vector<NodePtr>(shapes->begin(), shapes->end()));
            if (!shapes->contains(selected.get()))
                selected.set(nullptr);
        });
        canvas->setOnMousePressed([this](MouseEvent& event) {
            if (event.getButton() != MouseButton::PRIMARY)
                return;
            startPoint = Point2D(event.getX(), event.getY());
            if (tool == Tool::SELECT)
            {
                Node* hit = event.getPickResult().getIntersectedNode();
                selected.set(dynamic_cast<Shape*>(hit) != nullptr ? std::static_pointer_cast<Shape>(hit->shared_from_this()) : nullptr);
                return;
            }
            switch (tool)
            {
            case Tool::RECTANGLE: drawn = std::make_shared<Rectangle>(startPoint->getX(), startPoint->getY(), 0, 0); break;
            case Tool::CIRCLE: drawn = std::make_shared<Circle>(startPoint->getX(), startPoint->getY(), 0); break;
            default: drawn = std::make_shared<Line>(startPoint->getX(), startPoint->getY(), startPoint->getX(), startPoint->getY()); break;
            }
            drawn->setStroke(color->getValue());
            drawn->setStrokeWidth(width->getValue());
            drawn->setFill(std::dynamic_pointer_cast<Line>(drawn) ? Paint() : color->getValue().deriveColor(0, 1, 1, 0.3));
            shapes->add(drawn);
        });
        canvas->setOnMouseDragged([this](MouseEvent& event) {
            if (!startPoint)
                return;
            double x = event.getX(), y = event.getY();
            if (tool == Tool::SELECT && selected.get() != nullptr)
            {
                selected.get()->setTranslateX(selected.get()->getTranslateX() + x - startPoint->getX());
                selected.get()->setTranslateY(selected.get()->getTranslateY() + y - startPoint->getY());
                startPoint = Point2D(x, y);
            }
            else if (auto rectangle = std::dynamic_pointer_cast<Rectangle>(drawn))
            {
                rectangle->setX(std::min(x, startPoint->getX()));
                rectangle->setY(std::min(y, startPoint->getY()));
                rectangle->setWidth(std::abs(x - startPoint->getX()));
                rectangle->setHeight(std::abs(y - startPoint->getY()));
            }
            else if (auto circle = std::dynamic_pointer_cast<Circle>(drawn))
                circle->setRadius(startPoint->distance(x, y));
            else if (auto line = std::dynamic_pointer_cast<Line>(drawn))
            {
                line->setEndX(x);
                line->setEndY(y);
            }
        });
        canvas->setOnMouseReleased([this] {
            if (drawn != nullptr)
                selected.set(drawn);
            drawn = nullptr;
            startPoint.reset();
        });

        // The list names the shapes; its selection and the selected shape follow each other.
        auto list = std::make_shared<ListView<ShapePtr>>(shapes);
        class ShapeCell : public ListCell<ShapePtr>
        {
        protected:
            void updateItem(const ShapePtr& item, bool empty) override
            {
                ListCell::updateItem(item, empty);
                if (empty || item == nullptr)
                {
                    setText("");
                    setGraphic(nullptr);
                }
                else
                {
                    setText(nameOf(*item) + " " + std::to_string(getIndex() + 1));
                    auto swatch = std::make_shared<Rectangle>(12, 12);
                    swatch->fillProperty().bind(item->strokeProperty());
                    setGraphic(swatch);
                }
            }
        };
        list->setCellFactory([](auto&) { return std::make_shared<ShapeCell>(); });
        list->getSelectionModel()->selectedItemProperty().addListener([this](const auto&, const ShapePtr&, const ShapePtr& item) { selected.set(item); });
        auto deleteItem = std::make_shared<MenuItem>("Delete"); // "delete" is a keyword of C++
        deleteItem->setOnAction([this] { shapes->remove(selected.get()); });
        auto toFront = std::make_shared<MenuItem>("Bring to front");
        toFront->setOnAction([this] {
            ShapePtr shape = selected.get();
            shapes->remove(shape);
            shapes->add(shape);
            selected.set(shape);
        });
        list->setContextMenu(std::make_shared<ContextMenu>(toFront, deleteItem));

        // The selected shape pulses.
        selected.addListener([this, list = list.get()](const auto&, const ShapePtr& old, const ShapePtr& shape) {
            if (pulse != nullptr)
                pulse->stop();
            if (old != nullptr)
                old->setOpacity(1);
            list->getSelectionModel()->select(shape);
            if (shape == nullptr)
                return;
            pulse = std::make_shared<Timeline>(KeyFrame(Duration::ZERO, KeyValue(shape->opacityProperty(), 1.0)),
                                               KeyFrame(Duration::millis(500), KeyValue(shape->opacityProperty(), 0.4)));
            pulse->setAutoReverse(true);
            pulse->setCycleCount(Animation::INDEFINITE);
            pulse->play();
        });

        auto status = std::make_shared<Label>();
        status->setPadding(Insets(3, 8, 3, 8));
        status->textProperty().bind(Bindings::when(selected.isNull()).then("Nothing selected").otherwise("Delete removes the selected shape")
                                        ->concat(Bindings::size(*shapes)->asString(" - %d shapes")));

        auto split = std::make_shared<SplitPane>(canvas, list);
        split->setDividerPositions(0.75);
        auto root = std::make_shared<BorderPane>(split, toolBar, nullptr, status, nullptr);
        auto scene = std::make_shared<Scene>(root, 800, 480);
        scene->setOnKeyPressed([this](KeyEvent& event) {
            if (event.getCode() == KeyCode::DELETE && selected.get() != nullptr)
                shapes->remove(selected.get());
            else if (event.getCode() == KeyCode::ESCAPE)
                selected.set(nullptr);
        });
        stage.setTitle("Sketch");
        stage.setScene(scene);
        stage.show();
    }

private:
    // In place of getClass().getSimpleName().
    static std::string nameOf(const Shape& shape)
    {
        return dynamic_cast<const Rectangle*>(&shape) != nullptr ? "Rectangle" : dynamic_cast<const Circle*>(&shape) != nullptr ? "Circle" : "Line";
    }
};

int main(int argc, char** argv)
{
    return Application::launch<Sketch>(argc, argv);
}
