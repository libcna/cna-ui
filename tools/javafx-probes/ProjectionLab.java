// SPDX-License-Identifier: MIT
// Where a square of 100 at (100, 100) is drawn at several depths through the cameras of JavaFX 21 (run with
// PRISM=es2): the box of its red pixels in a snapshot of a 400x300 scene with a depth buffer, or "gone" when it is
// clipped away.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import java.util.function.Supplier;

public class ProjectionLab extends Application {
    static String redBox(WritableImage image) {
        PixelReader r = image.getPixelReader();
        int x0 = Integer.MAX_VALUE, y0 = Integer.MAX_VALUE, x1 = -1, y1 = -1;
        for (int y = 0; y < (int) image.getHeight(); y++)
            for (int x = 0; x < (int) image.getWidth(); x++) {
                int argb = r.getArgb(x, y);
                if (((argb >> 16) & 0xff) > 200 && ((argb >> 8) & 0xff) < 60 && (argb & 0xff) < 60) {
                    x0 = Math.min(x0, x); y0 = Math.min(y0, y); x1 = Math.max(x1, x); y1 = Math.max(y1, y);
                }
            }
        return x1 < 0 ? "gone" : x0 + "," + y0 + " .. " + x1 + "," + y1 + " (" + (x1 - x0 + 1) + "x" + (y1 - y0 + 1) + ")";
    }

    @Override
    public void start(Stage stage) {
        Rectangle square = new Rectangle(100, 100, 100, 100);
        square.setFill(Color.RED);
        Group root = new Group(square);
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.WHITE);
        stage.setScene(scene);
        stage.show();
        double[] depths = {-1000, -500, -200, -100, 0, 100, 200, 500, 1000, 1500, 2000, 5000, 10000, 50000};
        String[] names = {"default (no camera)", "parallel", "perspective", "perspective fov 60", "perspective horizontal fov", "perspective moved -100,-50,-200",
            "fixed eye at -600", "fixed eye at -600 far 2000", "parallel near 5 far 50"};
        Supplier<?>[] cameras = {() -> null, ParallelCamera::new, PerspectiveCamera::new, () -> { PerspectiveCamera c = new PerspectiveCamera(); c.setFieldOfView(60); return c; },
            () -> { PerspectiveCamera c = new PerspectiveCamera(); c.setVerticalFieldOfView(false); return c; },
            () -> { PerspectiveCamera c = new PerspectiveCamera(); c.setTranslateX(-100); c.setTranslateY(-50); c.setTranslateZ(-200); return c; },
            () -> { PerspectiveCamera c = new PerspectiveCamera(true); c.setTranslateX(150); c.setTranslateY(150); c.setTranslateZ(-600); return c; },
            () -> { PerspectiveCamera c = new PerspectiveCamera(true); c.setTranslateX(150); c.setTranslateY(150); c.setTranslateZ(-600); c.setFarClip(2000); return c; },
            () -> { ParallelCamera c = new ParallelCamera(); c.setNearClip(5); c.setFarClip(50); return c; }};
        for (int i = 0; i < names.length; i++) {
            scene.setCamera((Camera) cameras[i].get());
            StringBuilder sb = new StringBuilder(names[i] + ":");
            for (double z : depths) {
                square.setTranslateZ(z);
                sb.append("\n  z " + z + ": " + redBox(scene.snapshot(null)));
            }
            System.out.println(sb);
        }
        Platform.exit();
    }
}
