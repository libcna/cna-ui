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
#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/chart/BarChart.hpp"
#include "CNAUI/scene/chart/LineChart.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Path.hpp"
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
    EXPECT_EQ(has(errorOf("<Button onAction=\"#go\"/>"), "no controller"), "ok");
    EXPECT_EQ(has(errorOf("<Button onAction=\"alert(1)\"/>"), "Scripts"), "ok");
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
