import javafx.application.Application;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class KeyLab2 extends Application {
    static void log(String text) { System.out.println(text); }
    @Override
    public void start(Stage stage) {
        TextField field = new TextField("hello world foo");
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c", "d", "e"));
        list.getSelectionModel().setSelectionMode(SelectionMode.MULTIPLE);
        list.setPrefHeight(130);
        TreeItem<String> root = new TreeItem<>("root");
        TreeItem<String> a = new TreeItem<>("a"), b = new TreeItem<>("b");
        a.getChildren().add(new TreeItem<>("a1"));
        a.getChildren().add(new TreeItem<>("a2"));
        root.getChildren().add(a);
        root.getChildren().add(b);
        TreeView<String> tree = new TreeView<>(root);
        tree.setPrefHeight(130);
        TabPane tabs = new TabPane(new Tab("one", new Label("1")), new Tab("two", new Label("2")), new Tab("three", new Label("3")));
        MenuButton menu = new MenuButton("menu");
        MenuItem first = new MenuItem("first"), second = new MenuItem("second");
        menu.getItems().addAll(first, second);
        first.setOnAction(e -> log("first fired"));
        second.setOnAction(e -> log("second fired"));
        TextArea area = new TextArea("one two\nthree four\nfive");
        area.setPrefRowCount(3);
        field.textProperty().addListener((o, x, y) -> log("field text '" + y + "'"));
        field.selectionProperty().addListener((o, x, y) -> log("field selection " + y.getStart() + "-" + y.getEnd()));
        field.caretPositionProperty().addListener((o, x, y) -> log("field caret " + y));
        list.getSelectionModel().getSelectedIndices().addListener((javafx.beans.Observable o) -> log("list selected " + list.getSelectionModel().getSelectedIndices()));
        list.getFocusModel().focusedIndexProperty().addListener((o, x, y) -> log("list focused " + y));
        tree.getSelectionModel().selectedIndexProperty().addListener((o, x, y) -> log("tree selected " + y));
        tree.expandedItemCountProperty().addListener((o, x, y) -> log("tree rows " + y));
        tabs.getSelectionModel().selectedIndexProperty().addListener((o, x, y) -> log("tabs selected " + y));
        menu.showingProperty().addListener((o, x, y) -> log("menu showing " + y));
        area.textProperty().addListener((o, x, y) -> log("area text '" + y.replace("\n", "/") + "'"));
        area.selectionProperty().addListener((o, x, y) -> log("area selection " + y.getStart() + "-" + y.getEnd()));
        area.caretPositionProperty().addListener((o, x, y) -> log("area caret " + y));
        VBox box = new VBox(4, field, list, tree, tabs, menu, area);
        stage.setTitle("KeyLab2");
        stage.setScene(new Scene(box, 300, 640));
        stage.show();
        stage.getScene().focusOwnerProperty().addListener((o, was, is) -> log("focus " + (is == null ? "null" : is instanceof Labeled l ? l.getText() : is.getClass().getSimpleName())));
        javafx.scene.Node[] targets = {field, list, tree, tabs, menu, area};
        String[] names = {"field", "list", "tree", "tabs", "menu", "area"};
        int[] next = {0};
        stage.getScene().addEventFilter(javafx.scene.input.KeyEvent.KEY_PRESSED, e -> {
            if (e.getCode() == javafx.scene.input.KeyCode.F12)
                log("--");
            if (e.getCode() == javafx.scene.input.KeyCode.F11) {
                log("== " + names[next[0]]);
                targets[next[0]++].requestFocus();
                if (next[0] == 1) { field.positionCaret(0); }
                if (next[0] == 6) { area.positionCaret(0); }
                e.consume();
            }
        });
    }
    public static void main(String[] args) { launch(args); }
}
