// SPDX-License-Identifier: MIT
// JavaFX 21: the divider positions of a SplitPane of five items (dividers at 0.1, 0.3, 0.5, 0.7) after one item is removed, for each
// item; laid out after each step.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.SplitPane;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SplitRemoveLab2 extends Application {
    @Override
    public void start(Stage stage) {
        VBox root = new VBox();
        SplitPane[] panes = new SplitPane[6];
        for (int i = 0; i < panes.length; i++) {
            panes[i] = new SplitPane(new StackPane(), new StackPane(), new StackPane(), new StackPane(), new StackPane());
            root.getChildren().add(panes[i]);
        }
        stage.setScene(new Scene(root, 400, 600));
        stage.show();
        Platform.runLater(() -> {
            for (SplitPane p : panes) p.setDividerPositions(0.1, 0.3, 0.5, 0.7);
            root.applyCss();
            root.layout();
            for (int i = 0; i < 5; i++) {
                panes[i].getItems().remove(i);
                root.applyCss();
                root.layout();
                StringBuilder s = new StringBuilder("remove item " + i + " ->");
                for (double d : panes[i].getDividerPositions()) s.append(String.format(" %.3f", d));
                System.out.println(s);
            }
            panes[5].getItems().remove(1, 3);
            root.applyCss();
            root.layout();
            StringBuilder s = new StringBuilder("remove items 1 and 2 ->");
            for (double d : panes[5].getDividerPositions()) s.append(String.format(" %.3f", d));
            System.out.println(s);
            Platform.exit();
        });
    }
}
