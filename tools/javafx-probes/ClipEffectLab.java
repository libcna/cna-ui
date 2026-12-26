// SPDX-License-Identifier: MIT
// A circle with a clip and a DropShadow in JavaFX 21: its bounds, and whether the shadow is drawn outside the clip (which comes
// first, the clip or the effect).

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.effect.DropShadow;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.layout.Pane;
import javafx.scene.paint.Color;
import javafx.scene.shape.Circle;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class ClipEffectLab extends Application {
    @Override
    public void start(Stage stage) {
        Circle circle = new Circle(230, 90, 60, Color.TOMATO);
        circle.setClip(new Rectangle(170, 40, 120, 70));
        circle.setEffect(new DropShadow(10, 4, 4, Color.rgb(0, 0, 0, 0.5)));
        Pane pane = new Pane(circle);
        pane.setStyle("-fx-background-color: white;");
        stage.setScene(new Scene(pane, 400, 200));
        stage.show();
        Platform.runLater(() -> {
            System.out.println("boundsInLocal " + circle.getBoundsInLocal());
            System.out.println("boundsInParent " + circle.getBoundsInParent());
            System.out.println("layoutBounds " + circle.getLayoutBounds());
            WritableImage image = pane.snapshot(null, null);
            PixelReader reader = image.getPixelReader();
            for (int[] p : new int[][] {{230, 90}, {289, 80}, {293, 80}, {296, 108}, {240, 112}, {240, 115}, {175, 115}})
                System.out.println("pixel " + p[0] + "," + p[1] + ": " + reader.getColor(p[0], p[1]));
            Platform.exit();
        });
    }
}
