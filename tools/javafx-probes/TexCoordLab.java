// SPDX-License-Identifier: MIT
// Where JavaFX 21 puts the parts of a diffuse map on its shapes (run with PRISM=es2): a map of four quadrants (red at
// the top left, green top right, blue bottom left, yellow bottom right), white ambient light, a parallel camera;
// prints a grid of letters per view (r g b y, '.' for the black background, '?' for anything else). The screen's
// left, right, top and bottom of each view are, in the shape's own coordinates: front -x +x -y +y; +x side -z +z
// -y +y; +y side -x +x -z +z; +z side +x -x -y +y; -x side +z -z -y +y; -y side -x +x +z -z.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.*;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.scene.transform.Rotate;
import javafx.scene.transform.Translate;
import javafx.stage.Stage;

public class TexCoordLab extends Application {
    static char letter(int argb) {
        int r = (argb >> 16) & 255, g = (argb >> 8) & 255, b = argb & 255;
        if (r < 40 && g < 40 && b < 40) return '.';
        if (r > 200 && g > 200 && b < 60) return 'y';
        if (r > 200 && g < 60 && b < 60) return 'r';
        if (g > 200 && r < 60 && b < 60) return 'g';
        if (b > 200 && r < 60 && g < 60) return 'b';
        return '?';
    }

    @Override
    public void start(Stage stage) {
        WritableImage map = new WritableImage(64, 64);
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++)
                map.getPixelWriter().setColor(x, y, y < 32 ? (x < 32 ? Color.RED : Color.LIME) : (x < 32 ? Color.BLUE : Color.YELLOW));
        Group root = new Group();
        Scene scene = new Scene(root, 300, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new ParallelCamera());
        stage.setScene(scene);
        stage.show();
        String[] looks = {"front (-z side)", "turned 90 about y (the +x side)", "turned -90 about x (the +y side)", "turned 180 about y (the +z side)",
            "turned -90 about y (the -x side)", "turned 90 about x (the -y side)"};
        Shape3D[] shapes = {new Box(200, 200, 200), new Sphere(100), new Cylinder(100, 200)};
        for (Shape3D s : shapes) {
            PhongMaterial m = new PhongMaterial(Color.WHITE);
            m.setDiffuseMap(map);
            s.setMaterial(m);
            for (int look = 0; look < looks.length; look++) {
                s.getTransforms().setAll(new Translate(150, 150, 0));
                if (look == 1) s.getTransforms().add(new Rotate(90, Rotate.Y_AXIS));
                if (look == 2) s.getTransforms().add(new Rotate(-90, Rotate.X_AXIS));
                if (look == 3) s.getTransforms().add(new Rotate(180, Rotate.Y_AXIS));
                if (look == 4) s.getTransforms().add(new Rotate(-90, Rotate.Y_AXIS));
                if (look == 5) s.getTransforms().add(new Rotate(90, Rotate.X_AXIS));
                root.getChildren().setAll(s, new AmbientLight(Color.WHITE));
                WritableImage image = scene.snapshot(null);
                StringBuilder sb = new StringBuilder(s.getClass().getSimpleName() + " " + looks[look] + ":\n");
                for (int y = 55; y < 250; y += 15) {
                    sb.append("  ");
                    for (int x = 55; x < 250; x += 8) sb.append(letter(image.getPixelReader().getArgb(x, y)));
                    sb.append('\n');
                }
                System.out.print(sb);
            }
        }
        Platform.exit();
    }
}
