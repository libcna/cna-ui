// SPDX-License-Identifier: MIT
// What the bump map of PhongMaterial does in JavaFX 21 (run with PRISM=es2): a white wall facing the camera, whose bump
// map has one colour, lit by a directional light from one side; the colour in the middle of the wall. Which way a colour
// of the map turns the normal follows from which light brightens the wall.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Point3D;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.Box;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class BumpLab extends Application {
    static WritableImage plain(Color c) {
        WritableImage image = new WritableImage(8, 8);
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) image.getPixelWriter().setColor(x, y, c);
        return image;
    }

    @Override
    public void start(Stage stage) {
        Box wall = new Box(300, 200, 10);
        wall.setTranslateX(200);
        wall.setTranslateY(150);
        wall.setTranslateZ(5);
        DirectionalLight light = new DirectionalLight(Color.WHITE);
        Group root = new Group(wall, light);
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        Object[][] maps = {
            {"flat", Color.rgb(128, 128, 255)}, {"+r", Color.rgb(255, 128, 128)}, {"-r", Color.rgb(0, 128, 128)},
            {"+g", Color.rgb(128, 255, 128)}, {"-g", Color.rgb(128, 0, 128)}, {"half +r", Color.rgb(192, 128, 222)},
            {"b 128", Color.rgb(128, 128, 128)},
        };
        Object[][] lights = {
            {"from the front", new Point3D(0, 0, 1)}, {"from -x", new Point3D(1, 0, 0)}, {"from +x", new Point3D(-1, 0, 0)},
            {"from -y (above)", new Point3D(0, 1, 0)}, {"from +y (below)", new Point3D(0, -1, 0)},
            {"from -x and the front", new Point3D(1, 0, 1)},
        };
        for (double turn : new double[] {0, 90}) {
            // turned 90 degrees about y, the wall shows its face that was at +x: its u runs along z
            wall.getTransforms().setAll(new Rotate(turn, Rotate.Y_AXIS));
            for (Object[] map : maps) {
                PhongMaterial m = new PhongMaterial(Color.WHITE);
                m.setBumpMap(plain((Color) map[1]));
                wall.setMaterial(m);
                StringBuilder sb = new StringBuilder("turn " + (int) turn + ", map " + map[0] + ":");
                for (Object[] l : lights) {
                    Point3D d = (Point3D) l[1];
                    if (turn == 90) // the same light relative to the turned face
                        d = new Point3D(-d.getZ(), d.getY(), d.getX());
                    light.setDirection(d);
                    WritableImage image = scene.snapshot(null);
                    sb.append(String.format(" [%s] %06x", l[0], image.getPixelReader().getArgb(200, 150) & 0xffffff));
                }
                System.out.println(sb);
            }
        }
        Platform.exit();
    }
}
