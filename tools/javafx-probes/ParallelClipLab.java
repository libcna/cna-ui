// SPDX-License-Identifier: MIT
// How far in z a ParallelCamera (or none) draws, for two sizes of the scene, with and without a depth buffer, and in
// a SubScene (run with PRISM=es2).
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class ParallelClipLab extends Application {
    static boolean red(WritableImage image) {
        int argb = image.getPixelReader().getArgb(150, 150);
        return ((argb >> 16) & 0xff) > 200 && ((argb >> 8) & 0xff) < 60;
    }

    static String range(Scene scene, Rectangle square) {
        double lo = Double.NaN, hi = Double.NaN;
        for (int z = -2000; z <= 2000; z += 1) {
            square.setTranslateZ(z);
            if (red(scene.snapshot(null))) { if (Double.isNaN(lo)) lo = z; hi = z; }
            if (z % 50 == 0 && Double.isNaN(lo) && z > 0) break;
            if (!Double.isNaN(lo) && Double.isNaN(hi)) break;
        }
        return lo + " .. " + hi;
    }

    @Override
    public void start(Stage stage) {
        for (int height : new int[] {300, 600})
            for (boolean depth : new boolean[] {true, false}) {
                Rectangle square = new Rectangle(100, 100, 100, 100);
                square.setFill(Color.RED);
                Scene scene = new Scene(new Group(square), 400, height, depth);
                scene.setFill(Color.WHITE);
                stage.setScene(scene);
                if (!stage.isShowing()) stage.show();
                System.out.println("height " + height + " depth " + depth + ": no camera " + range(scene, square));
                scene.setCamera(new ParallelCamera());
                System.out.println("height " + height + " depth " + depth + ": parallel " + range(scene, square));
            }
        Platform.exit();
    }
}
