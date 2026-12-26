// SPDX-License-Identifier: MIT
// What -fx-indeterminate-segment-count and -fx-spin-enabled do to the spinner of a ProgressIndicator in JavaFX 21: their first
// values in the skin's metadata, the segments for counts of 8, 5 and 16 (their class, shape bounds and the size of the ring),
// and whether the ring turns and the brightest dot moves on with spinning off and with 8 segments, sampled over a second.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.ProgressIndicator;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Region;
import javafx.stage.Stage;

public class IndicatorSegmentsLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static String ring(ProgressIndicator p) {
        Parent paths = (Parent) ((Parent) p.lookup(".spinner")).getChildrenUnmodifiable().get(0);
        StringBuilder s = new StringBuilder(String.format("size %.2fx%.2f pref %.2fx%.2f paths %s rotate %.2f", p.getWidth(), p.getHeight(), p.prefWidth(-1), p.prefHeight(-1), b(paths.getLayoutBounds()),
                paths.getRotate()));
        for (Node n : paths.getChildrenUnmodifiable())
            if (n instanceof Region r)
                s.append("\n    ").append(r.getStyleClass()).append(" shape ").append(r.getShape() == null ? "none" : b(r.getShape().getLayoutBounds())).append(String.format(" op %.3f", r.getOpacity()));
        return s.toString();
    }

    @Override
    public void start(Stage stage) {
        String[] styles = {"", "-fx-indeterminate-segment-count: 8;", "-fx-indeterminate-segment-count: 5;", "-fx-indeterminate-segment-count: 16;", "-fx-spin-enabled: false;"};
        // index 1 (8 segments) is also sampled over time below
        HBox root = new HBox();
        for (String style : styles) {
            ProgressIndicator p = new ProgressIndicator();
            p.setStyle(style);
            root.getChildren().add(p);
        }
        stage.setScene(new Scene(root, 600, 200));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            ((javafx.scene.control.skin.ProgressIndicatorSkin) ((ProgressIndicator) root.getChildren().get(0)).getSkin()).getCssMetaData().stream()
                    .filter(m -> m.getProperty().contains("segment") || m.getProperty().contains("spin") || m.getProperty().contains("progress-color"))
                    .forEach(m -> System.out.println("css " + m.getProperty() + " initial " + m.getInitialValue(null)));
            for (int i = 0; i < styles.length; i++)
                System.out.println("== '" + styles[i] + "' " + ring((ProgressIndicator) root.getChildren().get(i)));
            new Thread(() -> {
                for (int k = 0; k < 4; k++) {
                    try {
                        Thread.sleep(250);
                    } catch (InterruptedException e) {
                        return;
                    }
                    Platform.runLater(() -> {
                        ProgressIndicator still = (ProgressIndicator) root.getChildren().get(4);
                        Parent paths = (Parent) ((Parent) still.lookup(".spinner")).getChildrenUnmodifiable().get(0);
                        StringBuilder s = new StringBuilder(String.format("spin off: rotate %.2f ops", paths.getRotate()));
                        for (Node n : paths.getChildrenUnmodifiable())
                            s.append(String.format(" %.3f", n.getOpacity()));
                        System.out.println(s);
                        ProgressIndicator eight = (ProgressIndicator) root.getChildren().get(1);
                        Parent ring = (Parent) ((Parent) eight.lookup(".spinner")).getChildrenUnmodifiable().get(0);
                        StringBuilder e = new StringBuilder(String.format("eight: rotate %.2f ops", ring.getRotate()));
                        for (Node n : ring.getChildrenUnmodifiable())
                            e.append(String.format(" %.3f", n.getOpacity()));
                        System.out.println(e);
                    });
                }
                Platform.runLater(Platform::exit);
            }).start();
        }));
    }
}
