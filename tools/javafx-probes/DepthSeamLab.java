// SPDX-License-Identifier: MIT
// JavaFX 21: two rectangles in a SubScene with a depth buffer, the nearer one first in the list; the colors across the right edge of the
// nearer one where the farther one lies behind it, to see whether its smoothed edge shows the background instead of the card behind.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.PerspectiveCamera;
import javafx.scene.Scene;
import javafx.scene.SceneAntialiasing;
import javafx.scene.SubScene;
import javafx.scene.image.PixelReader;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class DepthSeamLab extends Application {
    @Override
    public void start(Stage stage) {
        Rectangle near = new Rectangle(-60, -40, 120, 80);
        near.setFill(Color.web("#4dabf7"));
        near.setTranslateZ(-40);
        Rectangle far = new Rectangle(-20, -10, 120, 80);
        far.setFill(Color.web("#ff8787"));
        far.setTranslateZ(40);
        PerspectiveCamera camera = new PerspectiveCamera(true);
        camera.setTranslateZ(-500);
        camera.setFarClip(2000);
        SubScene world = new SubScene(new Group(new Group(near, far)), 300, 160, true, SceneAntialiasing.DISABLED);
        world.setFill(Color.WHITE);
        world.setCamera(camera);
        stage.setScene(new Scene(new Group(world), 300, 160));
        stage.show();
        Platform.runLater(() -> {
            PixelReader reader = world.snapshot(null, null).getPixelReader();
            int y = 80;
            int edge = -1;
            for (int x = 0; x < 300; x++) {
                Color c = reader.getColor(x, y);
                if (edge < 0 && c.getBlue() > 0.8 && c.getRed() < 0.5) edge = x;
            }
            StringBuilder row = new StringBuilder();
            for (int x = 100; x < 230; x++) {
                Color c = reader.getColor(x, y);
                row.append(String.format("%d:%02x%02x%02x ", x, (int) (c.getRed() * 255), (int) (c.getGreen() * 255), (int) (c.getBlue() * 255)));
            }
            System.out.println(row);
            Platform.exit();
        });
    }
}
