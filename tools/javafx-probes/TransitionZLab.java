// SPDX-License-Identifier: MIT
// The Z axis of TranslateTransition and ScaleTransition in JavaFX 21: toZ, byZ and fromZ move translateZ and scaleZ like X and
// Y; a transition that names only X leaves Z as it is; the values at the start, half way and the end (jumpTo).

import javafx.animation.Interpolator;
import javafx.animation.ScaleTransition;
import javafx.animation.TranslateTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import javafx.util.Duration;

public class TransitionZLab extends Application {
    static void at(String name, javafx.animation.Animation a, Rectangle r) {
        StringBuilder s = new StringBuilder(name);
        for (double ms : new double[] {0, 500, 1000}) {
            a.jumpTo(Duration.millis(ms));
            s.append(String.format(" | %.0f: t %.1f,%.1f,%.1f s %.2f,%.2f,%.2f", ms, r.getTranslateX(), r.getTranslateY(), r.getTranslateZ(), r.getScaleX(), r.getScaleY(), r.getScaleZ()));
        }
        System.out.println(s);
    }

    @Override
    public void start(Stage stage) {
        Rectangle a = new Rectangle(10, 10), b = new Rectangle(10, 10), c = new Rectangle(10, 10), d = new Rectangle(10, 10), e = new Rectangle(10, 10);
        a.setTranslateZ(7);
        b.setTranslateZ(7);
        d.setScaleZ(3);
        TranslateTransition onlyX = new TranslateTransition(Duration.millis(1000), a);
        onlyX.setToX(100);
        TranslateTransition toZ = new TranslateTransition(Duration.millis(1000), b);
        toZ.setToZ(50);
        TranslateTransition fromByZ = new TranslateTransition(Duration.millis(1000), c);
        fromByZ.setFromZ(10);
        fromByZ.setByZ(-20);
        ScaleTransition scaleZ = new ScaleTransition(Duration.millis(1000), d);
        scaleZ.setByZ(1);
        ScaleTransition scaleOnlyX = new ScaleTransition(Duration.millis(1000), e);
        scaleOnlyX.setToX(2);
        for (javafx.animation.Transition t : new javafx.animation.Transition[] {onlyX, toZ, fromByZ, scaleZ, scaleOnlyX})
            t.setInterpolator(Interpolator.LINEAR);
        stage.setScene(new Scene(new Group(a, b, c, d, e), 100, 100));
        stage.show();
        Platform.runLater(() -> {
            onlyX.play(); onlyX.pause(); at("translate only x, z 7", onlyX, a);
            toZ.play(); toZ.pause(); at("translate toZ 50 from 7", toZ, b);
            fromByZ.play(); fromByZ.pause(); at("translate fromZ 10 byZ -20", fromByZ, c);
            scaleZ.play(); scaleZ.pause(); at("scale byZ 1 from 3", scaleZ, d);
            scaleOnlyX.play(); scaleOnlyX.pause(); at("scale only x", scaleOnlyX, e);
            System.out.println("defaults: fromZ " + new TranslateTransition().getFromZ() + " toZ " + new TranslateTransition().getToZ() + " byZ " + new TranslateTransition().getByZ()
                    + " scale fromZ " + new ScaleTransition().getFromZ() + " toZ " + new ScaleTransition().getToZ() + " byZ " + new ScaleTransition().getByZ());
            Platform.exit();
        });
    }
}
