// SPDX-License-Identifier: MIT
// JavaFX 21: the keyboard in a menu bar: F10 and Alt, arrows through menus, items and submenus, disabled items and separators,
// Enter and Space on items, Escape, Home and End. After each key: which menus show, which item of each shown menu is marked
// (the focused item container of its popup) and what was fired. Keys pressed by a Robot.

import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.stage.Window;
import javafx.util.Duration;

import java.util.ArrayList;
import java.util.List;

public class MenuKeysLab extends Application {
    static StringBuilder fired = new StringBuilder();
    static MenuItem item(String text) {
        MenuItem i = new MenuItem(text);
        i.setOnAction(e -> fired.append(text).append(' '));
        return i;
    }
    static List<Menu> menus = new ArrayList<>();

    static String state(Scene scene) {
        StringBuilder s = new StringBuilder("showing [");
        for (Menu m : menus) if (m.isShowing()) s.append(s.charAt(s.length() - 1) == '[' ? "" : ", ").append(m.getText());
        s.append("] marked [");
        boolean first = true;
        for (Window w : Window.getWindows())
            if (w instanceof ContextMenu && w.isShowing())
                for (Node n : w.getScene().getRoot().lookupAll(".menu-item"))
                    if (n.isFocused()) {
                        Node label = n.lookup(".label");
                        s.append(first ? "" : ", ").append(label instanceof Label l ? l.getText() : "?");
                        first = false;
                    }
        s.append("] hover [");
        first = true;
        for (Node n : scene.getRoot().lookupAll(".menu-bar .menu-button"))
            if (n.getPseudoClassStates().stream().anyMatch(p -> p.getPseudoClassName().equals("hover"))) {
                s.append(first ? "" : ", ").append(((Labeled) n).getText());
                first = false;
            }
        s.append("] owner ").append(scene.getFocusOwner() == null ? "null" : scene.getFocusOwner().getClass().getSimpleName());
        if (fired.length() > 0) { s.append(" fired ").append(fired.toString().trim()); fired.setLength(0); }
        return s.toString();
    }

    @Override
    public void start(Stage stage) {
        MenuItem disabled = item("Disabled");
        disabled.setDisable(true);
        Menu recent = new Menu("Recent", null, item("a"), item("b"));
        Menu file = new Menu("_File", null, item("New"), disabled, new SeparatorMenuItem(), recent, item("Exit"));
        CheckMenuItem wrap = new CheckMenuItem("Wrap");
        wrap.setOnAction(e -> fired.append("Wrap=").append(wrap.isSelected()).append(' '));
        Menu edit = new Menu("_Edit", null, item("Cut"), wrap);
        Menu help = new Menu("Help", null, item("About"));
        menus.addAll(List.of(file, recent, edit, help));
        MenuBar bar = new MenuBar(file, edit, help);
        Button below = new Button("below");
        VBox root = new VBox(bar, below);
        Scene scene = new Scene(root, 400, 300);
        stage.setScene(scene);
        stage.show();
        Robot robot = new Robot();
        String[] keys = {"F10", "DOWN", "DOWN", "DOWN", "RIGHT", "DOWN", "LEFT", "RIGHT", "ENTER",
                         "F10", "RIGHT", "DOWN", "SPACE", "ESCAPE", "ESCAPE", "F10", "LEFT", "LEFT", "ESCAPE",
                         "ALT+F", "UP", "UP", "ESCAPE", "ALT+E", "DOWN", "DOWN", "ENTER", "F10", "F10",
                         "ALT+F", "RIGHT", "RIGHT", "DOWN", "LEFT", "DOWN", "DOWN", "DOWN", "ESCAPE",
                         "ALT+F", "END", "HOME", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "RIGHT", "ESCAPE", "ESCAPE", "ESCAPE",
                         "F10", "ENTER", "ESCAPE", "F10", "SPACE", "ESCAPE", "F10", "UP", "ESCAPE", "ALT+F", "DOWN", "DOWN", "ENTER", "ESCAPE",
                         "ALT+F", "DOWN", "END", "HOME", "UP", "PAGE_DOWN", "ESCAPE", "F10", "DOWN", "UP", "ESCAPE"};
        List<KeyFrame> frames = new ArrayList<>();
        frames.add(new KeyFrame(Duration.millis(300), e -> below.requestFocus()));
        int t = 500;
        for (String key : keys) {
            frames.add(new KeyFrame(Duration.millis(t), e -> {
                if (key.startsWith("ALT+")) {
                    robot.keyPress(KeyCode.ALT);
                    robot.keyType(KeyCode.valueOf(key.substring(4)));
                    robot.keyRelease(KeyCode.ALT);
                } else robot.keyType(KeyCode.valueOf(key));
            }));
            frames.add(new KeyFrame(Duration.millis(t + 200), e -> System.out.println(key + ": " + state(scene))));
            t += 300;
        }
        frames.add(new KeyFrame(Duration.millis(t), e -> Platform.exit()));
        new Timeline(frames.toArray(KeyFrame[]::new)).play();
    }
}
