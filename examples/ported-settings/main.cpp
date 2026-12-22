// SPDX-License-Identifier: MIT
// Settings.java in this directory, ported to CNAUI. The statements are in the same order as in the original, so the
// two files can be read next to each other. docs/development/porting.md explains the differences.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/property/SimpleStringProperty.hpp>
#include <CNAUI/beans/property/StringProperty.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/collections/ObservableList.hpp>
#include <CNAUI/geometry/HPos.hpp>
#include <CNAUI/geometry/Insets.hpp>
#include <CNAUI/geometry/Pos.hpp>
#include <CNAUI/geometry/Side.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/Accordion.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/CheckMenuItem.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/ColorPicker.hpp>
#include <CNAUI/scene/control/ComboBox.hpp>
#include <CNAUI/scene/control/DatePicker.hpp>
#include <CNAUI/scene/control/Hyperlink.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Menu.hpp>
#include <CNAUI/scene/control/MenuBar.hpp>
#include <CNAUI/scene/control/MenuItem.hpp>
#include <CNAUI/scene/control/RadioButton.hpp>
#include <CNAUI/scene/control/RadioMenuItem.hpp>
#include <CNAUI/scene/control/SeparatorMenuItem.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/Spinner.hpp>
#include <CNAUI/scene/control/Tab.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TableColumn.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/TextFormatter.hpp>
#include <CNAUI/scene/control/TitledPane.hpp>
#include <CNAUI/scene/control/ToggleGroup.hpp>
#include <CNAUI/scene/control/cell/ComboBoxTableCell.hpp>
#include <CNAUI/scene/control/cell/TextFieldTableCell.hpp>
#include <CNAUI/scene/input/KeyCode.hpp>
#include <CNAUI/scene/input/KeyCodeCombination.hpp>
#include <CNAUI/scene/input/KeyCombination.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/ColumnConstraints.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Priority.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/stage/Modality.hpp>
#include <CNAUI/stage/Stage.hpp>

using namespace cnaui::application;
using namespace cnaui::beans::binding;
using namespace cnaui::beans::property;
using namespace cnaui::collections;
using namespace cnaui::geometry;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::control::cell;
using namespace cnaui::scene::input;
using namespace cnaui::scene::layout;
using namespace cnaui::scene::paint;
using namespace cnaui::stage;
using LocalDate = std::chrono::year_month_day; // java.time.LocalDate

/// A command and the key that starts it.
class Shortcut
{
    SimpleStringProperty command{this, "command"};
    SimpleStringProperty key{this, "key"};
    SimpleStringProperty scope{this, "scope"};

public:
    Shortcut(const std::string& theCommand, const std::string& theKey, const std::string& theScope)
    {
        command.set(theCommand);
        key.set(theKey);
        scope.set(theScope);
    }
    StringProperty& commandProperty() { return command; }
    StringProperty& keyProperty() { return key; }
    StringProperty& scopeProperty() { return scope; }
};
using ShortcutPtr = std::shared_ptr<Shortcut>;

class Settings : public Application
{
    std::shared_ptr<Label> status = std::make_shared<Label>("Nothing changed.");
    std::shared_ptr<TextArea> summary = std::make_shared<TextArea>();
    std::string saved;

    static std::string hex(const Color& color)
    {
        return std::format("#{:02x}{:02x}{:02x}", std::lround(color.getRed() * 255), std::lround(color.getGreen() * 255), std::lround(color.getBlue() * 255));
    }
    static LocalDate date(int year, unsigned month, unsigned day) { return LocalDate(std::chrono::year(year), std::chrono::month(month), std::chrono::day(day)); }

public:
    void start(Stage& stage) override
    {
        // General: a form in a grid.
        auto name = std::make_shared<TextField>("Ada");
        auto port = std::make_shared<TextField>("8080");
        port->setTextFormatter(std::make_shared<TextFormatter<std::string>>([](TextFormatter<std::string>::Change& change) {
            const std::string text = change.getControlNewText(); // matches("\\d{0,5}")
            return text.size() <= 5 && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; }) ? &change : nullptr;
        }));
        port->setPrefColumnCount(6);
        auto language = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("English", "Czech", "German"));
        language->setValue("English");
        auto startup = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("Empty window", "Last session", "Welcome page"));
        startup->setValue("Last session");
        auto backups = std::make_shared<Spinner<int>>(0, 20, 3);
        auto since = std::make_shared<DatePicker>(date(2024, 2, 29));
        auto autosave = std::make_shared<CheckBox>("Save automatically");
        autosave->setSelected(true);
        auto endings = std::make_shared<ToggleGroup>();
        auto unix_ = std::make_shared<RadioButton>("Unix"), windows = std::make_shared<RadioButton>("Windows"); // "unix" is a macro of some compilers
        unix_->setToggleGroup(endings);
        windows->setToggleGroup(endings);
        unix_->setSelected(true);
        backups->disableProperty().bind(autosave->selectedProperty().not_());

        auto form = std::make_shared<GridPane>();
        form->setHgap(10);
        form->setVgap(8);
        form->setPadding(Insets(12));
        auto labels = std::make_shared<ColumnConstraints>();
        labels->setHalignment(HPos::RIGHT);
        auto fields = std::make_shared<ColumnConstraints>();
        fields->setHgrow(Priority::ALWAYS);
        form->getColumnConstraints().addAll(labels, fields);
        form->addRow(0, std::make_shared<Label>("Name"), name);
        form->addRow(1, std::make_shared<Label>("Port"), port);
        form->addRow(2, std::make_shared<Label>("Language"), language);
        form->addRow(3, std::make_shared<Label>("At start"), startup);
        form->addRow(4, std::make_shared<Label>("Backups"), backups);
        form->addRow(5, std::make_shared<Label>("Since"), since);
        form->add(autosave, 1, 6);
        form->addRow(7, std::make_shared<Label>("Line ends"), std::make_shared<HBox>(12, unix_, windows));

        // Appearance: a preview that follows a slider and a color.
        auto size = std::make_shared<Slider>(8, 32, 14);
        size->setShowTickMarks(true);
        size->setShowTickLabels(true);
        size->setMajorTickUnit(8);
        size->setBlockIncrement(2);
        auto ink = std::make_shared<ColorPicker>(Color::DARKSLATEBLUE);
        auto bold = std::make_shared<CheckBox>("Bold");
        auto preview = std::make_shared<Label>("The quick brown fox");
        preview->styleProperty().bind(Bindings::createStringBinding(
            [=] { return std::format("-fx-font-size: {}px; -fx-text-fill: {}; -fx-font-weight: {};", std::lround(size->getValue()), hex(ink->getValue()), bold->isSelected() ? "bold" : "normal"); },
            size->valueProperty(), ink->valueProperty(), bold->selectedProperty()));
        auto sizeText = std::make_shared<Label>();
        sizeText->textProperty().bind(size->valueProperty().asString("%.0f px"));
        auto look = std::make_shared<VBox>(10, std::make_shared<HBox>(10, std::make_shared<Label>("Size"), size, sizeText), std::make_shared<HBox>(10, std::make_shared<Label>("Ink"), ink, bold),
                                           preview);
        look->setPadding(Insets(12));
        HBox::setHgrow(size, Priority::ALWAYS);

        // Shortcuts: a table that is edited in place.
        auto shortcuts = FXCollections::observableArrayList<ShortcutPtr>(std::make_shared<Shortcut>("Save", "Ctrl+S", "Editor"), std::make_shared<Shortcut>("Find", "Ctrl+F", "Editor"),
                                                                           std::make_shared<Shortcut>("Quit", "Ctrl+Q", "Everywhere"));
        auto table = std::make_shared<TableView<ShortcutPtr>>(shortcuts);
        table->setEditable(true);
        auto command = std::make_shared<TableColumn<ShortcutPtr, std::string>>("Command");
        command->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->commandProperty(); });
        command->setEditable(false);
        auto key = std::make_shared<TableColumn<ShortcutPtr, std::string>>("Key");
        key->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->keyProperty(); });
        key->setCellFactory(TextFieldTableCell<ShortcutPtr, std::string>::forTableColumn());
        auto scope = std::make_shared<TableColumn<ShortcutPtr, std::string>>("Scope");
        scope->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->scopeProperty(); });
        scope->setCellFactory(ComboBoxTableCell<ShortcutPtr, std::string>::forTableColumn("Editor", "Everywhere"));
        scope->setPrefWidth(120);
        table->getColumns().add(command);
        table->getColumns().add(key);
        table->getColumns().add(scope);
        key->setOnEditCommit([this](auto& event) {
            event.getRowValue()->keyProperty().set(event.getNewValue());
            status->setText(event.getRowValue()->commandProperty().get() + " is now " + event.getNewValue() + ".");
        });

        // Advanced: an accordion.
        auto proxy = std::make_shared<TextField>();
        proxy->setPromptText("host:port");
        auto telemetry = std::make_shared<CheckBox>("Send usage statistics");
        auto network = std::make_shared<TitledPane>("Network", std::make_shared<VBox>(8, std::make_shared<Label>("Proxy"), proxy));
        auto privacy = std::make_shared<TitledPane>("Privacy", std::make_shared<VBox>(8, telemetry));
        auto advanced = std::make_shared<Accordion>(network, privacy);
        advanced->setExpandedPane(network);

        auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("General", form), std::make_shared<Tab>("Appearance", look), std::make_shared<Tab>("Shortcuts", table),
                                              std::make_shared<Tab>("Advanced", advanced));
        tabs->setTabClosingPolicy(TabPane::TabClosingPolicy::UNAVAILABLE);

        // Everything that is set, as one text; it tells whether something was changed.
        summary->setEditable(false);
        summary->setPrefRowCount(4);
        summary->textProperty().bind(Bindings::createStringBinding(
            [=] {
                return name->getText() + ", port " + port->getText() + ", " + language->getValue() + ", " + startup->getValue() + "\n" +
                       (autosave->isSelected() ? std::to_string(backups->getValue()) + " backups" : "no backups") + " since " + std::format("{:%F}", since->getValue()) + ", " +
                       dynamic_cast<RadioButton*>(endings->getSelectedToggle())->getText() + " line ends\n" + std::to_string(std::lround(size->getValue())) + " px " + hex(ink->getValue()) +
                       (bold->isSelected() ? " bold" : "") + (telemetry->isSelected() ? ", statistics" : "") + (proxy->getText().empty() ? "" : ", proxy " + proxy->getText());
            },
            name->textProperty(), port->textProperty(), language->valueProperty(), startup->valueProperty(), autosave->selectedProperty(), backups->valueProperty(), since->valueProperty(),
            endings->selectedToggleProperty(), size->valueProperty(), ink->valueProperty(), bold->selectedProperty(), telemetry->selectedProperty(), proxy->textProperty()));
        saved = summary->getText();
        auto savedText = std::make_shared<SimpleStringProperty>(saved);
        auto dirty = summary->textProperty().isNotEqualTo(*savedText); // a binding is a shared pointer

        auto apply = std::make_shared<Button>("Apply");
        apply->setDefaultButton(true);
        apply->disableProperty().bind(dirty->not_());
        apply->setOnAction([=, this] {
            savedText->set(summary->getText());
            status->setText("Applied.");
        });
        auto reset = std::make_shared<Button>("Reset");
        reset->disableProperty().bind(dirty->not_());
        reset->setOnAction([=, this] {
            name->setText("Ada");
            port->setText("8080");
            language->setValue("English");
            startup->setValue("Last session");
            autosave->setSelected(true);
            backups->getValueFactory()->setValue(3);
            since->setValue(date(2024, 2, 29));
            unix_->setSelected(true);
            size->setValue(14);
            ink->setValue(Color::DARKSLATEBLUE);
            bold->setSelected(false);
            telemetry->setSelected(false);
            proxy->clear();
            savedText->set(summary->getText());
            status->setText("Reset.");
        });
        dirty->addListener([this](const auto&, bool, bool is) {
            if (is)
                status->setText("Changed.");
        });

        // Menus with items that are checked, and a second stage.
        auto showSummary = std::make_shared<CheckMenuItem>("Summary");
        showSummary->setSelected(true);
        showSummary->setAccelerator(KeyCodeCombination(KeyCode::M, KeyCombination::SHORTCUT_DOWN));
        summary->visibleProperty().bind(showSummary->selectedProperty());
        summary->managedProperty().bind(showSummary->selectedProperty());
        auto sides = std::make_shared<ToggleGroup>();
        auto top = std::make_shared<RadioMenuItem>("Tabs at the top"), left = std::make_shared<RadioMenuItem>("Tabs at the left");
        top->setToggleGroup(sides);
        left->setToggleGroup(sides);
        top->setSelected(true);
        sides->selectedToggleProperty().addListener([=](const auto&, Toggle*, Toggle* is) { tabs->setSide(is == left.get() ? Side::LEFT : Side::TOP); });
        auto about = std::make_shared<MenuItem>("About");
        about->setOnAction([this, &stage] {
            auto dialog = std::make_shared<Stage>(); // stays alive while it is shown
            dialog->initOwner(&stage);
            dialog->initModality(Modality::WINDOW_MODAL);
            dialog->setTitle("About");
            auto link = std::make_shared<Hyperlink>("Read the licence");
            auto answer = std::make_shared<Label>();
            link->setOnAction([answer = answer.get()] { answer->setText("MIT"); });
            auto close = std::make_shared<Button>("Close");
            close->setCancelButton(true);
            close->setOnAction([dialog = dialog.get()] { dialog->close(); });
            auto box = std::make_shared<VBox>(10, std::make_shared<Label>("Settings 1.0"), link, answer, close);
            box->setAlignment(Pos::CENTER);
            box->setPadding(Insets(16));
            dialog->setScene(std::make_shared<Scene>(box, 220, 160));
            dialog->setOnHidden([this, link = link.get()] { status->setText(std::string("About was closed") + (link->isVisited() ? ", the licence was read." : ".")); });
            dialog->show();
        });
        auto bar = std::make_shared<MenuBar>(std::make_shared<Menu>("View", nullptr, showSummary, std::make_shared<SeparatorMenuItem>(), top, left), std::make_shared<Menu>("Help", nullptr, about));

        auto buttons = std::make_shared<HBox>(8, status, apply, reset);
        buttons->setAlignment(Pos::CENTER_RIGHT);
        HBox::setHgrow(status, Priority::ALWAYS);
        status->setMaxWidth(std::numeric_limits<double>::max());
        auto south = std::make_shared<VBox>(8, summary, buttons);
        south->setPadding(Insets(8));
        auto pane = std::make_shared<BorderPane>(tabs, bar, nullptr, south, nullptr);
        stage.setTitle("Settings");
        stage.setScene(std::make_shared<Scene>(pane, 520, 520));
        stage.show();
    }
};

int main(int argc, char** argv)
{
    return Application::launch<Settings>(argc, argv);
}
