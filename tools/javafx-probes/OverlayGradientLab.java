// SPDX-License-Identifier: MIT
// A fill from white to transparent white blended with OVERLAY over a brown background in JavaFX 21, as the area of
// Ensemble8's curve-fitted chart: directly, in a group, and in a group inside a clipped region as the plot of a chart
// holds it. Prints the colour at five places from left to right.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Rectangle2D;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.SnapshotParameters;
import javafx.scene.effect.BlendMode;
import javafx.scene.image.WritableImage;
import javafx.scene.layout.Pane;
import javafx.scene.paint.Color;
import javafx.scene.paint.CycleMethod;
import javafx.scene.paint.LinearGradient;
import javafx.scene.paint.Stop;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class OverlayGradientLab extends Application {
    static Rectangle fill() {
        Rectangle r = new Rectangle(0, 0, 200, 40);
        r.setFill(new LinearGradient(0, 0, 1, 0, true, CycleMethod.NO_CYCLE, new Stop(0, Color.WHITE), new Stop(1, Color.rgb(255, 255, 255, 0))));
        r.setBlendMode(BlendMode.OVERLAY);
        return r;
    }

    static void show(String name, Node root) {
        SnapshotParameters p = new SnapshotParameters();
        p.setViewport(new Rectangle2D(0, 0, 200, 40));
        WritableImage image = root.snapshot(p, null);
        StringBuilder line = new StringBuilder(name);
        for (int x : new int[] {2, 50, 100, 150, 198}) {
            Color c = image.getPixelReader().getColor(x, 20);
            line.append(String.format(" %d:%d,%d,%d", x, Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255)));
        }
        System.out.println(line);
    }

    static Rectangle background() {
        return new Rectangle(200, 40, Color.rgb(120, 80, 60));
    }

    @Override
    public void start(Stage stage) {
        show("direct", new Group(background(), fill()));
        show("group", new Group(background(), new Group(fill())));
        Pane plot = new Pane(new Group(fill()));
        plot.setClip(new Rectangle(0, 0, 201, 41));
        show("clipped", new Group(background(), plot));
        Rectangle half = new Rectangle(200, 40, Color.rgb(255, 255, 255, 0.5));
        half.setBlendMode(BlendMode.OVERLAY);
        show("half white", new Group(background(), half));
        stage.setScene(new Scene(new Group()));
        Platform.exit();
    }
}
