// SPDX-License-Identifier: MIT
// JavaFX 21: where Tab and Shift+Tab take the focus through a scene of many kinds of nodes: disabled, invisible, not traversable,
// radio buttons of a group, a tab pane, a scroll pane, titled panes open and closed, an editable combo box and spinner, a list,
// a tool bar. Keys pressed by a Robot.

import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.HBox;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.Duration;

import java.util.ArrayList;
import java.util.List;

public class TraversalLab extends Application {
    static <T extends Node> T id(T node, String id) { node.setId(id); return node; }
    static String name(Node n) {
        for (Node at = n; at != null; at = at.getParent())
            if (at.getId() != null) return at.getId() + (at == n ? "" : " (inside)");
        return n == null ? "null" : n.getClass().getSimpleName();
    }

    @Override
    public void start(Stage stage) {
        Button disabled = id(new Button("disabled"), "disabled");
        disabled.setDisable(true);
        Button hidden = id(new Button("hidden"), "hidden");
        hidden.setVisible(false);
        Button skipped = id(new Button("skipped"), "skipped");
        skipped.setFocusTraversable(false);
        ToggleGroup group = new ToggleGroup();
        RadioButton r1 = id(new RadioButton("r1"), "r1"), r2 = id(new RadioButton("r2"), "r2"), r3 = id(new RadioButton("r3"), "r3");
        for (RadioButton r : new RadioButton[]{r1, r2, r3}) r.setToggleGroup(group);
        r2.setSelected(true);
        TabPane tabs = id(new TabPane(new Tab("a", id(new TextField("in a"), "inTabA")), new Tab("b", id(new TextField("in b"), "inTabB"))), "tabs");
        tabs.setPrefHeight(80);
        ScrollPane scroll = id(new ScrollPane(id(new Button("in scroll"), "inScroll")), "scroll");
        scroll.setPrefHeight(50);
        TitledPane open = id(new TitledPane("open", id(new Button("in open"), "inOpen")), "open");
        TitledPane closed = id(new TitledPane("closed", id(new Button("in closed"), "inClosed")), "closed");
        closed.setExpanded(false);
        ComboBox<String> combo = id(new ComboBox<>(FXCollections.observableArrayList("x")), "combo");
        combo.setEditable(true);
        Spinner<Integer> spinner = id(new Spinner<>(0, 9, 1), "spinner");
        spinner.setEditable(true);
        ListView<String> list = id(new ListView<>(FXCollections.observableArrayList("one")), "list");
        list.setPrefHeight(50);
        ToolBar bar = id(new ToolBar(id(new Button("t1"), "t1"), id(new Button("t2"), "t2")), "bar");
        Label label = id(new Label("label"), "label");
        VBox root = new VBox(id(new TextField("first"), "first"), new HBox(disabled, id(new Button("b"), "b"), hidden, skipped, label), new HBox(r1, r2, r3), tabs, scroll, open,
                closed, new HBox(combo, spinner), list, bar, id(new Hyperlink("link"), "link"), id(new Slider(), "slider"));
        Scene scene = new Scene(root, 500, 700);
        stage.setScene(scene);
        stage.show();
        Robot robot = new Robot();
        List<String> forward = new ArrayList<>(), back = new ArrayList<>();
        List<KeyFrame> frames = new ArrayList<>();
        frames.add(new KeyFrame(Duration.millis(300), e -> root.getChildren().get(0).requestFocus()));
        int t = 400;
        for (int i = 0; i < 22; i++, t += 120) {
            frames.add(new KeyFrame(Duration.millis(t), e -> robot.keyType(KeyCode.TAB)));
            frames.add(new KeyFrame(Duration.millis(t + 80), e -> forward.add(name(scene.getFocusOwner()))));
        }
        for (int i = 0; i < 22; i++, t += 120) {
            frames.add(new KeyFrame(Duration.millis(t), e -> { robot.keyPress(KeyCode.SHIFT); robot.keyType(KeyCode.TAB); robot.keyRelease(KeyCode.SHIFT); }));
            frames.add(new KeyFrame(Duration.millis(t + 80), e -> back.add(name(scene.getFocusOwner()))));
        }
        frames.add(new KeyFrame(Duration.millis(t + 100), e -> {
            System.out.println("Tab: " + String.join(", ", forward));
            System.out.println("Shift+Tab: " + String.join(", ", back));
            Platform.exit();
        }));
        new Timeline(frames.toArray(KeyFrame[]::new)).play();
    }
}
