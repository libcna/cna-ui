// SPDX-License-Identifier: MIT
// How the bar of a ProgressBar of unknown progress moves in JavaFX 21: its place, size, scale, translation and clip every
// 50 ms for 4.5 seconds, for the default and for -fx-indeterminate-bar-length: 40, -fx-indeterminate-bar-escape: false,
// -fx-indeterminate-bar-flip: false and -fx-indeterminate-bar-animation-time: 1; and the first values in the skin's metadata.

import javafx.animation.AnimationTimer;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.ProgressBar;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class BarAnimationLab extends Application {
    static String b(Bounds x) {
        return String.format("%.1f,%.1f %.1fx%.1f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    @Override
    public void start(Stage stage) {
        String[] styles = {"", "-fx-indeterminate-bar-length: 40;", "-fx-indeterminate-bar-escape: false;", "-fx-indeterminate-bar-flip: false;",
                "-fx-indeterminate-bar-animation-time: 1;"};
        VBox root = new VBox();
        for (String style : styles) {
            ProgressBar bar = new ProgressBar();
            bar.setPrefWidth(200);
            bar.setStyle(style);
            root.getChildren().add(bar);
        }
        stage.setScene(new Scene(root, 300, 200));
        stage.show();
        Platform.runLater(() -> ((javafx.scene.control.skin.ProgressBarSkin) ((ProgressBar) root.getChildren().get(0)).getSkin()).getCssMetaData().stream()
                .filter(m -> m.getProperty().startsWith("-fx-indeterminate"))
                .forEach(m -> System.out.println("css " + m.getProperty() + " initial " + m.getInitialValue(null))));
        new AnimationTimer() {
            long start = -1, last = -1;

            @Override
            public void handle(long now) {
                if (start < 0)
                    start = now;
                if (last >= 0 && now - last < 50_000_000)
                    return;
                last = now;
                StringBuilder s = new StringBuilder(String.format("t %.3f", (now - start) / 1e9));
                for (int i = 0; i < styles.length; i++) {
                    ProgressBar p = (ProgressBar) root.getChildren().get(i);
                    Node bar = p.lookup(".bar");
                    s.append(String.format(" | %d: at %.1f w %.1f tx %.1f sx %.0f clip %s", i, bar.getLayoutX(), bar.getLayoutBounds().getWidth(), bar.getTranslateX(), bar.getScaleX(),
                            bar.getClip() == null ? (p.getClip() == null ? "-" : "p" + b(p.getClip().getLayoutBounds())) : b(bar.getClip().getLayoutBounds())));
                }
                System.out.println(s);
                if (now - start > 4_500_000_000L) {
                    stop();
                    Platform.exit();
                }
            }
        }.start();
    }
}
