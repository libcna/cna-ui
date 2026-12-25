// SPDX-License-Identifier: MIT
// Where the latitudes of a texture lie on a Sphere in JavaFX 21 (run with PRISM=es2): a texture whose rows change colour
// every 1/8 of its height, on a sphere of radius 5 seen by the camera of Ensemble8's 3D Sphere (Rotate -20 about y and
// x, Translate 0, 0, -20), lit only by a white ambient light. Prints the rows of the picture where the colour changes in
// its middle column.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.AmbientLight;
import javafx.scene.Group;
import javafx.scene.PerspectiveCamera;
import javafx.scene.Scene;
import javafx.scene.SubScene;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.Sphere;
import javafx.scene.transform.Rotate;
import javafx.scene.transform.Translate;
import javafx.stage.Stage;

public class SphereLatitudeLab extends Application {
    @Override
    public void start(Stage stage) {
        WritableImage texture = new WritableImage(64, 64);
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++)
                texture.getPixelWriter().setColor(x, y, (y / 8) % 2 == 0 ? Color.RED : Color.BLUE);
        for (double tilt : new double[] {-20, 0}) {
            PhongMaterial material = new PhongMaterial(Color.WHITE);
            material.setDiffuseMap(texture);
            Sphere earth = new Sphere(5);
            earth.setMaterial(material);
            PerspectiveCamera camera = new PerspectiveCamera(true);
            camera.getTransforms().addAll(new Rotate(-20, Rotate.Y_AXIS), new Rotate(tilt, Rotate.X_AXIS), new Translate(0, 0, -20));
            Group root = new Group(camera, earth, new AmbientLight(Color.WHITE));
            SubScene sub = new SubScene(root, 400, 300, true, null);
            sub.setFill(Color.WHITE);
            sub.setCamera(camera);
            stage.setScene(new Scene(new Group(sub)));
            stage.show();
            WritableImage image = sub.snapshot(null, null);
            PixelReader r = image.getPixelReader();
            StringBuilder sb = new StringBuilder("tilt " + tilt + ":");
            int last = -1;
            for (int y = 0; y < 300; y++) {
                Color c = r.getColor(200, y);
                int kind = c.getRed() > 0.6 && c.getBlue() > 0.6 ? 0 : c.getRed() > c.getBlue() ? 1 : 2;
                if (kind != last)
                    sb.append(" ").append(y).append(kind == 0 ? "w" : kind == 1 ? "r" : "b");
                last = kind;
            }
            System.out.println(sb);
        }
        Platform.exit();
    }
}
