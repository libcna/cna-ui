import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SelectionLab2 extends Application {
    static StringBuilder log = new StringBuilder();
    static void step(String name, Runnable action) {
        log.setLength(0);
        try { action.run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
        System.out.println(name + ": " + (log.length() == 0 ? "nothing" : log.toString().trim()));
    }
    static String change(ListChangeListener.Change<?> c) {
        StringBuilder s = new StringBuilder();
        while (c.next()) {
            if (c.wasPermutated()) s.append("perm[").append(c.getFrom()).append(',').append(c.getTo()).append(")");
            else if (c.wasReplaced()) s.append("repl[").append(c.getFrom()).append(',').append(c.getTo()).append(")-").append(c.getRemoved()).append('+').append(c.getAddedSubList());
            else if (c.wasRemoved()) s.append("rem@").append(c.getFrom()).append(c.getRemoved());
            else if (c.wasAdded()) s.append("add[").append(c.getFrom()).append(',').append(c.getTo()).append(")").append(c.getAddedSubList());
            else s.append("upd");
            s.append(';');
        }
        return s.toString();
    }
    @Override public void start(Stage stage) {
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c", "d", "e"));
        ComboBox<String> combo = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c"));
        ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("a", "b", "c"));
        ComboBox<String> editable = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c"));
        editable.setEditable(true);
        stage.setScene(new Scene(new VBox(list, combo, choice, editable), 200, 400));
        stage.show();
        MultipleSelectionModel<String> m = list.getSelectionModel();
        m.selectedIndexProperty().addListener((o, a, b) -> log.append("index ").append(a).append("->").append(b).append(" (item now ").append(m.getSelectedItem()).append(") "));
        m.selectedItemProperty().addListener((o, a, b) -> log.append("item ").append(a).append("->").append(b).append(" (index now ").append(m.getSelectedIndex()).append(") "));
        m.getSelectedIndices().addListener((ListChangeListener<Integer>) c -> log.append("indices ").append(change(c)).append(" (index now ").append(m.getSelectedIndex()).append(") "));
        m.getSelectedItems().addListener((ListChangeListener<String>) c -> log.append("items ").append(change(c)).append(' '));
        list.getFocusModel().focusedIndexProperty().addListener((o, a, b) -> log.append("focus ").append(a).append("->").append(b).append(' '));
        Runnable state = () -> System.out.println("state: index " + m.getSelectedIndex() + " item " + m.getSelectedItem() + " indices " + m.getSelectedIndices() + " items " + m.getSelectedItems() + " focus " + list.getFocusModel().getFocusedIndex());
        System.out.println("# list in the middle, single");
        step("select(2)", () -> m.select(2));
        step("selectNext", () -> m.selectNext());
        step("selectPrevious", () -> m.selectPrevious());
        step("selectPrevious", () -> m.selectPrevious());
        step("clearSelection", () -> m.clearSelection());
        step("selectPrevious from nothing", () -> m.selectPrevious());
        state.run();
        step("select(2)", () -> m.select(2));
        step("setItems other content", () -> list.setItems(FXCollections.observableArrayList("x", "y", "z", "w")));
        state.run();
        step("setItems shorter", () -> list.setItems(FXCollections.observableArrayList("p", "q")));
        state.run();
        step("select(1) then setItems(null)", () -> { m.select(1); list.setItems(null); });
        state.run();
        step("setItems back", () -> list.setItems(FXCollections.observableArrayList("a", "b", "c", "d", "e")));
        state.run();
        System.out.println("# list in the middle, multiple");
        m.setSelectionMode(SelectionMode.MULTIPLE);
        step("selectIndices(1,2,3)", () -> m.selectIndices(1, 2, 3));
        step("selectPrevious", () -> m.selectPrevious());
        step("selectNext", () -> m.selectNext());
        step("clearSelection(3)", () -> m.clearSelection(3));
        state.run();
        step("clearSelection(1)", () -> m.clearSelection(1));
        state.run();
        step("select(c)", () -> m.select("c"));
        step("select(e)", () -> m.select("e"));
        state.run();
        step("add in the middle", () -> list.getItems().add(3, "X"));
        state.run();
        step("remove c", () -> list.getItems().remove("c"));
        state.run();
        step("setItems other content", () -> list.setItems(FXCollections.observableArrayList("x", "y", "z", "w", "v")));
        state.run();

        System.out.println("# combo box in a scene");
        SingleSelectionModel<String> cm = combo.getSelectionModel();
        cm.selectedIndexProperty().addListener((o, a, b) -> log.append("index ").append(a).append("->").append(b).append(" (value now ").append(combo.getValue()).append(") "));
        cm.selectedItemProperty().addListener((o, a, b) -> log.append("item ").append(a).append("->").append(b).append(' '));
        combo.valueProperty().addListener((o, a, b) -> log.append("value ").append(a).append("->").append(b).append(" (index now ").append(cm.getSelectedIndex()).append(") "));
        combo.setOnAction(e -> log.append("action(value ").append(combo.getValue()).append(" index ").append(cm.getSelectedIndex()).append(") "));
        Runnable cstate = () -> System.out.println("state: index " + cm.getSelectedIndex() + " item " + cm.getSelectedItem() + " value " + combo.getValue());
        step("select(1)", () -> cm.select(1));
        step("setValue(c)", () -> combo.setValue("c"));
        step("setValue(c) again", () -> combo.setValue("c"));
        step("setValue(zzz)", () -> combo.setValue("zzz"));
        step("select(b)", () -> cm.select("b"));
        step("clearSelection", () -> cm.clearSelection());
        step("select(2), items replaced with c in them", () -> { cm.select(2); combo.getItems().setAll("c", "d"); });
        cstate.run();
        step("items replaced without it", () -> combo.getItems().setAll("m", "n"));
        cstate.run();
        step("select(0) then setItems", () -> { cm.select(0); combo.setItems(FXCollections.observableArrayList("m", "k")); });
        cstate.run();
        step("remove the selected", () -> combo.getItems().remove("m"));
        cstate.run();
        step("select(0) then clear", () -> { cm.select(0); combo.getItems().clear(); });
        cstate.run();

        System.out.println("# editable combo box");
        editable.valueProperty().addListener((o, a, b) -> log.append("value ").append(a).append("->").append(b).append(' '));
        editable.getSelectionModel().selectedIndexProperty().addListener((o, a, b) -> log.append("index ").append(a).append("->").append(b).append(' '));
        editable.getEditor().textProperty().addListener((o, a, b) -> log.append("text '").append(a).append("'->'").append(b).append("' "));
        editable.setOnAction(e -> log.append("action "));
        step("select(1)", () -> editable.getSelectionModel().select(1));
        step("setValue(free)", () -> editable.setValue("free"));
        step("editor text", () -> editable.getEditor().setText("typed"));
        System.out.println("state: value " + editable.getValue() + " text " + editable.getEditor().getText() + " index " + editable.getSelectionModel().getSelectedIndex());
        step("commitValue", () -> editable.commitValue());
        System.out.println("state: value " + editable.getValue() + " text " + editable.getEditor().getText() + " index " + editable.getSelectionModel().getSelectedIndex());
        step("cancelEdit after typing", () -> { editable.getEditor().setText("again"); editable.cancelEdit(); });
        System.out.println("state: value " + editable.getValue() + " text " + editable.getEditor().getText());

        System.out.println("# choice box in a scene");
        SingleSelectionModel<String> hm = choice.getSelectionModel();
        hm.selectedIndexProperty().addListener((o, a, b) -> log.append("index ").append(a).append("->").append(b).append(' '));
        hm.selectedItemProperty().addListener((o, a, b) -> log.append("item ").append(a).append("->").append(b).append(' '));
        choice.valueProperty().addListener((o, a, b) -> log.append("value ").append(a).append("->").append(b).append(' '));
        choice.setOnAction(e -> log.append("action(value ").append(choice.getValue()).append(") "));
        step("select(1)", () -> hm.select(1));
        step("setValue(c)", () -> choice.setValue("c"));
        step("setValue(c) again", () -> choice.setValue("c"));
        step("clearSelection", () -> hm.clearSelection());
        step("setValue(null)", () -> { choice.setValue("a"); choice.setValue(null); });
        System.out.println("state: index " + hm.getSelectedIndex() + " item " + hm.getSelectedItem() + " value " + choice.getValue());
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
