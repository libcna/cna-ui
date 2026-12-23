import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.collections.ObservableList;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

/** What selection models report, step by step: every change of the index, the item and the list of indices. */
public class SelectionLab extends Application {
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
    static <T> void watch(String tag, MultipleSelectionModel<T> m, FocusModel<T> f) {
        m.selectedIndexProperty().addListener((o, a, b) -> log.append(tag).append("index ").append(a).append("->").append(b).append(' '));
        m.selectedItemProperty().addListener((o, a, b) -> log.append(tag).append("item ").append(a).append("->").append(b).append(' '));
        m.getSelectedIndices().addListener((ListChangeListener<Integer>) c -> log.append(tag).append("indices ").append(change(c)).append(' '));
        m.getSelectedItems().addListener((ListChangeListener<T>) c -> log.append(tag).append("items ").append(change(c)).append(' '));
        if (f != null) f.focusedIndexProperty().addListener((o, a, b) -> log.append(tag).append("focus ").append(a).append("->").append(b).append(' '));
    }
    static <T> String state(MultipleSelectionModel<T> m, FocusModel<T> f) {
        return "index " + m.getSelectedIndex() + " item " + m.getSelectedItem() + " indices " + m.getSelectedIndices() + " items " + m.getSelectedItems() + (f != null ? " focus " + f.getFocusedIndex() : "");
    }

    @Override public void start(Stage stage) {
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c", "d", "e"));
        ObservableList<String> items = list.getItems();
        MultipleSelectionModel<String> m = list.getSelectionModel();
        stage.setScene(new Scene(new VBox(list), 200, 300));
        stage.show();
        watch("", m, list.getFocusModel());
        System.out.println("# list, single");
        step("select(1)", () -> m.select(1));
        step("select(1) again", () -> m.select(1));
        step("select(3)", () -> m.select(3));
        step("select(c)", () -> m.select("c"));
        step("select(nothing)", () -> m.select("zzz"));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("select(-1)", () -> m.select(-1));
        step("select(9)", () -> m.select(9));
        step("selectNext", () -> m.selectNext());
        step("selectPrevious", () -> m.selectPrevious());
        step("selectFirst", () -> m.selectFirst());
        step("selectPrevious at 0", () -> m.selectPrevious());
        step("selectLast", () -> m.selectLast());
        step("selectNext at end", () -> m.selectNext());
        step("clearAndSelect(2)", () -> m.clearAndSelect(2));
        step("clearSelection(1)", () -> m.clearSelection(1));
        step("clearSelection(2)", () -> m.clearSelection(2));
        step("selectIndices(1,3)", () -> m.selectIndices(1, 3));
        step("selectAll", () -> m.selectAll());
        step("selectRange(1,3)", () -> m.selectRange(1, 3));
        step("clearSelection", () -> m.clearSelection());
        System.out.println("state: " + state(m, list.getFocusModel()));

        System.out.println("# list, multiple");
        m.setSelectionMode(SelectionMode.MULTIPLE);
        step("select(1)", () -> m.select(1));
        step("select(3)", () -> m.select(3));
        step("select(1) again", () -> m.select(1));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("selectIndices(0,2,4)", () -> m.selectIndices(0, 2, 4));
        step("clearSelection(2)", () -> m.clearSelection(2));
        step("clearSelection(4)", () -> m.clearSelection(4));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("clearAndSelect(2)", () -> m.clearAndSelect(2));
        step("selectRange(0,3)", () -> m.selectRange(0, 3));
        step("selectRange(4,1)", () -> m.selectRange(4, 1));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("selectAll", () -> m.selectAll());
        step("selectAll again", () -> m.selectAll());
        step("clearSelection", () -> m.clearSelection());
        step("selectIndices(3,1,1,9,-1)", () -> m.selectIndices(3, 1, 1, 9, -1));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("selectNext", () -> m.selectNext());
        step("selectPrevious", () -> m.selectPrevious());
        step("selectFirst", () -> m.selectFirst());
        step("selectLast", () -> m.selectLast());
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("mode SINGLE", () -> m.setSelectionMode(SelectionMode.SINGLE));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("mode MULTIPLE", () -> m.setSelectionMode(SelectionMode.MULTIPLE));

        System.out.println("# list, items change (multiple, 1 and 3 selected)");
        step("prepare", () -> { m.clearSelection(); m.selectIndices(1, 3); });
        step("add at 0", () -> items.add(0, "x"));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("add at end", () -> items.add("y"));
        step("remove before", () -> items.remove(0));
        step("remove selected b", () -> items.remove("b"));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("remove last selected", () -> items.remove("d"));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("select(1)", () -> m.select(1));
        step("set(1)", () -> items.set(1, "C"));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("sort reversed", () -> items.sort(java.util.Comparator.reverseOrder()));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("setAll", () -> items.setAll("p", "q", "r"));
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("select(2)", () -> m.select(2));
        step("clear", () -> items.clear());
        System.out.println("state: " + state(m, list.getFocusModel()));
        step("setItems", () -> list.setItems(FXCollections.observableArrayList("k", "l", "m")));
        step("select(1)", () -> m.select(1));
        step("setItems again", () -> list.setItems(FXCollections.observableArrayList("k", "l", "m")));
        System.out.println("state: " + state(m, list.getFocusModel()));

        System.out.println("# focus model");
        FocusModel<String> f = list.getFocusModel();
        step("focus(2)", () -> f.focus(2));
        step("focus(9)", () -> f.focus(9));
        step("focusNext", () -> f.focusNext());
        step("focus(0) focusPrevious", () -> { f.focus(0); f.focusPrevious(); });
        step("select(1)", () -> m.select(1));
        step("focus(-1)", () -> f.focus(-1));
        System.out.println("state: " + state(m, f) + " focused item " + f.getFocusedItem() + " isFocused(1) " + f.isFocused(1));

        System.out.println("# combo box");
        ComboBox<String> combo = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c"));
        SingleSelectionModel<String> cm = combo.getSelectionModel();
        cm.selectedIndexProperty().addListener((o, a, b) -> log.append("index ").append(a).append("->").append(b).append(' '));
        cm.selectedItemProperty().addListener((o, a, b) -> log.append("item ").append(a).append("->").append(b).append(' '));
        combo.valueProperty().addListener((o, a, b) -> log.append("value ").append(a).append("->").append(b).append(' '));
        combo.setOnAction(e -> log.append("action "));
        step("select(1)", () -> cm.select(1));
        step("setValue(c)", () -> combo.setValue("c"));
        step("setValue(zzz)", () -> combo.setValue("zzz"));
        System.out.println("state: index " + cm.getSelectedIndex() + " item " + cm.getSelectedItem() + " value " + combo.getValue());
        step("select(0)", () -> cm.select(0));
        step("remove a", () -> combo.getItems().remove("a"));
        System.out.println("state: index " + cm.getSelectedIndex() + " item " + cm.getSelectedItem() + " value " + combo.getValue());
        step("select(1)", () -> cm.select(1));
        step("add at 0", () -> combo.getItems().add(0, "x"));
        System.out.println("state: index " + cm.getSelectedIndex() + " item " + cm.getSelectedItem() + " value " + combo.getValue());
        step("clearSelection", () -> cm.clearSelection());
        step("setValue(b)", () -> combo.setValue("b"));
        step("setValue(null)", () -> combo.setValue(null));
        step("selectLast", () -> cm.selectLast());
        step("setAll", () -> combo.getItems().setAll("m", "n"));
        System.out.println("state: index " + cm.getSelectedIndex() + " item " + cm.getSelectedItem() + " value " + combo.getValue());

        System.out.println("# choice box");
        ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("a", "b", "c"));
        SingleSelectionModel<String> hm = choice.getSelectionModel();
        hm.selectedIndexProperty().addListener((o, a, b) -> log.append("index ").append(a).append("->").append(b).append(' '));
        hm.selectedItemProperty().addListener((o, a, b) -> log.append("item ").append(a).append("->").append(b).append(' '));
        choice.valueProperty().addListener((o, a, b) -> log.append("value ").append(a).append("->").append(b).append(' '));
        choice.setOnAction(e -> log.append("action "));
        step("select(1)", () -> hm.select(1));
        step("setValue(c)", () -> choice.setValue("c"));
        step("setValue(zzz)", () -> choice.setValue("zzz"));
        System.out.println("state: index " + hm.getSelectedIndex() + " item " + hm.getSelectedItem() + " value " + choice.getValue());
        step("select(0)", () -> hm.select(0));
        step("remove a", () -> choice.getItems().remove("a"));
        System.out.println("state: index " + hm.getSelectedIndex() + " item " + hm.getSelectedItem() + " value " + choice.getValue());
        step("select(1) add at 0", () -> { hm.select(1); choice.getItems().add(0, "x"); });
        System.out.println("state: index " + hm.getSelectedIndex() + " item " + hm.getSelectedItem() + " value " + choice.getValue());
        step("setAll", () -> choice.getItems().setAll("m", "n"));
        System.out.println("state: index " + hm.getSelectedIndex() + " item " + hm.getSelectedItem() + " value " + choice.getValue());

        System.out.println("# tab pane");
        Tab t1 = new Tab("one"), t2 = new Tab("two"), t3 = new Tab("three");
        TabPane tabs = new TabPane(t1, t2, t3);
        SingleSelectionModel<Tab> tm = tabs.getSelectionModel();
        tm.selectedIndexProperty().addListener((o, a, b) -> log.append("index ").append(a).append("->").append(b).append(' '));
        tm.selectedItemProperty().addListener((o, a, b) -> log.append("item ").append(a == null ? null : a.getText()).append("->").append(b == null ? null : b.getText()).append(' '));
        for (Tab t : new Tab[] {t1, t2, t3}) {
            t.selectedProperty().addListener((o, a, b) -> log.append(t.getText()).append(b ? " selected " : " unselected "));
            t.setOnSelectionChanged(e -> log.append(t.getText()).append(" event "));
            t.setOnClosed(e -> log.append(t.getText()).append(" closed "));
        }
        System.out.println("state: index " + tm.getSelectedIndex() + " item " + tm.getSelectedItem().getText());
        step("select(2)", () -> tm.select(2));
        step("select(t1)", () -> tm.select(t1));
        step("remove selected t1", () -> tabs.getTabs().remove(t1));
        System.out.println("state: index " + tm.getSelectedIndex() + " item " + tm.getSelectedItem().getText());
        step("select(1) remove first", () -> { tm.select(1); tabs.getTabs().remove(0); });
        System.out.println("state: index " + tm.getSelectedIndex() + " item " + tm.getSelectedItem().getText());
        step("add at 0", () -> tabs.getTabs().add(0, t1));
        System.out.println("state: index " + tm.getSelectedIndex() + " item " + tm.getSelectedItem().getText());
        step("remove last selected", () -> tabs.getTabs().remove(t3));
        System.out.println("state: index " + tm.getSelectedIndex() + " item " + tm.getSelectedItem().getText());
        step("clear", () -> tabs.getTabs().clear());
        System.out.println("state: index " + tm.getSelectedIndex() + " item " + tm.getSelectedItem());
        step("add to empty", () -> tabs.getTabs().addAll(t2, t3));
        System.out.println("state: index " + tm.getSelectedIndex() + " item " + (tm.getSelectedItem() == null ? null : tm.getSelectedItem().getText()));

        System.out.println("# toggle group");
        ToggleGroup group = new ToggleGroup();
        RadioButton r1 = new RadioButton("r1"), r2 = new RadioButton("r2");
        ToggleButton b3 = new ToggleButton("b3");
        group.selectedToggleProperty().addListener((o, a, b) -> log.append("toggle ").append(a == null ? null : ((Labeled) a).getText()).append("->").append(b == null ? null : ((Labeled) b).getText()).append(' '));
        for (ToggleButton t : new ToggleButton[] {r1, r2, b3}) {
            t.selectedProperty().addListener((o, a, b) -> log.append(t.getText()).append(b ? " on " : " off "));
            t.setOnAction(e -> log.append(t.getText()).append(" action "));
        }
        step("r1 selected before the group", () -> r1.setSelected(true));
        step("join the group", () -> { r1.setToggleGroup(group); r2.setToggleGroup(group); b3.setToggleGroup(group); });
        step("r2.setSelected(true)", () -> r2.setSelected(true));
        step("selectToggle(b3)", () -> group.selectToggle(b3));
        step("b3.setSelected(false)", () -> b3.setSelected(false));
        step("r1.fire", () -> r1.fire());
        step("r1.fire again", () -> r1.fire());
        step("b3.fire", () -> b3.fire());
        step("b3.fire again", () -> b3.fire());
        step("r2 on, leaves the group", () -> { r2.setSelected(true); r2.setToggleGroup(null); });
        System.out.println("state: toggle " + (group.getSelectedToggle() == null ? null : ((Labeled) group.getSelectedToggle()).getText()) + " r1 " + r1.isSelected() + " r2 " + r2.isSelected() + " b3 " + b3.isSelected() + " toggles " + group.getToggles().size());
        step("selectToggle(null)", () -> { group.selectToggle(r1); group.selectToggle(null); });
        step("selected toggle joins", () -> { ToggleButton n = new ToggleButton("n"); n.setSelected(true); group.selectToggle(r1); n.setToggleGroup(group); log.append("now ").append(((Labeled) group.getSelectedToggle()).getText()).append(" r1 ").append(r1.isSelected()).append(' '); });
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
