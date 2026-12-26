// SPDX-License-Identifier: MIT
// Clicks with the mouse on a MenuBar of JavaFX 21: on the title of a closed menu, again on the title of the open menu, on
// the title of another menu while one is open (the pointer passes over it, which opens it first), and on a button below the
// menu while File is open (is it fired?).

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.Menu;
import javafx.scene.control.MenuBar;
import javafx.scene.control.MenuItem;
import javafx.scene.input.MouseButton;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;

public class MenuBarClickLab extends Application {
    Menu file = new Menu("File"), edit = new Menu("Edit");
    int fired = 0;

    void state(String what) {
        System.out.println(what + ": File " + (file.isShowing() ? "open" : "closed") + ", Edit " + (edit.isShowing() ? "open" : "closed") + ", button fired " + fired);
    }

    static void later(long millis, Runnable action) {
        new Thread(() -> {
            try {
                Thread.sleep(millis);
            } catch (InterruptedException e) {
            }
            Platform.runLater(action);
        }).start();
    }

    static void click(Robot robot, Node node) {
        Bounds b = node.localToScreen(node.getBoundsInLocal());
        robot.mouseMove(b.getCenterX(), b.getCenterY());
        robot.mouseClick(MouseButton.PRIMARY);
    }

    @Override
    public void start(Stage stage) {
        file.getItems().addAll(new MenuItem("Open"), new MenuItem("Save"));
        edit.getItems().addAll(new MenuItem("Cut"), new MenuItem("Copy"));
        MenuBar bar = new MenuBar(file, edit);
        Button button = new Button("Button");
        button.setOnAction(e -> fired++);
        Region gap = new Region();
        gap.setPrefHeight(120);
        stage.setScene(new Scene(new VBox(bar, gap, button), 300, 250));
        stage.show();
        Robot robot = new Robot();
        Node fileTitle = bar.lookupAll(".menu").stream().filter(n -> n.getStyleClass().contains("menu-button") || true).findFirst().get();
        Node[] titles = bar.lookupAll(".menu").toArray(new Node[0]);
        later(800, () -> {
            state("start");
            click(robot, titles[0]);
            later(400, () -> {
                state("click File");
                click(robot, titles[0]);
                later(400, () -> {
                    state("click File again");
                    click(robot, titles[0]);
                    later(400, () -> {
                        state("click File a third time");
                        click(robot, button);
                        later(400, () -> {
                            state("click the button while File is open");
                            click(robot, titles[0]);
                            later(400, () -> {
                                click(robot, titles[1]);
                            });
                            later(800, () -> {
                                state("click File, then Edit");
                                click(robot, button);
                                later(400, () -> {
                                    state("click the button while Edit is open");
                                    Platform.exit();
                                });
                            });
                        });
                    });
                });
            });
        });
    }
}
