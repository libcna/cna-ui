// SPDX-License-Identifier: MIT
// The motion of the spinner of a ProgressIndicator of unknown progress in JavaFX 21: the rotation of its unnamed child and
// which segment is brightest, every 20 ms for 4 seconds from when it is shown; and when the percentage of a known progress
// is shown, for widths around the width of its text.

import javafx.animation.AnimationTimer;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.ProgressIndicator;
import javafx.scene.layout.FlowPane;
import javafx.scene.layout.StackPane;
import javafx.stage.Stage;

public class IndicatorSpinLab extends Application {
    @Override
    public void start(Stage stage) {
        FlowPane root = new FlowPane();
        ProgressIndicator spin = new ProgressIndicator();
        root.getChildren().add(spin);
        double[] widths = {18, 20, 24, 26, 27, 28, 30, 31, 32};
        for (double w : widths)
            for (double p : new double[] {0.05, 0.4, 1}) {
                ProgressIndicator q = new ProgressIndicator(p);
                q.setMaxSize(Double.MAX_VALUE, Double.MAX_VALUE);
                StackPane box = new StackPane(q);
                box.setMinSize(w, 60);
                box.setPrefSize(w, 60);
                box.setMaxSize(w, 60);
                box.setUserData("width " + w + " progress " + p);
                root.getChildren().add(box);
            }
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 900, 600));
        stage.show();
        Platform.runLater(() -> {
            for (Node box : root.getChildren())
                if (box instanceof StackPane s) {
                    Node text = s.getChildren().get(0).lookup(".percentage");
                    System.out.println(box.getUserData() + ": text " + (text.isVisible() ? "shown" : "hidden") + String.format(" width %.2f", text.getLayoutBounds().getWidth()));
                }
        });
        Node paths = ((Parent) spin.lookup(".spinner")).getChildrenUnmodifiable().get(0);
        new AnimationTimer() {
            long start = -1, last = -1;

            @Override
            public void handle(long now) {
                if (start < 0)
                    start = now;
                if (last >= 0 && now - last < 20_000_000)
                    return;
                last = now;
                int head = -1;
                for (int i = 0; i < 12; i++)
                    if (spin.lookup(".segment" + i).getOpacity() > 0.99)
                        head = i;
                System.out.println(String.format("t %.3f rotate %.2f head %d", (now - start) / 1e9, paths.getRotate(), head));
                if (now - start > 4_000_000_000L) {
                    stop();
                    Platform.exit();
                }
            }
        }.start();
    }
}
