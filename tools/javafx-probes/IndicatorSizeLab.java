// SPDX-License-Identifier: MIT
// How JavaFX 21 sizes the parts of a ProgressIndicator: the radius of the circle, of the pie and the size of the tick for
// several fonts and for indicators that are given more or less room than they want (in a StackPane, max size unbounded);
// the maximum size of an indicator whose pref size is set; and over time, the rotation of the spinner and the colours and
// opacities of its segments.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.ProgressIndicator;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class IndicatorSizeLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static String parts(ProgressIndicator p) {
        StringBuilder s = new StringBuilder(String.format("size %.2fx%.2f pref %.2fx%.2f min %.2fx%.2f max %.2fx%.2f", p.getWidth(), p.getHeight(), p.prefWidth(-1), p.prefHeight(-1),
                p.minWidth(-1), p.minHeight(-1), p.maxWidth(-1), p.maxHeight(-1)));
        Node ind = p.lookup(".indicator"), prog = p.lookup(".progress"), tick = p.lookup(".tick"), text = p.lookup(".percentage");
        if (ind != null)
            s.append(" | indicator ").append(b(ind.getBoundsInParent())).append(" shape ").append(b(((Region) ind).getShape().getLayoutBounds()));
        if (prog != null)
            s.append(" | progress ").append(b(prog.getBoundsInParent()));
        if (tick != null)
            s.append(" | tick ").append(b(tick.getBoundsInParent()));
        if (text != null)
            s.append(" | text ").append(b(text.getBoundsInParent())).append(text.isVisible() ? "" : " INVISIBLE");
        Node spinner = p.lookup(".spinner");
        if (spinner != null) {
            Node paths = ((Parent) spinner).getChildrenUnmodifiable().get(0);
            s.append(" | spinner ").append(b(spinner.getLayoutBounds())).append(" paths at ").append(String.format("%.2f,%.2f", paths.getLayoutX(), paths.getLayoutY()))
                    .append(" ").append(b(paths.getLayoutBounds()));
            Node seg0 = p.lookup(".segment0"), seg6 = p.lookup(".segment6");
            s.append(" seg0 ").append(b(((Region) seg0).getShape().getLayoutBounds())).append(" seg6 ").append(b(((Region) seg6).getShape().getLayoutBounds()));
        }
        return s.toString();
    }

    static String segments(ProgressIndicator p) {
        StringBuilder s = new StringBuilder();
        Node paths = ((Parent) p.lookup(".spinner")).getChildrenUnmodifiable().get(0);
        s.append(String.format("rotate %.2f", paths.getRotate()));
        for (int i = 0; i < 12; i++) {
            Region seg = (Region) p.lookup(".segment" + i);
            s.append(String.format(" | %d op %.3f", i, seg.getOpacity()));
            if (seg.getBackground() != null)
                seg.getBackground().getFills().forEach(f -> s.append(" ").append(f.getFill()));
        }
        return s.toString();
    }

    @Override
    public void start(Stage stage) {
        HBox fonts = new HBox();
        int[] sizes = {8, 10, 13, 16, 20, 30};
        for (int f : sizes) {
            ProgressIndicator p = new ProgressIndicator(0.4);
            p.setStyle("-fx-font-size: " + f + "px;");
            fonts.getChildren().add(p);
        }
        HBox rooms = new HBox();
        double[][] room = {{20, 20}, {40, 60}, {60, 80}, {100, 100}, {32, 100}, {100, 41}};
        for (double[] r : room) {
            ProgressIndicator p = new ProgressIndicator(1);
            p.setMaxSize(Double.MAX_VALUE, Double.MAX_VALUE);
            StackPane box = new StackPane(p);
            box.setMinSize(r[0], r[1]);
            box.setPrefSize(r[0], r[1]);
            box.setMaxSize(r[0], r[1]);
            rooms.getChildren().add(box);
        }
        HBox unknowns = new HBox();
        for (double[] r : room) {
            ProgressIndicator p = new ProgressIndicator();
            p.setMaxSize(Double.MAX_VALUE, Double.MAX_VALUE);
            StackPane box = new StackPane(p);
            box.setMinSize(r[0], r[1]);
            box.setPrefSize(r[0], r[1]);
            box.setMaxSize(r[0], r[1]);
            unknowns.getChildren().add(box);
        }
        ProgressIndicator bigUnknown = new ProgressIndicator();
        bigUnknown.setStyle("-fx-font-size: 26px;");
        ProgressIndicator preferred = new ProgressIndicator(0.4);
        preferred.setPrefSize(100, 100);
        ProgressIndicator timed = new ProgressIndicator();
        HBox other = new HBox(bigUnknown, preferred, timed);
        VBox root = new VBox(fonts, rooms, unknowns, other);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 900, 700));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            for (int i = 0; i < sizes.length; i++)
                System.out.println("font " + sizes[i] + ": " + parts((ProgressIndicator) fonts.getChildren().get(i)));
            for (int i = 0; i < room.length; i++)
                System.out.println("room " + room[i][0] + "x" + room[i][1] + ": " + parts((ProgressIndicator) ((StackPane) rooms.getChildren().get(i)).getChildren().get(0)));
            for (int i = 0; i < room.length; i++)
                System.out.println("unknown room " + room[i][0] + "x" + room[i][1] + ": " + parts((ProgressIndicator) ((StackPane) unknowns.getChildren().get(i)).getChildren().get(0)));
            System.out.println("unknown font 26: " + parts(bigUnknown));
            System.out.println("pref 100x100: " + parts(preferred));
            long start = System.nanoTime();
            new Thread(() -> {
                for (int k = 0; k < 16; k++) {
                    try {
                        Thread.sleep(100);
                    } catch (InterruptedException e) {
                        return;
                    }
                    Platform.runLater(() -> System.out.println(String.format("t %.2f ", (System.nanoTime() - start) / 1e9) + segments(timed)));
                }
                Platform.runLater(Platform::exit);
            }).start();
        }));
    }
}
