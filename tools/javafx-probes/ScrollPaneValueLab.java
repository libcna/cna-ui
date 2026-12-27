// SPDX-License-Identifier: MIT
// JavaFX 21: hvalue, vvalue, their ranges, the viewport bounds and the content size of a ScrollPane through values out of range,
// ranges moved, content resized and fitting.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.ScrollPane;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.util.Duration;
import java.util.ArrayList;
import java.util.List;

public class ScrollPaneValueLab extends Application {
    static ScrollPane p;
    static Region content;

    static List<Runnable> steps = new ArrayList<>();

    // Each step runs, and is printed 100 ms later, after pulses have laid the scene out.
    static void s(String what, Runnable r) {
        steps.add(r);
        steps.add(() -> print(what));
    }

    static void print(String what) {
        var v = p.getViewportBounds();
        System.out.println(what + " -> h " + p.getHvalue() + " in " + p.getHmin() + ".." + p.getHmax() + ", v " + p.getVvalue() + " in " + p.getVmin() + ".." + p.getVmax()
                + ", viewport " + v.getMinX() + "," + v.getMinY() + " " + v.getWidth() + "x" + v.getHeight() + ", content " + content.getWidth() + "x" + content.getHeight());
    }

    @Override
    public void start(Stage stage) {
        content = new Region();
        content.setPrefSize(400, 600);
        p = new ScrollPane(content);
        p.setPrefSize(200, 150);
        p.setMaxSize(200, 150);
        stage.setScene(new Scene(new VBox(p), 300, 300));
        stage.show();
        {
            s("made", () -> {});
            s("setVvalue(0.5)", () -> p.setVvalue(0.5));
            s("setVvalue(2)", () -> p.setVvalue(2));
            s("setVvalue(-1)", () -> p.setVvalue(-1));
            s("setHvalue(0.25), setVvalue(1)", () -> { p.setHvalue(0.25); p.setVvalue(1); });
            s("setVmax(10)", () -> p.setVmax(10));
            s("setVvalue(5)", () -> p.setVvalue(5));
            s("setVmin(8)", () -> p.setVmin(8));
            s("setVmin(20), above max", () -> p.setVmin(20));
            s("setVmin(0), setVmax(1), setVvalue(1)", () -> { p.setVmin(0); p.setVmax(1); p.setVvalue(1); });
            s("content 400x100", () -> content.setPrefSize(400, 100));
            s("content 400x600 again", () -> content.setPrefSize(400, 600));
            s("fitToWidth", () -> p.setFitToWidth(true));
            s("fitToHeight", () -> p.setFitToHeight(true));
            s("not fitting, content min 50x50 pref 100x100", () -> { p.setFitToWidth(false); p.setFitToHeight(false); content.setMinSize(50, 50); content.setPrefSize(100, 100); });
            s("fit both", () -> { p.setFitToWidth(true); p.setFitToHeight(true); });
            steps.add(Platform::exit);
        }
        Timeline t = new Timeline();
        for (int i = 0; i < steps.size(); i++) {
            Runnable r = steps.get(i);
            t.getKeyFrames().add(new KeyFrame(Duration.millis(200 + 100 * i), e -> r.run()));
        }
        t.play();
    }
}
