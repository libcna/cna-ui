import java.util.ArrayList;
import java.util.List;
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.input.MouseButton;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.Duration;

public class MouseLab extends Application {
    static void log(String text) { System.out.println(text); }
    final List<Runnable> steps = new ArrayList<>();
    Robot robot;

    void step(String name, Runnable action) {
        steps.add(() -> { log("| " + name); action.run(); });
    }
    void run(int index) {
        if (index >= steps.size()) { Platform.exit(); return; }
        steps.get(index).run();
        PauseTransition pause = new PauseTransition(Duration.millis(350));
        pause.setOnFinished(e -> run(index + 1));
        pause.play();
    }
    void click(Node node, double fx, double fy, KeyCode... held) {
        Bounds b = node.localToScreen(node.getBoundsInLocal());
        robot.mouseMove(b.getMinX() + b.getWidth() * fx, b.getMinY() + b.getHeight() * fy);
        for (KeyCode code : held) robot.keyPress(code);
        robot.mouseClick(MouseButton.PRIMARY);
        for (KeyCode code : held) robot.keyRelease(code);
    }
    Node nth(Node parent, String selector, int index) {
        for (Node node : parent.lookupAll(selector)) {
            if (node instanceof IndexedCell<?> cell && cell.getIndex() == index) return node;
            if (!(node instanceof IndexedCell<?>) && node.lookup(".label") instanceof Labeled l && l.getText().equals(index == 0 ? "name" : index == 1 ? "group" : index == 11 ? "two" : "?")) return node;
        }
        throw new IllegalStateException(selector + " " + index);
    }

    @Override
    public void start(Stage stage) {
        robot = new Robot();
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c", "d", "e"));
        list.getSelectionModel().setSelectionMode(SelectionMode.MULTIPLE);
        list.setPrefHeight(150);
        TableView<String[]> table = new TableView<>(FXCollections.observableArrayList(new String[] {"b", "1"}, new String[] {"a", "2"}, new String[] {"c", "1"}));
        TableColumn<String[], String> name = new TableColumn<>("name"), group = new TableColumn<>("group");
        name.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()[0]));
        group.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()[1]));
        table.getColumns().add(name);
        table.getColumns().add(group);
        table.setPrefHeight(130);
        TreeItem<String> root = new TreeItem<>("root");
        TreeItem<String> a = new TreeItem<>("a");
        a.getChildren().add(new TreeItem<>("a1"));
        root.getChildren().add(a);
        root.getChildren().add(new TreeItem<>("b"));
        TreeView<String> tree = new TreeView<>(root);
        tree.setPrefHeight(120);
        TabPane tabs = new TabPane(new Tab("one", new Label("1")), new Tab("two", new Label("2")));
        Slider slider = new Slider(0, 100, 50);
        Spinner<Integer> spinner = new Spinner<>(0, 5, 3);
        TitledPane titled = new TitledPane("titled", new Label("in"));
        CheckBox check = new CheckBox("check");

        list.getSelectionModel().getSelectedIndices().addListener((javafx.beans.Observable o) -> log("list selected " + list.getSelectionModel().getSelectedIndices()));
        list.getFocusModel().focusedIndexProperty().addListener((o, x, y) -> log("list focused " + y));
        table.getSortOrder().addListener((javafx.beans.Observable o) -> { StringBuilder s = new StringBuilder("table sort"); for (TableColumn<String[], ?> c : table.getSortOrder()) s.append(" " + c.getText() + " " + c.getSortType()); log(s.toString()); });
        name.sortTypeProperty().addListener((o, x, y) -> log("name sort type " + y));
        group.sortTypeProperty().addListener((o, x, y) -> log("group sort type " + y));
        table.getItems().addListener((javafx.beans.Observable o) -> { StringBuilder s = new StringBuilder("table items"); for (String[] row : table.getItems()) s.append(" " + row[0]); log(s.toString()); });
        table.getSelectionModel().selectedIndexProperty().addListener((o, x, y) -> log("table selected " + y));
        tree.getSelectionModel().selectedIndexProperty().addListener((o, x, y) -> log("tree selected " + y));
        tree.expandedItemCountProperty().addListener((o, x, y) -> log("tree rows " + y));
        tabs.getSelectionModel().selectedIndexProperty().addListener((o, x, y) -> log("tabs selected " + y));
        slider.valueProperty().addListener((o, x, y) -> log("slider value " + Math.round(y.doubleValue())));
        spinner.valueProperty().addListener((o, x, y) -> log("spinner value " + y));
        titled.expandedProperty().addListener((o, x, y) -> log("titled expanded " + y));
        check.selectedProperty().addListener((o, x, y) -> log("check selected " + y));

        VBox box = new VBox(4, list, table, tree, tabs, slider, spinner, titled, check);
        stage.setTitle("MouseLab");
        stage.setScene(new Scene(box, 300, 760));
        stage.setX(0);
        stage.setY(0);
        stage.show();
        stage.getScene().focusOwnerProperty().addListener((o, was, is) -> log("focus " + (is == null ? "null" : is instanceof Labeled l ? l.getText() : is.getClass().getSimpleName())));

        step("list click b", () -> click(nth(list, ".list-cell", 1), 0.5, 0.5));
        step("list ctrl+click d", () -> click(nth(list, ".list-cell", 3), 0.5, 0.5, KeyCode.CONTROL));
        step("list shift+click e", () -> click(nth(list, ".list-cell", 4), 0.5, 0.5, KeyCode.SHIFT));
        step("list ctrl+click d", () -> click(nth(list, ".list-cell", 3), 0.5, 0.5, KeyCode.CONTROL));
        step("list click a", () -> click(nth(list, ".list-cell", 0), 0.5, 0.5));
        step("list click below the rows", () -> click(list, 0.5, 0.95));
        step("table click row 1", () -> click(nth(table, ".table-row-cell", 1), 0.3, 0.5));
        step("table click header name", () -> click(nth(table, ".column-header", 0), 0.5, 0.5));
        step("table click header name", () -> click(nth(table, ".column-header", 0), 0.5, 0.5));
        step("table shift+click header group", () -> click(nth(table, ".column-header", 1), 0.5, 0.5, KeyCode.SHIFT));
        step("table click header name", () -> click(nth(table, ".column-header", 0), 0.5, 0.5));
        step("table click header group", () -> click(nth(table, ".column-header", 1), 0.5, 0.5));
        step("tree click arrow of root", () -> click(nth(tree, ".tree-cell", 0).lookup(".tree-disclosure-node"), 0.5, 0.5));
        step("tree click a", () -> click(nth(tree, ".tree-cell", 1), 0.5, 0.5));
        step("tree double click a", () -> { click(nth(tree, ".tree-cell", 1), 0.5, 0.5); robot.mouseClick(MouseButton.PRIMARY); });
        step("tree click b", () -> click(nth(tree, ".tree-cell", tree.getExpandedItemCount() - 1), 0.5, 0.5));
        step("tree click arrow of a", () -> click(nth(tree, ".tree-cell", 1).lookup(".tree-disclosure-node"), 0.5, 0.5));
        step("tabs click two", () -> click(nth(tabs, ".tab", 11), 0.5, 0.5));
        step("slider click at three quarters", () -> click(slider.lookup(".track"), 0.75, 0.5));
        step("slider click at the start", () -> click(slider.lookup(".track"), 0.02, 0.5));
        step("spinner click up", () -> click(spinner.lookup(".increment-arrow-button"), 0.5, 0.5));
        step("spinner click down", () -> click(spinner.lookup(".decrement-arrow-button"), 0.5, 0.5));
        step("titled click title", () -> click(titled.lookup(".title"), 0.5, 0.5));
        step("titled click arrow", () -> click(titled.lookup(".arrow-button"), 0.5, 0.5));
        step("check click", () -> click(check, 0.1, 0.5));
        step("end", () -> {});
        PauseTransition start = new PauseTransition(Duration.millis(700));
        start.setOnFinished(e -> run(0));
        start.play();
    }
    public static void main(String[] args) { launch(args); }
}
