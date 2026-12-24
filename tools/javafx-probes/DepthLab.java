// SPDX-License-Identifier: MIT
// What a depth buffer does to 2D nodes in JavaFX 21 (run with PRISM=es2): a red square at z -50 added before a blue
// one at z 0 that overlaps it, with and without a depth buffer and with a perspective camera; and whether the
// transparent corner of a near circle's box hides what is behind it.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.shape.Circle;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class DepthLab extends Application {
    static String at(WritableImage image, int x, int y) {
        return String.format("%08x", image.getPixelReader().getArgb(x, y));
    }

    @Override
    public void start(Stage stage) {
        Stage s = stage;
        for (boolean depth : new boolean[] {false, true})
            for (boolean perspective : new boolean[] {false, true}) {
                Rectangle near = new Rectangle(50, 50, 100, 100);
                near.setFill(Color.RED);
                near.setTranslateZ(-50);
                Rectangle far = new Rectangle(100, 100, 100, 100);
                far.setFill(Color.BLUE);
                Circle ring = new Circle(275, 75, 50, Color.GREEN); // its box corner at (230, 30) is transparent
                ring.setTranslateZ(-50);
                Rectangle behind = new Rectangle(225, 25, 100, 100);
                behind.setFill(Color.ORANGE);
                Scene scene = new Scene(new Group(near, far, ring, behind), 400, 300, depth);
                scene.setFill(Color.WHITE);
                if (perspective) scene.setCamera(new PerspectiveCamera());
                s.setScene(scene);
                if (!s.isShowing()) s.show();
                WritableImage image = scene.snapshot(null);
                System.out.println("depth " + depth + " perspective " + perspective + ": overlap " + at(image, 125, 125) + " near only " + at(image, 70, 70)
                    + " far only " + at(image, 180, 180) + " box corner of the near circle " + at(image, 232, 32) + " circle " + at(image, 275, 75));
            }
        Platform.exit();
    }
}
