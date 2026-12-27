// SPDX-License-Identifier: MIT
// JavaFX 21: what keys do to a Slider, a Spinner, radio buttons of a toggle group, a toggle button, a Pagination and a ScrollPane
// that have the focus; keys are pressed by a Robot, with pulses between the steps.

import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.Duration;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Supplier;

public class KeysOfControlsLab extends Application {
    static List<Runnable> steps = new ArrayList<>();
    static Robot robot;
    static Scene scene;

    static void focus(Node n, String name) {
        steps.add(() -> { n.requestFocus(); System.out.println("== " + name); });
    }

    static void key(String label, Supplier<String> state, KeyCode... keys) {
        steps.add(() -> {
            for (KeyCode k : keys) robot.keyPress(k);
            for (int i = keys.length - 1; i >= 0; i--) robot.keyRelease(keys[i]);
        });
        steps.add(() -> {
            Node f = scene.getFocusOwner();
            System.out.println(label + " -> " + state.get() + " [focus " + (f == null ? "null" : f instanceof Labeled l ? l.getText() : f.getClass().getSimpleName()) + "]");
        });
    }

    @Override
    public void start(Stage stage) {
        robot = new Robot();
        Slider slider = new Slider(0, 100, 50);
        Spinner<Integer> spinner = new Spinner<>(0, 10, 5);
        ToggleGroup group = new ToggleGroup();
        RadioButton r1 = new RadioButton("r1"), r2 = new RadioButton("r2"), r3 = new RadioButton("r3");
        for (RadioButton r : new RadioButton[]{r1, r2, r3}) r.setToggleGroup(group);
        r1.setSelected(true);
        ToggleButton toggle = new ToggleButton("toggle");
        Pagination pages = new Pagination(5, 0);
        pages.setPrefHeight(80);
        Region big = new Region();
        big.setPrefSize(600, 600);
        ScrollPane scroll = new ScrollPane(big);
        scroll.setPrefSize(200, 100);
        VBox root = new VBox(4, slider, spinner, r1, r2, r3, toggle, pages, scroll);
        scene = new Scene(root, 320, 520);
        stage.setScene(scene);
        stage.show();
        Supplier<String> s = () -> "value " + slider.getValue();
        focus(slider, "slider");
        key("RIGHT", s, KeyCode.RIGHT);
        key("RIGHT", s, KeyCode.RIGHT);
        key("LEFT", s, KeyCode.LEFT);
        key("UP", s, KeyCode.UP);
        key("DOWN", s, KeyCode.DOWN);
        key("HOME", s, KeyCode.HOME);
        key("END", s, KeyCode.END);
        key("PAGE_DOWN", s, KeyCode.PAGE_DOWN);
        Supplier<String> sp = () -> "value " + spinner.getValue() + ", editor " + spinner.getEditor().getText();
        focus(spinner, "spinner");
        key("UP", sp, KeyCode.UP);
        key("DOWN", sp, KeyCode.DOWN);
        key("DOWN", sp, KeyCode.DOWN);
        key("RIGHT", sp, KeyCode.RIGHT);
        key("PAGE_UP", sp, KeyCode.PAGE_UP);
        Supplier<String> rs = () -> "selected " + ((Labeled) group.getSelectedToggle()).getText() + ", focus " + ((Labeled) stage.getScene().getFocusOwner()).getText();
        focus(r1, "radio buttons");
        key("DOWN", rs, KeyCode.DOWN);
        key("DOWN", rs, KeyCode.DOWN);
        key("DOWN", rs, KeyCode.DOWN);
        key("UP", rs, KeyCode.UP);
        key("RIGHT", rs, KeyCode.RIGHT);
        key("SPACE", rs, KeyCode.SPACE);
        Supplier<String> ts = () -> "selected " + toggle.isSelected();
        focus(toggle, "toggle button");
        key("SPACE", ts, KeyCode.SPACE);
        key("ENTER", ts, KeyCode.ENTER);
        key("SPACE", ts, KeyCode.SPACE);
        Supplier<String> ps = () -> "page " + pages.getCurrentPageIndex();
        focus(pages, "pagination");
        key("RIGHT", ps, KeyCode.RIGHT);
        key("RIGHT", ps, KeyCode.RIGHT);
        key("LEFT", ps, KeyCode.LEFT);
        key("END", ps, KeyCode.END);
        key("HOME", ps, KeyCode.HOME);
        Supplier<String> ss = () -> String.format("h %.3f v %.3f", scroll.getHvalue(), scroll.getVvalue());
        focus(scroll, "scroll pane");
        key("DOWN", ss, KeyCode.DOWN);
        key("DOWN", ss, KeyCode.DOWN);
        key("RIGHT", ss, KeyCode.RIGHT);
        key("PAGE_DOWN", ss, KeyCode.PAGE_DOWN);
        key("END", ss, KeyCode.END);
        key("HOME", ss, KeyCode.HOME);
        key("SPACE", ss, KeyCode.SPACE);
        steps.add(Platform::exit);
        Timeline t = new Timeline();
        for (int i = 0; i < steps.size(); i++) {
            Runnable r = steps.get(i);
            t.getKeyFrames().add(new KeyFrame(Duration.millis(600 + 120 * i), e -> r.run()));
        }
        t.play();
    }
}
