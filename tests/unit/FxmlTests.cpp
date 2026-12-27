// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>

#include "CNAUI/animation/SequentialTransition.hpp"
#include "CNAUI/fxml/ControlTypes.hpp"
#include "CNAUI/fxml/FXMLLoader.hpp"
#include "CNAUI/fxml/Initializable.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/cell/PropertyValueFactory.hpp"
#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/chart/BarChart.hpp"
#include "CNAUI/scene/chart/LineChart.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/LightBase.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/SubScene.hpp"
#include "CNAUI/scene/paint/PhongMaterial.hpp"
#include "CNAUI/scene/shape/Box.hpp"
#include "CNAUI/scene/shape/Cylinder.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Sphere.hpp"
#include "CNAUI/scene/transform/Rotate.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using cnaui::beans::property::Property;
using cnaui::fxml::FXMLLoader;
using cnaui::fxml::LoadException;
using cnaui::reflect::TypeRegistry;
using cnaui::util::ResourceBundle;

namespace
{
    const std::string IMPORTS = R"(<?xml version="1.0" encoding="UTF-8"?>
<?import javafx.scene.*?>
<?import javafx.scene.control.*?>
<?import javafx.scene.control.cell.PropertyValueFactory?>
<?import javafx.scene.layout.*?>
<?import javafx.scene.paint.*?>
<?import javafx.scene.shape.*?>
<?import javafx.scene.text.*?>
<?import javafx.scene.chart.*?>
<?import javafx.scene.effect.*?>
<?import javafx.animation.*?>
<?import javafx.geometry.Insets?>
<?import javafx.collections.FXCollections?>
<?import java.lang.*?>
<?import java.net.URL?>
)";

    struct Person
    {
        Person(std::string n, int a) : name(this, "name", std::move(n)), age(this, "age", a) {}
        Property<std::string>& nameProperty() { return name; }
        [[nodiscard]] int getAge() const { return age.get(); }
        Property<std::string> name;
        Property<int> age;
    };
    using PersonPtr = std::shared_ptr<Person>;

    struct Controller
    {
        std::shared_ptr<TextField> nameField;
        std::shared_ptr<TableView<PersonPtr>> table;
        std::shared_ptr<TableColumn<PersonPtr, int>> ageColumn;
        std::weak_ptr<VBox> box;
        int initialized = 0;
        std::string log;
        void initialize() { initialized = nameField ? 1 : -1; }
        void greet(cnaui::event::ActionEvent& event) { log += event.getSource() != nullptr ? "greet " + std::string(nameField->getText()) + " " : "?"; }
        void simple() { log += "simple "; }
        static int alive;
        Controller() { ++alive; }
        ~Controller() { --alive; }
    };
    int Controller::alive = 0;

    struct Knowing final : cnaui::fxml::Initializable
    {
        std::string where;
        void initialize(const std::string& location, const std::shared_ptr<ResourceBundle>&) override { where = location; }
    };

    const bool described = [] {
        TypeRegistry::add<Person>("app.Person").property("name", &Person::nameProperty).value("age", &Person::getAge);
        TypeRegistry::add<Controller>("app.Controller")
            .field("nameField", &Controller::nameField)
            .field("table", &Controller::table)
            .field("ageColumn", &Controller::ageColumn)
            .field("box", &Controller::box)
            .method("initialize", &Controller::initialize)
            .method("greet", &Controller::greet)
            .method("simple", &Controller::simple);
        TypeRegistry::add<Knowing>("app.Knowing").base<cnaui::fxml::Initializable>();
        return true;
    }();
}

class Fxml : public cnaui::test::UiTest
{
protected:
    template <typename T>
    std::shared_ptr<T> parse(const std::string& body)
    {
        std::istringstream input(IMPORTS + body);
        return loader->load<T>(input);
    }
    std::string errorOf(const std::string& body)
    {
        try
        {
            FXMLLoader fresh;
            std::istringstream input(IMPORTS + body);
            fresh.load(input);
        }
        catch (const LoadException& error)
        {
            return error.what();
        }
        return "no error";
    }
    std::optional<FXMLLoader> loader{std::in_place};
};

TEST_F(Fxml, PropertiesAndLayout)
{
    const auto root = parse<BorderPane>(R"(
<BorderPane xmlns="http://javafx.com/javafx/21" xmlns:fx="http://javafx.com/fxml/1" prefWidth="300" maxHeight="-Infinity" styleClass="a, b">
    <!-- a comment -->
    <padding><Insets top="1" right="2" bottom="3" left="4"/></padding>
    <center>
        <GridPane hgap="5" alignment="CENTER_LEFT">
            <columnConstraints><ColumnConstraints percentWidth="50" hgrow="ALWAYS"/><ColumnConstraints/></columnConstraints>
            <Label text="A &amp; B &#x10D;" GridPane.columnIndex="1" GridPane.rowIndex="2"/>
            <Label fx:id="second"><text>two   words</text><GridPane.margin><Insets topRightBottomLeft="7"/></GridPane.margin></Label>
        </GridPane>
    </center>
    <bottom>
        <HBox spacing="3"><Button text="\@home" disable="true" BorderPane.alignment="CENTER"><font><Font name="System Bold" size="20"/></font></Button></HBox>
    </bottom>
    <top>
        <Rectangle width="10" height="1e1" fill="#ff0000" stroke="BLUE" strokeType="INSIDE"/>
    </top>
</BorderPane>)");
    EXPECT_EQ(root->getPrefWidth(), 300);
    EXPECT_EQ(root->getMaxHeight(), Region::USE_PREF_SIZE);
    EXPECT_EQ(root->getStyleClass().asVector(), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(root->getPadding(), cnaui::geometry::Insets(1, 2, 3, 4));
    const auto grid = std::dynamic_pointer_cast<GridPane>(root->getCenter());
    ASSERT_NE(grid, nullptr);
    EXPECT_EQ(grid->getAlignment(), cnaui::geometry::Pos::CENTER_LEFT);
    EXPECT_EQ(grid->getColumnConstraints().size(), 2);
    EXPECT_EQ(grid->getColumnConstraints().get(0)->getPercentWidth(), 50);
    const auto label = std::dynamic_pointer_cast<Label>(grid->getChildren().get(0));
    EXPECT_EQ(label->getText(), "A & B \u010D");
    EXPECT_EQ(GridPane::getColumnIndex(label), 1);
    EXPECT_EQ(GridPane::getRowIndex(label), 2);
    const auto second = std::dynamic_pointer_cast<Label>(grid->getChildren().get(1));
    EXPECT_EQ(second->getText(), "two words");
    EXPECT_EQ(second->getId(), "second");
    EXPECT_EQ(GridPane::getMargin(second), cnaui::geometry::Insets(7));
    EXPECT_NE(loader->getNamespace().get("second"), nullptr);
    const auto button = std::dynamic_pointer_cast<Button>(root->lookup(".button"));
    EXPECT_EQ(button->getText(), "@home");
    EXPECT_TRUE(button->isDisable());
    EXPECT_EQ(button->getFont().getSize(), 20);
    EXPECT_EQ(button->getFont().getWeight(), cnaui::scene::text::FontWeight::BOLD);
    const auto rectangle = std::dynamic_pointer_cast<shape::Rectangle>(root->getTop());
    EXPECT_EQ(rectangle->getFill(), paint::Paint(paint::Color::RED));
    EXPECT_EQ(rectangle->getStrokeType(), shape::StrokeType::INSIDE);
}

TEST_F(Fxml, ControlsAndValues)
{
    const auto root = parse<VBox>(R"(
<VBox xmlns:fx="http://javafx.com/fxml/1">
    <fx:define><ToggleGroup fx:id="group"/><String fx:id="hello" fx:value="Hello"/></fx:define>
    <RadioButton text="$hello" toggleGroup="$group" selected="true"/>
    <RadioButton toggleGroup="$group">Second</RadioButton>
    <ComboBox value="b"><items><FXCollections fx:factory="observableArrayList"><String fx:value="a"/><String>b</String></FXCollections></items></ComboBox>
    <TabPane><Tab text="One"><Label text="in"/></Tab><tabs><Tab text="Two"/></tabs></TabPane>
    <Path><elements><MoveTo x="1" y="2"/><LineTo x="3" y="4"/><ClosePath/></elements></Path>
    <Region minWidth="5"><maxWidth><Region fx:constant="USE_PREF_SIZE"/></maxWidth></Region>
    <Rectangle><fill><LinearGradient endX="0"><stops><Stop color="RED"/><Stop offset="1"><color><Color red="1" green="1" blue="0"/></color></Stop></stops></LinearGradient></fill></Rectangle>
    <Polygon points="0, 0, 10, 0, 5, 8"/>
    <SplitPane dividerPositions="0.25, 0.5"><Label/><Label/><Label/></SplitPane>
    <TreeView><TreeItem value="top" expanded="true"><children><TreeItem value="leaf"/></children></TreeItem></TreeView>
    <Spinner min="1" max="9" initialValue="4"/>
</VBox>)");
    const auto at = [&](int i) { return root->getChildren().get(i); };
    const auto radio = std::dynamic_pointer_cast<RadioButton>(at(0));
    EXPECT_EQ(radio->getText(), "Hello");
    EXPECT_EQ(radio->getToggleGroup(), std::dynamic_pointer_cast<RadioButton>(at(1))->getToggleGroup());
    EXPECT_EQ(std::dynamic_pointer_cast<RadioButton>(at(1))->getText(), "Second");
    const auto combo = std::dynamic_pointer_cast<ComboBox<std::string>>(at(2));
    EXPECT_EQ(combo->getItems().asVector(), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(combo->getValue(), "b");
    const auto tabs = std::dynamic_pointer_cast<TabPane>(at(3));
    ASSERT_EQ(tabs->getTabs().size(), 2);
    EXPECT_NE(std::dynamic_pointer_cast<Label>(tabs->getTabs().get(0)->getContent()), nullptr);
    EXPECT_EQ(std::dynamic_pointer_cast<shape::Path>(at(4))->getElements().size(), 3);
    EXPECT_EQ(std::dynamic_pointer_cast<Region>(at(5))->getMaxWidth(), Region::USE_PREF_SIZE);
    const auto* gradient = std::dynamic_pointer_cast<shape::Rectangle>(at(6))->getFill().asLinearGradient();
    ASSERT_NE(gradient, nullptr);
    EXPECT_EQ(gradient->getEndY(), 1);
    EXPECT_EQ(gradient->getStops().back().getColor(), paint::Color(1, 1, 0));
    const auto split = std::dynamic_pointer_cast<SplitPane>(at(8));
    EXPECT_EQ(split->getDividerPositions().size(), 2U);
    const auto tree = std::dynamic_pointer_cast<TreeView<std::string>>(at(9));
    EXPECT_EQ(tree->getRoot()->getChildren().get(0)->getValue(), "leaf");
    EXPECT_EQ(std::dynamic_pointer_cast<Spinner<int>>(at(10))->getValue(), 4);
}

TEST_F(Fxml, ControllersAndTables)
{
    ASSERT_TRUE(described);
    auto root = parse<VBox>(R"(
<VBox xmlns:fx="http://javafx.com/fxml/1" fx:id="box" fx:controller="app.Controller">
    <TextField fx:id="nameField" text="Ada"/>
    <Button fx:id="button" text="Greet" onAction="#greet"/>
    <Button onAction="#simple"/>
    <TableView fx:id="table">
        <columns>
            <TableColumn text="Name"><cellValueFactory><PropertyValueFactory property="name"/></cellValueFactory></TableColumn>
            <TableColumn fx:id="ageColumn" text="Age"><cellValueFactory><PropertyValueFactory property="age"/></cellValueFactory></TableColumn>
        </columns>
    </TableView>
</VBox>)");
    auto controller = loader->getController<Controller>();
    ASSERT_NE(controller, nullptr);
    EXPECT_EQ(controller->initialized, 1);
    EXPECT_EQ(controller->box.lock(), root);
    show(root, 400, 300);
    std::dynamic_pointer_cast<Button>(root->getChildren().get(1))->fire();
    std::dynamic_pointer_cast<Button>(root->getChildren().get(2))->fire();
    EXPECT_EQ(controller->log, "greet Ada simple ");
    const auto person = std::make_shared<Person>("Grace", 85);
    controller->table->getItems().add(person);
    const auto name = std::dynamic_pointer_cast<TableColumn<PersonPtr, std::string>>(controller->table->getColumns().get(0));
    ASSERT_NE(name, nullptr);
    EXPECT_EQ(name->getCellObservableValue(0).getValue(), "Grace");
    EXPECT_EQ(controller->ageColumn->getCellObservableValue(0).getValue(), 85);
    person->name.set("Hopper");
    frame();
    EXPECT_NE(root->lookup(".table-cell"), nullptr);
    EXPECT_EQ(std::dynamic_pointer_cast<Labeled>(root->lookup(".table-cell"))->getText(), "Hopper");
    // The root owns the controller, and nothing keeps the two alive.
    controller.reset();
    loader.reset();
    EXPECT_EQ(Controller::alive, 1);
    root->getChildren().get(0)->requestFocus();
    stage.setScene(nullptr);
    scene.reset();
    root.reset();
    EXPECT_EQ(Controller::alive, 0);
}

TEST_F(Fxml, Expressions)
{
    loader->getNamespace().put("factor", 3);
    const auto root = parse<VBox>(R"(
<VBox xmlns:fx="http://javafx.com/fxml/1">
    <Label text="${'Value: ' + slider.value * factor}" visible="${slider.value &gt; 10 &amp;&amp; !box.selected}"/>
    <Slider fx:id="slider" max="100" value="20"/>
    <CheckBox fx:id="box"/>
    <Label text="$slider.max"/>
    <Label text="${1 + 2 * (7 - 3) / 2}"/>
</VBox>)");
    const auto label = std::dynamic_pointer_cast<Label>(root->getChildren().get(0));
    const auto slider = std::dynamic_pointer_cast<Slider>(root->getChildren().get(1));
    EXPECT_EQ(label->getText(), "Value: 60.0");
    EXPECT_TRUE(label->isVisible());
    slider->setValue(5.5);
    EXPECT_EQ(label->getText(), "Value: 16.5");
    EXPECT_FALSE(label->isVisible());
    slider->setValue(50);
    EXPECT_TRUE(label->isVisible());
    std::dynamic_pointer_cast<CheckBox>(root->getChildren().get(2))->setSelected(true);
    EXPECT_FALSE(label->isVisible());
    EXPECT_EQ(std::dynamic_pointer_cast<Label>(root->getChildren().get(3))->getText(), "100.0");
    EXPECT_EQ(std::dynamic_pointer_cast<Label>(root->getChildren().get(4))->getText(), "5");
}

TEST_F(Fxml, ExpressionsAboutTexts)
{
    const auto root = parse<VBox>(R"(
<VBox xmlns:fx="http://javafx.com/fxml/1">
    <TextField fx:id="name"/><TextField fx:id="email"/>
    <Button disable="${name.text.empty || email.text.empty}"/>
</VBox>)");
    const auto field = [&](int i) { return std::dynamic_pointer_cast<TextField>(root->getChildren().get(i)); };
    const auto button = root->getChildren().get(2);
    EXPECT_TRUE(button->isDisable());
    field(0)->setText("a");
    EXPECT_TRUE(button->isDisable());
    field(1)->setText("b");
    EXPECT_FALSE(button->isDisable());
    field(0)->setText("");
    EXPECT_TRUE(button->isDisable());
}

TEST_F(Fxml, FilesResourcesAndRoot)
{
    const auto folder = std::filesystem::path(::testing::TempDir()) / "cnaui-fxml-test";
    std::filesystem::create_directories(folder);
    const auto write = [&](const char* name, const std::string& content) { std::ofstream(folder / name) << content; };
    write("inner.fxml", IMPORTS + R"(<HBox xmlns:fx="http://javafx.com/fxml/1" fx:controller="app.Knowing"><Label text="%title"/></HBox>)");
    write("outer.fxml", IMPORTS + R"(<VBox xmlns:fx="http://javafx.com/fxml/1" stylesheets="@look.css"><fx:include fx:id="part" source="inner.fxml" VBox.vgrow="ALWAYS"/></VBox>)");
    write("loop.fxml", IMPORTS + R"(<VBox><fx:include source="loop.fxml"/></VBox>)");
    write("texts.properties", "# comment\ntitle = P\\u0159\\u00edli\\u0161 \\\n   long\nother:x\n");
    const auto resources = ResourceBundle::getBundle((folder / "texts.properties").string());
    EXPECT_EQ(resources->getString("other"), "x");
    EXPECT_THROW((void)resources->getString("none"), std::out_of_range);

    FXMLLoader outer((folder / "outer.fxml").string(), resources);
    const auto root = outer.load<VBox>();
    EXPECT_EQ(root->getStylesheets().get(0), (folder / "look.css").string());
    const auto part = std::dynamic_pointer_cast<HBox>(root->getChildren().get(0));
    EXPECT_EQ(part->getId(), "part");
    EXPECT_EQ(VBox::getVgrow(part), Priority::ALWAYS);
    EXPECT_EQ(std::dynamic_pointer_cast<Label>(part->getChildren().get(0))->getText(), "P\u0159\u00edli\u0161 long");
    const auto controller = std::any_cast<cnaui::reflect::Object>(*outer.getNamespace().get("partController")).as<Knowing>();
    ASSERT_NE(controller, nullptr);
    EXPECT_EQ(controller->where, (folder / "inner.fxml").string());
    EXPECT_THROW(FXMLLoader::load((folder / "loop.fxml").string()), LoadException);
    EXPECT_THROW(FXMLLoader::load((folder / "none.fxml").string()), LoadException);
    std::filesystem::remove_all(folder);

    auto own = std::make_shared<VBox>();
    loader->setRoot(own);
    EXPECT_EQ(parse<VBox>(R"(<fx:root type="VBox" spacing="4" xmlns:fx="http://javafx.com/fxml/1"><Label/></fx:root>)"), own);
    EXPECT_EQ(own->getSpacing(), 4);
    EXPECT_EQ(own->getChildren().size(), 1);

    FXMLLoader animations;
    std::istringstream input(IMPORTS + R"(<SequentialTransition><children><PauseTransition duration="2s"/><FadeTransition duration="500ms" toValue="0"/></children></SequentialTransition>)");
    EXPECT_EQ(animations.load<cnaui::animation::SequentialTransition>(input)->getCycleDuration(), cnaui::util::Duration::millis(2500));
}

TEST_F(Fxml, Errors)
{
    const auto has = [](const std::string& text, const std::string& part) { return text.find(part) != std::string::npos ? std::string("ok") : text; };
    EXPECT_EQ(has(errorOf("<VBox>\n<Labl/></VBox>"), "FXML:17: <Labl>"), "ok");
    EXPECT_EQ(has(errorOf("<VBox txt=\"1\"/>"), "no property \"txt\""), "ok");
    EXPECT_EQ(has(errorOf("<VBox spacing=\"wide\"/>"), "not a number"), "ok");
    EXPECT_EQ(has(errorOf("<VBox alignment=\"MIDDLE\"/>"), "not an enumerator"), "ok");
    EXPECT_EQ(has(errorOf("<Button onAction=\"#go\"/>"), "No controller specified."), "ok");
    EXPECT_EQ(has(errorOf("<Button onAction=\"alert(1)\"/>"), "Error resolving onAction='alert(1)'"), "ok");
    EXPECT_EQ(has(errorOf("<VBox><Insets/></VBox>"), "Cannot convert"), "ok");
    EXPECT_EQ(has(errorOf("<VBox><Label></VBox>"), "</Label> is expected"), "ok");
    EXPECT_EQ(has(errorOf("<Label text=\"$nobody\"/>"), "no \"nobody\""), "ok");
    EXPECT_EQ(has(errorOf("<Label text=\"${1 +}\"/>"), "not an expression"), "ok");
    EXPECT_EQ(has(errorOf("<VBox xmlns:fx=\"x\"><TextField fx:id=\"n\"/><Label text=\"${n.text.size}\"/></VBox>"), "without a property \"size\""), "ok");
    EXPECT_EQ(has(errorOf("<Label text=\"%key\"/>"), "no resources"), "ok");
    EXPECT_EQ(has(errorOf("<TableView/>"), "TableView"), "ok");
    EXPECT_EQ(has(errorOf("<Label text=\"&nbsp;\"/>"), "nbsp"), "ok");
    EXPECT_EQ(has(errorOf(""), "no element"), "ok");
    std::istringstream input(IMPORTS + "<VBox/>");
    EXPECT_THROW(loader->load<HBox>(input), LoadException);
}

TEST_F(Fxml, ShapesAndTransformsOfRegions)
{
    FXMLLoader own;
    std::istringstream text(IMPORTS + R"(<?import javafx.scene.transform.*?>
<Region>
    <shape><SVGPath content="M0 0 H10 V10 Z"/></shape>
    <transforms><Affine tx="5" myy="2"/><Shear x="1" pivotY="3"/></transforms>
</Region>)");
    const auto region = own.load<Region>(text);
    ASSERT_NE(region->getShape(), nullptr);
    EXPECT_EQ(region->getTransforms().get(0)->getTx(), 5);
    EXPECT_EQ(region->getTransforms().get(0)->getMyy(), 2);
    EXPECT_EQ(region->getTransforms().get(1)->getTx(), -3);
}

TEST_F(Fxml, Charts)
{
    using namespace cnaui::scene::chart;
    const auto bars = parse<BarChart<std::string, double>>(R"(
<BarChart xmlns:fx="http://javafx.com/fxml/1" title="Sales" barGap="7" legendVisible="false">
    <xAxis><CategoryAxis label="Month"/></xAxis>
    <yAxis><NumberAxis label="Count" upperBound="50" autoRanging="false"/></yAxis>
    <data>
        <FXCollections fx:factory="observableArrayList">
            <XYChart.Series name="2020"><data><XYChart.Data XValue="May" YValue="5"/><XYChart.Data xValue="June" yValue="7.5"/></data></XYChart.Series>
        </FXCollections>
    </data>
</BarChart>)");
    ASSERT_TRUE(bars);
    EXPECT_EQ(bars->getTitle(), "Sales");
    EXPECT_EQ(bars->getBarGap(), 7);
    EXPECT_FALSE(bars->isLegendVisible());
    EXPECT_EQ(bars->getXAxis()->getLabel(), "Month");
    ASSERT_EQ(bars->getData().size(), 1);
    const auto series = bars->getData().get(0);
    EXPECT_EQ(series->getName(), "2020");
    ASSERT_EQ(series->getData().size(), 2);
    EXPECT_EQ(series->getData().get(0)->getXValue(), "May");
    EXPECT_EQ(series->getData().get(1)->getYValue(), 7.5);

    const auto line = parse<LineChart<double, double>>(R"(
<LineChart createSymbols="false"><xAxis><NumberAxis/></xAxis><yAxis><NumberAxis/></yAxis>
    <data><XYChart.Series><data><XYChart.Data XValue="1" YValue="2"/></data></XYChart.Series></data></LineChart>)");
    ASSERT_TRUE(line);
    EXPECT_FALSE(line->getCreateSymbols());
    EXPECT_EQ(line->getData().get(0)->getData().get(0)->getXValue(), 1);

    const auto pie = parse<PieChart>(R"(<PieChart startAngle="90"><data><PieChart.Data name="a" pieValue="3"/></data></PieChart>)");
    EXPECT_EQ(pie->getStartAngle(), 90);
    EXPECT_EQ(pie->getData().get(0)->getPieValue(), 3);
    EXPECT_NE(errorOf("<LineChart/>").find("needs an xAxis"), std::string::npos);
    show(std::make_shared<cnaui::scene::layout::VBox>(bars, line, pie), 500, 900);
}

TEST_F(Fxml, Effects)
{
    using namespace cnaui::scene::effect;
    const auto root = parse<VBox>(R"(
<VBox>
    <Label><effect><DropShadow radius="4" offsetX="2" color="RED"><input><GaussianBlur radius="3"/></input></DropShadow></effect></Label>
    <Label><effect><Lighting surfaceScale="2"><light><Light.Distant azimuth="45" elevation="30"/></light></Lighting></effect></Label>
    <Label><effect><Blend mode="MULTIPLY"><topInput><ColorInput width="5" height="6" paint="BLUE"/></topInput></Blend></effect></Label>
</VBox>)");
    const auto effect = [&](int i) { return root->getChildren().get(i)->getEffect(); };
    const auto shadow = std::dynamic_pointer_cast<DropShadow>(effect(0));
    ASSERT_TRUE(shadow);
    EXPECT_EQ(shadow->getOffsetX(), 2);
    EXPECT_EQ(shadow->getColor(), cnaui::scene::paint::Color::RED);
    EXPECT_TRUE(std::dynamic_pointer_cast<GaussianBlur>(shadow->getInput()));
    const auto lighting = std::dynamic_pointer_cast<Lighting>(effect(1));
    ASSERT_TRUE(lighting);
    const auto light = std::dynamic_pointer_cast<Light::Distant>(lighting->getLight());
    ASSERT_TRUE(light);
    EXPECT_EQ(light->getElevation(), 30);
    const auto blend = std::dynamic_pointer_cast<Blend>(effect(2));
    ASSERT_TRUE(blend);
    EXPECT_EQ(blend->getMode(), BlendMode::MULTIPLY);
}

// One document with many of the things that FXML can say, loaded by JavaFX 21 and here: what
// tools/javafx-probes/fxmllab/FxmlLab.java prints is what is expected.
namespace
{
    struct LabController final : cnaui::fxml::Initializable
    {
        std::weak_ptr<VBox> root; // not owned: the root owns the controller
        std::shared_ptr<Label> title;
        std::shared_ptr<TextField> field;
        std::shared_ptr<Button> button;
        std::shared_ptr<ToggleGroup> group;
        std::string log;
        void initialize(const std::string& location, const std::shared_ptr<ResourceBundle>& resources) override
        {
            log += std::string("initialize: root ") + (!root.expired() ? "true" : "false") + " title '" + (title ? title->getText() : std::string("?")) + "' group " + (group ? "true" : "false") + " resources " +
                   (resources ? "true" : "false") + " location " + (!location.empty() ? "true" : "false") + "; ";
        }
        void onEnter() { log += "enter '" + field->getText() + "'; "; }
        void onGo(cnaui::event::ActionEvent& event) { log += "go from " + dynamic_cast<Button*>(event.getSource())->getText() + "; "; }
    };
    const bool labDescribed = [] {
        TypeRegistry::add<LabController>("LabController")
            .base<cnaui::fxml::Initializable>()
            .field("root", &LabController::root)
            .field("title", &LabController::title)
            .field("field", &LabController::field)
            .field("button", &LabController::button)
            .field("group", &LabController::group)
            .method("onEnter", &LabController::onEnter)
            .method("onGo", &LabController::onGo);
        return true;
    }();
    const char* const LAB = R"FXML(<?xml version="1.0" encoding="UTF-8"?>
<?import javafx.collections.FXCollections?>
<?import javafx.geometry.Insets?>
<?import javafx.scene.control.*?>
<?import javafx.scene.layout.*?>
<?import javafx.scene.paint.Color?>
<?import javafx.scene.shape.Rectangle?>
<?import java.lang.String?>

<VBox xmlns:fx="http://javafx.com/fxml" fx:controller="LabController" fx:id="root" spacing="7" styleClass="first, second" style="-fx-background-color: white;" prefWidth="320">
    <padding>
        <Insets top="1" right="2" bottom="3" left="4"/>
    </padding>
    <fx:define>
        <ToggleGroup fx:id="group"/>
        <String fx:id="greeting" fx:value="hello"/>
        <Insets fx:id="margin" topRightBottomLeft="5"/>
    </fx:define>
    <Label fx:id="title" text="%title" VBox.vgrow="ALWAYS" maxHeight="Infinity" textFill="#336699" wrapText="true"/>
    <Label fx:id="escaped" text="\%not a key and \$not a variable"/>
    <Label fx:id="fromDefine" text="$greeting"/>
    <TextField fx:id="field" text="typed" promptText="prompt" prefColumnCount="7" onAction="#onEnter"/>
    <Label fx:id="bound" text="${field.text}"/>
    <CheckBox fx:id="check" text="Check" selected="true" mnemonicParsing="false"/>
    <Button fx:id="button" text="_Go" onAction="#onGo" disable="${!check.selected}" defaultButton="true" VBox.margin="$margin"/>
    <HBox spacing="3" alignment="CENTER_RIGHT">
        <children>
            <RadioButton fx:id="one" text="One" toggleGroup="$group" selected="true"/>
            <RadioButton fx:id="two" text="Two" toggleGroup="$group"/>
        </children>
    </HBox>
    <ComboBox fx:id="combo" value="b" visibleRowCount="4">
        <items>
            <FXCollections fx:factory="observableArrayList">
                <String fx:value="a"/>
                <String fx:value="b"/>
                <String fx:value="c"/>
            </FXCollections>
        </items>
    </ComboBox>
    <GridPane fx:id="grid" hgap="4" vgap="5">
        <columnConstraints>
            <ColumnConstraints percentWidth="40" halignment="RIGHT"/>
            <ColumnConstraints hgrow="ALWAYS" minWidth="10"/>
        </columnConstraints>
        <Label text="cell" GridPane.columnIndex="1" GridPane.rowIndex="2" GridPane.columnSpan="2" GridPane.halignment="CENTER"/>
        <Rectangle fx:id="rect" width="30" height="10" arcWidth="4" GridPane.rowIndex="1">
            <fill>
                <Color fx:constant="RED"/>
            </fill>
            <stroke>
                <Color red="0" green="0.5" blue="1" opacity="0.5"/>
            </stroke>
        </Rectangle>
    </GridPane>
    <Slider fx:id="slider" min="1" max="9" value="4" blockIncrement="2" showTickMarks="true" orientation="HORIZONTAL"/>
    <ListView fx:id="list" prefHeight="60">
        <placeholder>
            <Label text="nothing"/>
        </placeholder>
    </ListView>
    <TabPane fx:id="tabs" tabClosingPolicy="UNAVAILABLE" side="BOTTOM">
        <tabs>
            <Tab text="First" closable="false">
                <content>
                    <Label text="in the first"/>
                </content>
            </Tab>
            <Tab text="Second" disable="true"/>
        </tabs>
    </TabPane>
    <stylesheets>
        <String fx:value="lab.css"/>
    </stylesheets>
    <userData>
        <String fx:value="data of the root"/>
    </userData>
    <properties key="value" other="thing"/>
</VBox>
)FXML";
}

TEST_F(Fxml, ADocumentLikeJavaFX)
{
    const auto folder = std::filesystem::path(::testing::TempDir()) / "cnaui-fxml-lab";
    std::filesystem::create_directories(folder);
    std::ofstream(folder / "lab.fxml") << LAB;
    std::ofstream(folder / "lab.properties") << "title=Title from the bundle\n";
    std::ofstream(folder / "lab.css") << "";
    FXMLLoader lab((folder / "lab.fxml").string(), ResourceBundle::getBundle((folder / "lab.properties").string()));
    const auto root = lab.load<VBox>();
    ASSERT_TRUE(root);
    show(root, 320, 700);
    frame();
    auto& ns = lab.getNamespace();
    const auto node = [&]<typename T>(const char* name) {
        const auto* found = ns.get(name);
        const auto* object = found != nullptr ? std::any_cast<cnaui::reflect::Object>(found) : nullptr;
        const auto typed = object != nullptr ? object->template as<T>() : std::shared_ptr<T>();
        EXPECT_TRUE(typed) << name;
        return typed;
    };
    const auto n = [](double value) { return std::isinf(value) ? std::string("Infinity") : std::format("{}", value); };
    const auto classes = [](const Node& each) {
        std::string text;
        for (const auto& name : each.getStyleClass())
            text += (text.empty() ? "" : ", ") + name;
        return "[" + text + "]";
    };
    const auto color = [](const paint::Paint& paint) {
        const auto* c = paint.asColor();
        return c == nullptr ? std::string("?") : std::format("#{:02x}{:02x}{:02x}/{:.2f}", std::lround(c->getRed() * 255), std::lround(c->getGreen() * 255), std::lround(c->getBlue() * 255), c->getOpacity());
    };
    const cnaui::geometry::Insets p = root->getPadding();
    EXPECT_EQ("id " + root->getId() + " spacing " + n(root->getSpacing()) + " classes " + classes(*root) + " style '" + root->getStyle() + "' padding " + n(p.getTop()) + "," + n(p.getRight()) + "," + n(p.getBottom()) + "," +
                  n(p.getLeft()) + " pref " + n(root->getPrefWidth()) + " children " + std::to_string(root->getChildren().size()),
              "id root spacing 7 classes [root, first, second] style '-fx-background-color: white;' padding 1,2,3,4 pref 320 children 13");
    EXPECT_EQ(std::any_cast<std::string>(root->getUserData()), "data of the root");
    EXPECT_EQ(std::any_cast<std::string>(root->getProperties().at("key")), "value");
    EXPECT_EQ(std::any_cast<std::string>(root->getProperties().at("other")), "thing");
    EXPECT_EQ(root->getStylesheets().size(), 1);
    const auto title = node.operator()<Label>("title");
    EXPECT_EQ("'" + title->getText() + "' id " + title->getId() + " vgrow " + (VBox::getVgrow(title) == Priority::ALWAYS ? "ALWAYS" : "?") + " maxHeight " + n(title->getMaxHeight()) + " fill " + color(title->getTextFill()) +
                  " wrap " + (title->isWrapText() ? "true" : "false"),
              "'Title from the bundle' id title vgrow ALWAYS maxHeight Infinity fill #336699/1.00 wrap true");
    EXPECT_EQ(node.operator()<Label>("escaped")->getText(), "%not a key and \\$not a variable");
    EXPECT_EQ(node.operator()<Label>("fromDefine")->getText(), "hello");
    const auto field = node.operator()<TextField>("field");
    EXPECT_EQ("'" + field->getText() + "' prompt '" + field->getPromptText() + "' columns " + std::to_string(field->getPrefColumnCount()), "'typed' prompt 'prompt' columns 7");
    const auto bound = node.operator()<Label>("bound");
    EXPECT_EQ(bound->getText(), "typed");
    EXPECT_FALSE(bound->textProperty().isBound()); // kept equal, but not bound as in JavaFX: it could be set
    field->setText("changed");
    EXPECT_EQ(bound->getText(), "changed");
    const auto check = node.operator()<CheckBox>("check");
    const auto button = node.operator()<Button>("button");
    EXPECT_EQ(button->getText(), "_Go");
    EXPECT_TRUE(button->isMnemonicParsing());
    EXPECT_FALSE(button->isDisable());
    EXPECT_TRUE(button->isDefaultButton());
    EXPECT_EQ(VBox::getMargin(button), cnaui::geometry::Insets(5));
    check->setSelected(false);
    EXPECT_TRUE(button->isDisable());
    EXPECT_FALSE(check->isMnemonicParsing());
    check->setSelected(true);
    const auto group = node.operator()<ToggleGroup>("group");
    EXPECT_EQ(group->getToggles().size(), 2);
    const auto one = node.operator()<RadioButton>("one");
    EXPECT_EQ(group->getSelectedToggle(), static_cast<Toggle*>(one.get()));
    EXPECT_EQ(one->getId(), "one");
    const auto* box = dynamic_cast<HBox*>(one->getParent());
    ASSERT_NE(box, nullptr);
    EXPECT_EQ(n(box->getSpacing()) + " " + (box->getAlignment() == cnaui::geometry::Pos::CENTER_RIGHT ? "CENTER_RIGHT" : "?") + " '" + box->getId() + "'", "3 CENTER_RIGHT ''");
    const auto combo = node.operator()<ComboBox<std::string>>("combo");
    EXPECT_EQ(combo->getItems().asVector(), (std::vector<std::string>{"a", "b", "c"}));
    EXPECT_EQ(combo->getValue() + " rows " + std::to_string(combo->getVisibleRowCount()), "b rows 4");
    const auto grid = node.operator()<GridPane>("grid");
    const auto& columns = grid->getColumnConstraints();
    ASSERT_EQ(columns.size(), 2);
    EXPECT_EQ(n(grid->getHgap()) + "," + n(grid->getVgap()) + " first percent " + n(columns.get(0)->getPercentWidth()) + " " + (columns.get(0)->getHalignment() == cnaui::geometry::HPos::RIGHT ? "RIGHT" : "?") + " second " +
                  (columns.get(1)->getHgrow() == Priority::ALWAYS ? "ALWAYS" : "?") + " min " + n(columns.get(1)->getMinWidth()),
              "4,5 first percent 40 RIGHT second ALWAYS min 10");
    const auto cell = grid->getChildren().get(0);
    EXPECT_EQ(GridPane::getColumnIndex(cell), 1);
    EXPECT_EQ(GridPane::getRowIndex(cell), 2);
    EXPECT_EQ(GridPane::getColumnSpan(cell), 2);
    EXPECT_EQ(GridPane::getHalignment(cell), cnaui::geometry::HPos::CENTER);
    const auto rect = node.operator()<shape::Rectangle>("rect");
    EXPECT_EQ(n(rect->getWidth()) + "x" + n(rect->getHeight()) + " arc " + n(rect->getArcWidth()) + " fill " + color(rect->getFill()) + " stroke " + color(rect->getStroke()), "30x10 arc 4 fill #ff0000/1.00 stroke #0080ff/0.50");
    EXPECT_EQ(GridPane::getRowIndex(rect), 1);
    EXPECT_EQ(GridPane::getColumnIndex(rect), std::nullopt);
    const auto slider = node.operator()<Slider>("slider");
    EXPECT_EQ(n(slider->getMin()) + ".." + n(slider->getMax()) + " value " + n(slider->getValue()) + " block " + n(slider->getBlockIncrement()) + " ticks " + (slider->isShowTickMarks() ? "true" : "false"), "1..9 value 4 block 2 ticks true");
    const auto list = node.operator()<ListView<std::string>>("list");
    EXPECT_EQ(list->getPrefHeight(), 60);
    EXPECT_EQ(std::dynamic_pointer_cast<Label>(list->getPlaceholder())->getText(), "nothing");
    const auto tabs = node.operator()<TabPane>("tabs");
    ASSERT_EQ(tabs->getTabs().size(), 2);
    EXPECT_EQ(tabs->getTabClosingPolicy(), TabPane::TabClosingPolicy::UNAVAILABLE);
    EXPECT_EQ(tabs->getSide(), cnaui::geometry::Side::BOTTOM);
    EXPECT_EQ(tabs->getTabs().get(0)->getText(), "First");
    EXPECT_FALSE(tabs->getTabs().get(0)->isClosable());
    EXPECT_EQ(std::dynamic_pointer_cast<Label>(tabs->getTabs().get(0)->getContent())->getText(), "in the first");
    EXPECT_TRUE(tabs->getTabs().get(1)->isDisable());
    for (const char* name : {"bound", "button", "check", "combo", "controller", "escaped", "field", "fromDefine", "greeting", "grid", "group", "list", "location", "margin", "one", "rect", "resources", "root", "slider", "tabs",
                             "title", "two"})
        EXPECT_NE(ns.get(name), nullptr) << name;
    button->fire();
    field->fireEvent(cnaui::event::ActionEvent());
    const auto controller = lab.getController<LabController>();
    ASSERT_TRUE(controller);
    EXPECT_EQ(controller->log, "initialize: root true title 'Title from the bundle' group true resources true location true; go from _Go; enter 'changed'; ");
}

// In JavaFX a controller may hold the root of its document. Here the root owns the controller, so such a field
// keeps both alive for ever; the loader says so, because a port easily overlooks it.
namespace
{
    struct Holding
    {
        std::shared_ptr<VBox> pane;   // the root: a cycle
        std::shared_ptr<Label> label; // not the root: fine
        static int alive;
        Holding() { ++alive; }
        ~Holding() { --alive; }
    };
    int Holding::alive = 0;
    const bool holdingDescribed = [] {
        TypeRegistry::add<Holding>("app.Holding").field("pane", &Holding::pane).field("label", &Holding::label);
        return true;
    }();
}

TEST_F(Fxml, AControllerThatOwnsTheRootIsReported)
{
    const std::string document = R"(<?import javafx.scene.control.Label?><?import javafx.scene.layout.VBox?>
<VBox xmlns:fx="http://javafx.com/fxml" fx:controller="app.Holding" fx:id="pane"><Label fx:id="label" text="x"/></VBox>)";
    testing::internal::CaptureStderr();
    std::shared_ptr<Holding> controller;
    {
        FXMLLoader holdingLoader;
        std::istringstream in(document);
        const auto root = holdingLoader.load<VBox>(in);
        controller = holdingLoader.getController<Holding>();
        ASSERT_TRUE(controller);
        EXPECT_EQ(controller->pane, root);
    }
    const std::string said = testing::internal::GetCapturedStderr();
    EXPECT_NE(said.find("the field \"pane\" of the controller holds the root"), std::string::npos) << said;
    EXPECT_EQ(said.find("\"label\""), std::string::npos) << said;
    // The program can still break the circle itself.
    controller->pane.reset();
    controller.reset();
    EXPECT_EQ(Holding::alive, 0);

    // A field that does not own the root is silent.
    testing::internal::CaptureStderr();
    {
        FXMLLoader silentLoader;
        std::istringstream in(R"(<?import javafx.scene.layout.VBox?><VBox xmlns:fx="http://javafx.com/fxml" fx:controller="app.Controller" fx:id="box"/>)");
        (void)silentLoader.load<VBox>(in);
    }
    EXPECT_EQ(testing::internal::GetCapturedStderr(), "");
}

// JavaFX 21, tools/javafx-probes/ErasedCellLab.java (erasedcell-fx.txt): a column of texts whose PropertyValueFactory names
// a property of another type shows its value as toString() does: a number as Java writes it, an object by its
// toString(), null as no text.
namespace
{
    struct ErasedData
    {
        std::string text;
        [[nodiscard]] std::string toString() const { return "data " + text; }
    };
    struct ErasedRow
    {
        cnaui::beans::property::IntegerProperty count{this, "count", 3};
        cnaui::beans::property::DoubleProperty price{this, "price", 2};
        cnaui::beans::property::ObjectProperty<std::shared_ptr<ErasedData>> data{this, "data", std::make_shared<ErasedData>(ErasedData{"x"})};
        cnaui::beans::property::ObjectProperty<std::shared_ptr<ErasedData>> none{this, "none", nullptr};
    };
}

TEST_F(Fxml, ColumnsOfTextsShowOtherValuesLikeJavaFX)
{
    using cnaui::scene::control::cell::PropertyValueFactory;
    cnaui::reflect::TypeRegistry::add<ErasedRow>("test.ErasedRow")
        .property("count", [](ErasedRow& r) -> auto& { return r.count; })
        .property("price", [](ErasedRow& r) -> auto& { return r.price; })
        .property("data", [](ErasedRow& r) -> auto& { return r.data; })
        .property("none", [](ErasedRow& r) -> auto& { return r.none; });
    auto table = std::make_shared<TableView<std::shared_ptr<ErasedRow>>>();
    table->getItems().add(std::make_shared<ErasedRow>());
    for (const char* name : {"count", "price", "data", "none"})
    {
        auto column = std::make_shared<TableColumn<std::shared_ptr<ErasedRow>, std::string>>(name);
        column->setCellValueFactory(PropertyValueFactory<std::shared_ptr<ErasedRow>, std::string>(name));
        table->getColumns().add(column);
    }
    show(table);
    std::string shown;
    for (const auto& node : table->lookupAll(".table-cell"))
        if (const auto cell = std::dynamic_pointer_cast<cnaui::scene::control::Labeled>(node); cell && std::dynamic_pointer_cast<CellBase>(node)->getIndex() == 0)
            shown += "'" + cell->getText() + "' ";
    // JavaFX: count '3' price '2.0' data 'data x' none 'null', where null is no text
    EXPECT_EQ(shown, "'3' '2.0' 'data x' '' ");
}

namespace
{
    // The book's SayHelloController (Learn JavaFX 17, chapter 26): @FXML fields location and resources and an initialize()
    // without parameters.
    class SayingHello
    {
    public:
        std::string location, seenLocation = "none";
        std::shared_ptr<ResourceBundle> resources, seenResources;
        std::shared_ptr<Label> msgLbl;
        void initialize()
        {
            seenLocation = location;
            seenResources = resources;
        }
    };
}

TEST_F(Fxml, LocationAndResourcesGoIntoFieldsOfTheirNamesLikeJavaFX)
{
    cnaui::reflect::TypeRegistry::add<SayingHello>("app.SayingHello")
        .field("location", &SayingHello::location)
        .field("resources", &SayingHello::resources)
        .field("msgLbl", &SayingHello::msgLbl)
        .method("initialize", &SayingHello::initialize);
    const auto folder = std::filesystem::path(::testing::TempDir()) / "cnaui-fxml-fields";
    std::filesystem::create_directories(folder);
    std::ofstream(folder / "hello.fxml") << IMPORTS + R"(<VBox xmlns:fx="http://javafx.com/fxml/1" fx:controller="app.SayingHello"><Label fx:id="msgLbl" text="%title"/></VBox>)";
    std::ofstream(folder / "hello.properties") << "title=Hi\n";
    const auto resources = ResourceBundle::getBundle((folder / "hello.properties").string());
    FXMLLoader withTexts((folder / "hello.fxml").string(), resources);
    (void)withTexts.load<VBox>();
    const auto first = withTexts.getController<SayingHello>();
    ASSERT_NE(first, nullptr);
    // Both are there when initialize() runs.
    EXPECT_EQ(first->seenLocation, (folder / "hello.fxml").string());
    EXPECT_EQ(first->seenResources, resources);
    EXPECT_EQ(first->msgLbl->getText(), "Hi");
    // Without texts the field stays empty, as in JavaFX where it stays null.
    std::ofstream(folder / "plain.fxml") << IMPORTS + R"(<VBox xmlns:fx="http://javafx.com/fxml/1" fx:controller="app.SayingHello"><Label fx:id="msgLbl"/></VBox>)";
    FXMLLoader plain((folder / "plain.fxml").string());
    (void)plain.load<VBox>();
    EXPECT_EQ(plain.getController<SayingHello>()->seenLocation, (folder / "plain.fxml").string());
    EXPECT_EQ(plain.getController<SayingHello>()->seenResources, nullptr);
    // An element whose fx:id names a field of text is an error.
    std::istringstream wrong(IMPORTS + R"(<VBox xmlns:fx="http://javafx.com/fxml/1" fx:controller="app.SayingHello"><Label fx:id="location"/></VBox>)");
    FXMLLoader failing;
    EXPECT_THROW((void)failing.load<VBox>(wrong), cnaui::fxml::LoadException);
}

// tools/javafx-probes/FxmlScriptLab: JavaFX 21 runs no scripts, as CNAUI.
TEST_F(Fxml, ScriptsAreRefusedLikeJavaFX)
{
    const std::string imports = "<?import javafx.scene.control.Button?><?import javafx.scene.layout.VBox?>";
    const auto failure = [](const std::string& document) -> std::string {
        std::istringstream in(document);
        FXMLLoader scripted;
        try
        {
            (void)scripted.load<VBox>(in);
            return "loaded";
        }
        catch (const cnaui::fxml::LoadException& e)
        {
            return e.what();
        }
    };
    EXPECT_NE(failure("<?language javascript?>" + imports + "<VBox/>").find("JavaScript script engine is disabled."), std::string::npos);
    EXPECT_EQ(failure("<?language groovy?>" + imports + "<VBox/>"), "loaded");
    EXPECT_NE(failure(imports + R"(<VBox xmlns:fx="http://javafx.com/fxml"><fx:script>var x = 1;</fx:script></VBox>)").find("Page language not specified."), std::string::npos);
    EXPECT_NE(failure(imports + R"x(<VBox xmlns:fx="http://javafx.com/fxml"><Button onAction="go()"/></VBox>)x")
                  .find("Error resolving onAction='go()', either the event handler is not in the Namespace or there is an error in the script."),
              std::string::npos);
    EXPECT_NE(failure(imports + R"(<VBox xmlns:fx="http://javafx.com/fxml"><Button onAction="#go"/></VBox>)").find("No controller specified."), std::string::npos);
}

// The audit of 2026-12-25: the main 3D types were missing from the types FXML knows.
TEST_F(Fxml, ThreeDimensionalTypes)
{
    std::istringstream in(R"(<?import javafx.scene.*?>
<?import javafx.scene.shape.*?>
<?import javafx.scene.paint.*?>
<?import javafx.geometry.Point3D?>
<?import javafx.scene.transform.Rotate?>
<Group xmlns:fx="http://javafx.com/fxml">
  <SubScene fx:id="space" width="300" height="200" depthBuffer="true" antiAliasing="BALANCED">
    <root>
      <Group>
        <Box fx:id="box" width="50" height="60" depth="70" translateZ="100" cullFace="FRONT">
          <material><PhongMaterial fx:id="shiny" diffuseColor="red" specularColor="white" specularPower="16"/></material>
          <transforms><Rotate angle="30"><axis><Rotate fx:constant="Y_AXIS"/></axis></Rotate></transforms>
        </Box>
        <Sphere fx:id="ball" radius="20" divisions="12" drawMode="LINE"/>
        <Cylinder fx:id="can" radius="5" height="30"/>
        <PointLight fx:id="lamp" color="yellow" translateZ="-200" maxRange="500" constantAttenuation="1.5"/>
        <SpotLight fx:id="spot" innerAngle="10" outerAngle="30" falloff="2">
          <direction><Point3D x="0" y="1" z="0"/></direction>
        </SpotLight>
        <AmbientLight fx:id="ambient" color="gray"/>
      </Group>
    </root>
    <camera><PerspectiveCamera fx:id="eye" fixedEyeAtCameraZero="true" fieldOfView="45" farClip="500"/></camera>
  </SubScene>
</Group>)");
    FXMLLoader threeD;
    (void)threeD.load<Group>(in);
    const auto named = [&]<typename T>(const char* id) { return std::any_cast<cnaui::reflect::Object>(*threeD.getNamespace().get(id)).as<T>(); };
    const auto space = named.operator()<SubScene>("space");
    ASSERT_NE(space, nullptr);
    EXPECT_EQ(space->getWidth(), 300);
    EXPECT_TRUE(space->isDepthBuffer());
    EXPECT_EQ(space->getAntiAliasing(), SceneAntialiasing::BALANCED);
    const auto box = named.operator()<shape::Box>("box");
    ASSERT_NE(box, nullptr);
    EXPECT_EQ(box->getDepth(), 70);
    EXPECT_EQ(box->getTranslateZ(), 100);
    EXPECT_EQ(box->getCullFace(), shape::CullFace::FRONT);
    EXPECT_EQ(box->getMaterial(), named.operator()<paint::PhongMaterial>("shiny"));
    EXPECT_EQ(named.operator()<paint::PhongMaterial>("shiny")->getSpecularPower(), 16);
    const auto turn = std::dynamic_pointer_cast<transform::Rotate>(box->getTransforms().get(0));
    ASSERT_NE(turn, nullptr);
    EXPECT_EQ(turn->getAxis(), transform::Rotate::Y_AXIS);
    EXPECT_EQ(named.operator()<shape::Sphere>("ball")->getDivisions(), 12);
    EXPECT_EQ(named.operator()<shape::Sphere>("ball")->getDrawMode(), shape::DrawMode::LINE);
    EXPECT_EQ(named.operator()<shape::Cylinder>("can")->getHeight(), 30);
    EXPECT_EQ(named.operator()<PointLight>("lamp")->getMaxRange(), 500);
    EXPECT_EQ(named.operator()<PointLight>("lamp")->getColor(), paint::Color::YELLOW);
    EXPECT_EQ(named.operator()<SpotLight>("spot")->getDirection(), cnaui::geometry::Point3D(0, 1, 0));
    EXPECT_EQ(named.operator()<SpotLight>("spot")->getOuterAngle(), 30);
    const auto eye = named.operator()<PerspectiveCamera>("eye");
    ASSERT_NE(eye, nullptr);
    EXPECT_TRUE(eye->isFixedEyeAtCameraZero());
    EXPECT_EQ(eye->getFieldOfView(), 45);
    EXPECT_EQ(space->getCamera(), eye);
    EXPECT_EQ(space->getRoot()->getChildrenUnmodifiable().size(), 6);
}

// Review: whole numbers above 2^53 keep their value in expressions, and long arithmetic wraps around as in Java.
TEST_F(Fxml, WholeNumbersStayExactInExpressions)
{
    const auto root = parse<VBox>(R"(
<VBox xmlns:fx="http://javafx.com/fxml/1">
    <Label text="${9007199254740993 == 9007199254740992}"/>
    <Label text="${9007199254740993 &gt; 9007199254740992}"/>
    <Label text="${9007199254740992 + 1}"/>
    <Label text="${9223372036854775807 + 1}"/>
    <Label text="${-9223372036854775807 - 1 - 1}"/>
    <Label text="${3 * 3000000000000000000}"/>
</VBox>)");
    const auto text = [&](int i) { return std::dynamic_pointer_cast<Label>(root->getChildren().get(i))->getText(); };
    EXPECT_EQ(text(0), "false");
    EXPECT_EQ(text(1), "true");
    EXPECT_EQ(text(2), "9007199254740993");
    EXPECT_EQ(text(3), "-9223372036854775808");
    EXPECT_EQ(text(4), "9223372036854775807");
    EXPECT_EQ(text(5), std::to_string(static_cast<long long>(3ULL * 3000000000000000000ULL))); // wrapped, as Java's long
}

// Review: an expression binding lives as long as the object whose property it sets, not as long as its sources: a label that is
// dropped takes its binding along, though the text field it reads stays and does not change.
TEST_F(Fxml, AnExpressionBindingGoesWithItsTarget)
{
    auto token = std::make_shared<int>(7); // the binding keeps a copy of the namespace, so the token shows whether it lives
    const std::weak_ptr<int> watch = token;
    loader->getNamespace().put("token", token);
    token.reset();
    const auto root = parse<VBox>(R"(
<VBox xmlns:fx="http://javafx.com/fxml/1">
    <TextField fx:id="source" text="a"/>
    <Label text="${source.text}"/>
</VBox>)");
    loader->getNamespace().remove("token");
    auto label = std::dynamic_pointer_cast<Label>(root->getChildren().get(1));
    EXPECT_EQ(label->getText(), "a");
    std::dynamic_pointer_cast<TextField>(root->getChildren().get(0))->setText("b");
    EXPECT_EQ(label->getText(), "b");
    EXPECT_FALSE(watch.expired());
    root->getChildren().removeAt(1);
    label.reset();
    EXPECT_TRUE(watch.expired());
}
