// SPDX-License-Identifier: MIT
// The JavaFX original of main.cpp, written for this project: tabs, a form in a grid with a text formatter, a combo box,
// a choice box, a spinner, a date picker and a color picker, a table that is edited in place, menus with check and radio
// items, an accordion and a second, modal stage. See docs/development/porting.md.
import java.time.LocalDate;
import javafx.application.Application;
import javafx.beans.binding.Bindings;
import javafx.beans.binding.BooleanBinding;
import javafx.beans.property.SimpleStringProperty;
import javafx.beans.property.StringProperty;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.geometry.HPos;
import javafx.geometry.Insets;
import javafx.geometry.Pos;
import javafx.scene.Scene;
import javafx.scene.control.Accordion;
import javafx.scene.control.Button;
import javafx.scene.control.CheckBox;
import javafx.scene.control.CheckMenuItem;
import javafx.scene.control.ChoiceBox;
import javafx.scene.control.ColorPicker;
import javafx.scene.control.ComboBox;
import javafx.scene.control.DatePicker;
import javafx.scene.control.Hyperlink;
import javafx.scene.control.Label;
import javafx.scene.control.Labeled;
import javafx.scene.control.TextInputControl;
import javafx.scene.control.Menu;
import javafx.scene.control.MenuBar;
import javafx.scene.control.MenuItem;
import javafx.scene.control.RadioButton;
import javafx.scene.control.RadioMenuItem;
import javafx.scene.control.SeparatorMenuItem;
import javafx.scene.control.Slider;
import javafx.scene.control.Spinner;
import javafx.scene.control.Tab;
import javafx.scene.control.TabPane;
import javafx.scene.control.TableColumn;
import javafx.scene.control.TableView;
import javafx.scene.control.TextArea;
import javafx.scene.control.TextField;
import javafx.scene.control.TextFormatter;
import javafx.scene.control.TitledPane;
import javafx.scene.control.ToggleGroup;
import javafx.scene.control.cell.ComboBoxTableCell;
import javafx.scene.control.cell.TextFieldTableCell;
import javafx.scene.input.KeyCode;
import javafx.scene.input.KeyCodeCombination;
import javafx.scene.input.KeyCombination;
import javafx.scene.layout.BorderPane;
import javafx.scene.layout.ColumnConstraints;
import javafx.scene.layout.GridPane;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Priority;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.stage.Modality;
import javafx.stage.Stage;

public class Settings extends Application {
    /** A command and the key that starts it. */
    public static class Shortcut {
        private final StringProperty command = new SimpleStringProperty(this, "command");
        private final StringProperty key = new SimpleStringProperty(this, "key");
        private final StringProperty scope = new SimpleStringProperty(this, "scope");

        public Shortcut(String command, String key, String scope) {
            this.command.set(command);
            this.key.set(key);
            this.scope.set(scope);
        }
        public StringProperty commandProperty() { return command; }
        public StringProperty keyProperty() { return key; }
        public StringProperty scopeProperty() { return scope; }
    }

    private final Label status = new Label("Nothing changed.");
    private final TextArea summary = new TextArea();
    private String saved = "";

    private static String hex(Color color) {
        return String.format("#%02x%02x%02x", Math.round(color.getRed() * 255), Math.round(color.getGreen() * 255), Math.round(color.getBlue() * 255));
    }

    @Override
    public void start(Stage stage) {
        // General: a form in a grid.
        TextField name = new TextField("Ada");
        TextField port = new TextField("8080");
        port.setTextFormatter(new TextFormatter<String>(change -> change.getControlNewText().matches("\\d{0,5}") ? change : null));
        port.setPrefColumnCount(6);
        ComboBox<String> language = new ComboBox<>(FXCollections.observableArrayList("English", "Czech", "German"));
        language.setValue("English");
        ChoiceBox<String> startup = new ChoiceBox<>(FXCollections.observableArrayList("Empty window", "Last session", "Welcome page"));
        startup.setValue("Last session");
        Spinner<Integer> backups = new Spinner<>(0, 20, 3);
        DatePicker since = new DatePicker(LocalDate.of(2024, 2, 29));
        CheckBox autosave = new CheckBox("Save automatically");
        autosave.setSelected(true);
        ToggleGroup endings = new ToggleGroup();
        RadioButton unix = new RadioButton("Unix"), windows = new RadioButton("Windows");
        unix.setToggleGroup(endings);
        windows.setToggleGroup(endings);
        unix.setSelected(true);
        backups.disableProperty().bind(autosave.selectedProperty().not());

        GridPane form = new GridPane();
        form.setHgap(10);
        form.setVgap(8);
        form.setPadding(new Insets(12));
        ColumnConstraints labels = new ColumnConstraints();
        labels.setHalignment(HPos.RIGHT);
        ColumnConstraints fields = new ColumnConstraints();
        fields.setHgrow(Priority.ALWAYS);
        form.getColumnConstraints().addAll(labels, fields);
        form.addRow(0, new Label("Name"), name);
        form.addRow(1, new Label("Port"), port);
        form.addRow(2, new Label("Language"), language);
        form.addRow(3, new Label("At start"), startup);
        form.addRow(4, new Label("Backups"), backups);
        form.addRow(5, new Label("Since"), since);
        form.add(autosave, 1, 6);
        form.addRow(7, new Label("Line ends"), new HBox(12, unix, windows));

        // Appearance: a preview that follows a slider and a color.
        Slider size = new Slider(8, 32, 14);
        size.setShowTickMarks(true);
        size.setShowTickLabels(true);
        size.setMajorTickUnit(8);
        size.setBlockIncrement(2);
        ColorPicker ink = new ColorPicker(Color.DARKSLATEBLUE);
        CheckBox bold = new CheckBox("Bold");
        Label preview = new Label("The quick brown fox");
        preview.styleProperty().bind(Bindings.createStringBinding(
            () -> String.format("-fx-font-size: %dpx; -fx-text-fill: %s; -fx-font-weight: %s;", Math.round(size.getValue()), hex(ink.getValue()), bold.isSelected() ? "bold" : "normal"),
            size.valueProperty(), ink.valueProperty(), bold.selectedProperty()));
        Label sizeText = new Label();
        sizeText.textProperty().bind(size.valueProperty().asString("%.0f px"));
        VBox look = new VBox(10, new HBox(10, new Label("Size"), size, sizeText), new HBox(10, new Label("Ink"), ink, bold), preview);
        look.setPadding(new Insets(12));
        HBox.setHgrow(size, Priority.ALWAYS);

        // Shortcuts: a table that is edited in place.
        ObservableList<Shortcut> shortcuts = FXCollections.observableArrayList(
            new Shortcut("Save", "Ctrl+S", "Editor"), new Shortcut("Find", "Ctrl+F", "Editor"), new Shortcut("Quit", "Ctrl+Q", "Everywhere"));
        TableView<Shortcut> table = new TableView<>(shortcuts);
        table.setEditable(true);
        TableColumn<Shortcut, String> command = new TableColumn<>("Command");
        command.setCellValueFactory(data -> data.getValue().commandProperty());
        command.setEditable(false);
        TableColumn<Shortcut, String> key = new TableColumn<>("Key");
        key.setCellValueFactory(data -> data.getValue().keyProperty());
        key.setCellFactory(TextFieldTableCell.forTableColumn());
        TableColumn<Shortcut, String> scope = new TableColumn<>("Scope");
        scope.setCellValueFactory(data -> data.getValue().scopeProperty());
        scope.setCellFactory(ComboBoxTableCell.forTableColumn("Editor", "Everywhere"));
        scope.setPrefWidth(120);
        table.getColumns().add(command);
        table.getColumns().add(key);
        table.getColumns().add(scope);
        key.setOnEditCommit(event -> {
            event.getRowValue().keyProperty().set(event.getNewValue());
            status.setText(event.getRowValue().commandProperty().get() + " is now " + event.getNewValue() + ".");
        });

        // Advanced: an accordion.
        TextField proxy = new TextField();
        proxy.setPromptText("host:port");
        CheckBox telemetry = new CheckBox("Send usage statistics");
        TitledPane network = new TitledPane("Network", new VBox(8, new Label("Proxy"), proxy));
        TitledPane privacy = new TitledPane("Privacy", new VBox(8, telemetry));
        Accordion advanced = new Accordion(network, privacy);
        advanced.setExpandedPane(network);

        TabPane tabs = new TabPane(new Tab("General", form), new Tab("Appearance", look), new Tab("Shortcuts", table), new Tab("Advanced", advanced));
        tabs.setTabClosingPolicy(TabPane.TabClosingPolicy.UNAVAILABLE);

        // Everything that is set, as one text; it tells whether something was changed.
        summary.setEditable(false);
        summary.setPrefRowCount(4);
        summary.textProperty().bind(Bindings.createStringBinding(
            () -> name.getText() + ", port " + port.getText() + ", " + language.getValue() + ", " + startup.getValue() + "\n"
                + (autosave.isSelected() ? backups.getValue() + " backups" : "no backups") + " since " + since.getValue() + ", "
                + ((RadioButton) endings.getSelectedToggle()).getText() + " line ends\n"
                + Math.round(size.getValue()) + " px " + hex(ink.getValue()) + (bold.isSelected() ? " bold" : "") + (telemetry.isSelected() ? ", statistics" : "")
                + (proxy.getText().isEmpty() ? "" : ", proxy " + proxy.getText()),
            name.textProperty(), port.textProperty(), language.valueProperty(), startup.valueProperty(), autosave.selectedProperty(), backups.valueProperty(), since.valueProperty(),
            endings.selectedToggleProperty(), size.valueProperty(), ink.valueProperty(), bold.selectedProperty(), telemetry.selectedProperty(), proxy.textProperty()));
        saved = summary.getText();
        StringProperty savedText = new SimpleStringProperty(saved);
        BooleanBinding dirty = summary.textProperty().isNotEqualTo(savedText);

        Button apply = new Button("Apply");
        apply.setDefaultButton(true);
        apply.disableProperty().bind(dirty.not());
        apply.setOnAction(event -> {
            savedText.set(summary.getText());
            status.setText("Applied.");
        });
        Button reset = new Button("Reset");
        reset.disableProperty().bind(dirty.not());
        reset.setOnAction(event -> {
            name.setText("Ada");
            port.setText("8080");
            language.setValue("English");
            startup.setValue("Last session");
            autosave.setSelected(true);
            backups.getValueFactory().setValue(3);
            since.setValue(LocalDate.of(2024, 2, 29));
            unix.setSelected(true);
            size.setValue(14);
            ink.setValue(Color.DARKSLATEBLUE);
            bold.setSelected(false);
            telemetry.setSelected(false);
            proxy.clear();
            savedText.set(summary.getText());
            status.setText("Reset.");
        });
        dirty.addListener((observable, was, is) -> {
            if (is)
                status.setText("Changed.");
        });

        // Menus with items that are checked, and a second stage.
        CheckMenuItem showSummary = new CheckMenuItem("Summary");
        showSummary.setSelected(true);
        showSummary.setAccelerator(new KeyCodeCombination(KeyCode.M, KeyCombination.SHORTCUT_DOWN));
        summary.visibleProperty().bind(showSummary.selectedProperty());
        summary.managedProperty().bind(showSummary.selectedProperty());
        ToggleGroup sides = new ToggleGroup();
        RadioMenuItem top = new RadioMenuItem("Tabs at the top"), left = new RadioMenuItem("Tabs at the left");
        top.setToggleGroup(sides);
        left.setToggleGroup(sides);
        top.setSelected(true);
        sides.selectedToggleProperty().addListener((observable, was, is) -> tabs.setSide(is == left ? javafx.geometry.Side.LEFT : javafx.geometry.Side.TOP));
        MenuItem about = new MenuItem("About");
        about.setOnAction(event -> {
            Stage dialog = new Stage();
            dialog.initOwner(stage);
            dialog.initModality(Modality.WINDOW_MODAL);
            dialog.setTitle("About");
            Hyperlink link = new Hyperlink("Read the licence");
            Label answer = new Label();
            link.setOnAction(e -> answer.setText("MIT"));
            Button close = new Button("Close");
            close.setCancelButton(true);
            close.setOnAction(e -> dialog.close());
            VBox box = new VBox(10, new Label("Settings 1.0"), link, answer, close);
            box.setAlignment(Pos.CENTER);
            box.setPadding(new Insets(16));
            dialog.setScene(new Scene(box, 220, 160));
            dialog.setOnHidden(e -> status.setText("About was closed" + (link.isVisited() ? ", the licence was read." : ".")));
            dialog.show();
        });
        MenuBar bar = new MenuBar(new Menu("View", null, showSummary, new SeparatorMenuItem(), top, left), new Menu("Help", null, about));

        HBox buttons = new HBox(8, status, apply, reset);
        buttons.setAlignment(Pos.CENTER_RIGHT);
        HBox.setHgrow(status, Priority.ALWAYS);
        status.setMaxWidth(Double.MAX_VALUE);
        VBox south = new VBox(8, summary, buttons);
        south.setPadding(new Insets(8));
        BorderPane pane = new BorderPane(tabs, bar, null, south, null);
        stage.setTitle("Settings");
        stage.setScene(new Scene(pane, 520, 520));
        stage.show();
        stage.getScene().focusOwnerProperty().addListener((o, was, is) -> System.out.println("focus: " + (is == null ? "null" : is.getClass().getSimpleName() + (is instanceof Labeled l ? " '" + l.getText() + "'" : is instanceof TextInputControl c ? " [" + c.getText() + "]" : "") + " " + is.getStyleClass())));
        System.out.println("first: " + stage.getScene().getFocusOwner());
    }

    public static void main(String[] args) {
        launch(args);
    }
}
