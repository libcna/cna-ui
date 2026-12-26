// SPDX-License-Identifier: MIT
// A circle of radius 50 painted with a RadialGradient that repeats, not proportional, centered at 50,50 with a radius of 15
// (ORANGE to PURPLE): its colors at some points, and the snapshot written as radial-repeat-fx.ppm.

import java.io.FileOutputStream;

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.CycleMethod;
import javafx.scene.paint.RadialGradient;
import javafx.scene.paint.Stop;
import javafx.scene.shape.Circle;
import javafx.stage.Stage;

public class RadialRepeatLab extends Application {
    @Override
    public void start(Stage stage) throws Exception {
        Circle circle = new Circle(50, new RadialGradient(0, 0, 50, 50, 15, false, CycleMethod.REPEAT, new Stop(0, Color.ORANGE), new Stop(1, Color.PURPLE)));
        Group group = new Group(circle);
        stage.setScene(new Scene(group, 120, 120));
        stage.show();
        Platform.runLater(() -> {
            WritableImage image = group.snapshot(null, null);
            PixelReader reader = image.getPixelReader();
            int w = (int) image.getWidth(), h = (int) image.getHeight();
            System.out.println("snapshot " + w + "x" + h);
            for (int[] p : new int[][] {{50, 50}, {30, 30}, {10, 50}, {50, 10}, {20, 20}, {80, 80}, {90, 50}})
                System.out.println("pixel " + p[0] + "," + p[1] + " (local " + (p[0] - 50) + "," + (p[1] - 50) + "): " + reader.getColor(p[0], p[1]));
            try (FileOutputStream out = new FileOutputStream("radial-repeat-fx.ppm")) {
                out.write(("P6\n" + w + " " + h + "\n255\n").getBytes());
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x++) {
                        int argb = reader.getArgb(x, y);
                        out.write((argb >> 16) & 255);
                        out.write((argb >> 8) & 255);
                        out.write(argb & 255);
                    }
            } catch (Exception e) {
                e.printStackTrace();
            }
            Platform.exit();
        });
    }
}
