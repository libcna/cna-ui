// SPDX-License-Identifier: MIT
// JavaFX 21: the pseudo-classes that controls and the parts of their skins are in, in several states, after the pulses have
// laid them out.

import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.css.PseudoClass;
import javafx.geometry.Orientation;
import javafx.geometry.Side;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.FlowPane;
import javafx.stage.Stage;
import javafx.util.Duration;

import java.util.ArrayList;
import java.util.List;
import java.util.TreeSet;

public class PseudoClassLab extends Application {
    static String states(Node n) {
        TreeSet<String> names = new TreeSet<>();
        for (PseudoClass p : n.getPseudoClassStates()) names.add(p.getPseudoClassName());
        return names.toString();
    }
    static void say(String name, Node n) { System.out.println(name + ": " + (n == null ? "none" : states(n))); }
    static List<Node> cells(Node parent, String selector) {
        List<Node> found = new ArrayList<>(parent.lookupAll(selector));
        found.removeIf(n -> !n.isVisible());
        found.sort((x, y) -> Integer.compare(((IndexedCell<?>) x).getIndex() < 0 ? 999 : ((IndexedCell<?>) x).getIndex(), ((IndexedCell<?>) y).getIndex() < 0 ? 999 : ((IndexedCell<?>) y).getIndex()));
        return found;
    }

    @Override
    public void start(Stage stage) {
        Button def = new Button("default"), cancel = new Button("cancel"), disabled = new Button("disabled"), armed = new Button("armed");
        def.setDefaultButton(true);
        cancel.setCancelButton(true);
        disabled.setDisable(true);
        CheckBox checked = new CheckBox("checked"), undetermined = new CheckBox("undetermined");
        checked.setSelected(true);
        undetermined.setAllowIndeterminate(true);
        undetermined.setIndeterminate(true);
        RadioButton radio = new RadioButton("radio");
        radio.setSelected(true);
        ToggleButton toggle = new ToggleButton("toggle");
        toggle.setSelected(true);
        TextField readonly = new TextField("readonly");
        readonly.setEditable(false);
        TextField focused = new TextField("focused");
        Hyperlink visited = new Hyperlink("visited");
        visited.setVisited(true);
        TitledPane open = new TitledPane("open", new Label("x")), closed = new TitledPane("closed", new Label("y"));
        closed.setExpanded(false);
        Slider vertical = new Slider();
        vertical.setOrientation(Orientation.VERTICAL);
        vertical.setPrefHeight(60);
        ScrollBar bar = new ScrollBar();
        Separator separator = new Separator(Orientation.VERTICAL);
        SplitPane split = new SplitPane(new Label("a"), new Label("b"));
        split.setOrientation(Orientation.VERTICAL);
        ProgressBar progress = new ProgressBar(-1);
        ProgressIndicator indicator = new ProgressIndicator(0.5);
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("one", "two"));
        list.setPrefSize(100, 100);
        list.getSelectionModel().select(0);
        TreeItem<String> root = new TreeItem<>("root"), branch = new TreeItem<>("branch");
        branch.getChildren().add(new TreeItem<>("leaf"));
        root.getChildren().addAll(branch, new TreeItem<>("lone"));
        root.setExpanded(true);
        TreeView<String> tree = new TreeView<>(root);
        tree.setPrefSize(120, 120);
        TabPane tabs = new TabPane(new Tab("first"), new Tab("second"));
        tabs.setSide(Side.LEFT);
        tabs.setPrefSize(150, 80);
        ComboBox<String> editableCombo = new ComboBox<>(FXCollections.observableArrayList("x"));
        editableCombo.setEditable(true);
        ScrollPane pannable = new ScrollPane(new Label("content"));
        pannable.setPannable(true);
        pannable.setFitToWidth(true);
        pannable.setPrefSize(80, 40);
        Accordion accordion = new Accordion(new TitledPane("in", new Label("z")));
        FlowPane pane = new FlowPane(def, cancel, disabled, armed, checked, undetermined, radio, toggle, readonly, focused, visited, open, closed, vertical, bar, separator, split, progress,
                indicator, list, tree, tabs, editableCombo, pannable, accordion);
        stage.setScene(new Scene(pane, 900, 700));
        stage.show();
        Timeline steps = new Timeline(
            new KeyFrame(Duration.millis(100), e -> { focused.requestFocus(); armed.arm(); }),
            new KeyFrame(Duration.millis(300), e -> {
                for (Node n : new Node[]{def, cancel, disabled, armed, checked, undetermined, radio, toggle, readonly, focused, visited, open, closed, vertical, bar, separator, split, progress, indicator, list, tree, tabs, editableCombo, pannable, accordion})
                    say(n.getClass().getSimpleName() + " '" + (n instanceof Labeled l ? l.getText() : n instanceof TextField t ? t.getText() : "") + "'", n);
                say("CheckBox box", checked.lookup(".box"));
                say("TitledPane title", open.lookup(".title"));
                say("Slider thumb", vertical.lookup(".thumb"));
                say("SplitPane divider", split.lookup(".split-pane-divider"));
                int i = 0;
                for (Node cell : cells(list, ".list-cell")) say("list cell " + i++, cell);
                i = 0;
                for (Node cell : cells(tree, ".tree-cell")) say("tree cell " + i++, cell);
                i = 0;
                for (Node tab : tabs.lookupAll(".tab")) say("tab " + i++, tab);
                say("tab header area", tabs.lookup(".tab-header-area"));
                Platform.exit();
            }));
        steps.play();
    }
}
