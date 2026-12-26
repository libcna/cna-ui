// SPDX-License-Identifier: MIT
// How the header of a new tab grows in JavaFX 21: its width at every pulse with the time since the tab was added, for six
// added tabs, so that the samples fall on different moments; and the width it ends with.

import javafx.animation.AnimationTimer;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.Tab;
import javafx.scene.control.TabPane;
import javafx.stage.Stage;

public class TabGrowLab extends Application {
    long added = -1;
    int count = 0;

    Node last(TabPane pane) {
        Node result = null;
        for (Node n : ((Parent) pane.lookup(".headers-region")).getChildrenUnmodifiable())
            if (n.getStyleClass().contains("tab"))
                result = n;
        return result;
    }

    @Override
    public void start(Stage stage) {
        TabPane pane = new TabPane(new Tab("One"));
        stage.setScene(new Scene(pane, 800, 200));
        stage.show();
        new AnimationTimer() {
            @Override
            public void handle(long now) {
                if (added < 0 || (now - added) > 400_000_000L) {
                    if (count == 6) {
                        stop();
                        Platform.exit();
                        return;
                    }
                    count++;
                    pane.getTabs().add(new Tab("Two"));
                    added = System.nanoTime();
                    return;
                }
                Node header = last(pane);
                System.out.println(String.format("run %d t %.4f w %.2f", count, (System.nanoTime() - added) / 1e9, header.getLayoutBounds().getWidth()));
            }
        }.start();
    }
}
