// SPDX-License-Identifier: MIT
// JavaFX 21: where the arrow keys take the focus (and the selection of a group of radio buttons or toggle buttons): in a group,
// between buttons in rows and columns, in a tool bar. Keys pressed by a Robot.

import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.GridPane;
import javafx.scene.layout.HBox;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.Duration;

import java.util.ArrayList;
import java.util.List;

public class ArrowLab extends Application {
    static <T extends Node> T id(T node, String id) { node.setId(id); return node; }

    @Override
    public void start(Stage stage) {
        ToggleGroup radios = new ToggleGroup(), toggles = new ToggleGroup();
        RadioButton r1 = id(new RadioButton("r1"), "r1"), r2 = id(new RadioButton("r2"), "r2"), r3 = id(new RadioButton("r3"), "r3");
        for (RadioButton r : new RadioButton[]{r1, r2, r3}) r.setToggleGroup(radios);
        r2.setSelected(true);
        ToggleButton t1 = id(new ToggleButton("t1"), "t1"), t2 = id(new ToggleButton("t2"), "t2"), t3 = id(new ToggleButton("t3"), "t3");
        for (ToggleButton t : new ToggleButton[]{t1, t2, t3}) t.setToggleGroup(toggles);
        GridPane grid = new GridPane();
        grid.add(id(new Button("g00"), "g00"), 0, 0);
        grid.add(id(new Button("g10"), "g10"), 1, 0);
        grid.add(id(new Button("g01"), "g01"), 0, 1);
        grid.add(id(new Button("g11"), "g11"), 1, 1);
        ToolBar bar = new ToolBar(id(new Button("b1"), "b1"), id(new Button("b2"), "b2"));
        ToolBar column = new ToolBar(id(new Button("v1"), "v1"), id(new Button("v2"), "v2"));
        column.setOrientation(javafx.geometry.Orientation.VERTICAL);
        VBox root = new VBox(10, new HBox(r1, r2, r3), new HBox(t1, t2, t3), grid, bar, new HBox(10, column, id(new CheckBox("check"), "check")));
        Scene scene = new Scene(root, 400, 400);
        stage.setScene(scene);
        stage.show();
        Robot robot = new Robot();
        String[][] runs = {
            {"r2", "RIGHT", "RIGHT", "RIGHT", "LEFT", "DOWN", "UP", "UP"},
            {"t1", "RIGHT", "RIGHT", "RIGHT", "LEFT", "DOWN"},
            {"g00", "RIGHT", "DOWN", "LEFT", "UP", "UP"},
            {"b1", "RIGHT", "RIGHT", "LEFT", "DOWN"},
            {"b2", "DOWN"},
            {"b2", "UP"},
            {"b1", "UP"},
            {"b1", "LEFT"},
            {"v1", "DOWN", "DOWN", "UP", "RIGHT", "RIGHT"},
            {"v2", "LEFT"},
        };
        List<KeyFrame> frames = new ArrayList<>();
        int t = 300;
        for (String[] run : runs) {
            StringBuilder line = new StringBuilder(run[0] + ":");
            frames.add(new KeyFrame(Duration.millis(t), e -> scene.lookup("#" + run[0]).requestFocus()));
            t += 120;
            for (int i = 1; i < run.length; i++, t += 120) {
                KeyCode key = KeyCode.valueOf(run[i]);
                frames.add(new KeyFrame(Duration.millis(t), e -> robot.keyType(key)));
                frames.add(new KeyFrame(Duration.millis(t + 80), e -> {
                    Node owner = scene.getFocusOwner();
                    line.append(' ').append(key).append(" -> ").append(owner == null ? "null" : owner.getId());
                    if (owner instanceof Toggle toggle && toggle.getToggleGroup() != null)
                        line.append(" (selected ").append(toggle.getToggleGroup().getSelectedToggle() == null ? "none" : ((Node) toggle.getToggleGroup().getSelectedToggle()).getId()).append(')');
                    line.append(';');
                }));
            }
            frames.add(new KeyFrame(Duration.millis(t), e -> System.out.println(line)));
            t += 50;
        }
        frames.add(new KeyFrame(Duration.millis(t + 100), e -> Platform.exit()));
        new Timeline(frames.toArray(KeyFrame[]::new)).play();
    }
}
