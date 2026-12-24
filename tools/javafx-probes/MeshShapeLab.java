// SPDX-License-Identifier: MIT
// How JavaFX 21 divides spheres and cylinders (run with PRISM=es2): a sphere of radius 100 and a cylinder of radius 100
// and height 200 with few divisions, seen along y and along z through a parallel camera; prints where the silhouette
// reaches on rows and columns through the middle, and saves the pictures.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class MeshShapeLab extends Application {
    static String extent(WritableImage image) {
        PixelReader r = image.getPixelReader();
        int w = (int) image.getWidth(), h = (int) image.getHeight();
        StringBuilder sb = new StringBuilder();
        for (int y = 10; y < h; y += 20) {
            int x0 = -1, x1 = -1;
            for (int x = 0; x < w; x++)
                if ((r.getArgb(x, y) & 0xffffff) != 0xffffff) { if (x0 < 0) x0 = x; x1 = x; }
            sb.append(" y" + y + ":" + (x0 < 0 ? "-" : x0 + ".." + x1));
        }
        return sb.toString();
    }

    static void save(WritableImage image, String path) {
        int w = (int) image.getWidth(), h = (int) image.getHeight();
        java.awt.image.BufferedImage out = new java.awt.image.BufferedImage(w, h, java.awt.image.BufferedImage.TYPE_INT_ARGB);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                out.setRGB(x, y, image.getPixelReader().getArgb(x, y));
        try { javax.imageio.ImageIO.write(out, "png", new java.io.File(path)); } catch (java.io.IOException e) { throw new RuntimeException(e); }
    }

    @Override
    public void start(Stage stage) {
        Group root = new Group();
        Scene scene = new Scene(root, 300, 300, true);
        scene.setFill(Color.WHITE);
        scene.setCamera(new ParallelCamera());
        stage.setScene(scene);
        stage.show();
        Shape3D[] shapes = {new Sphere(100, 4), new Sphere(100, 8), new Sphere(100, 12), new Cylinder(100, 200, 3), new Cylinder(100, 200, 6)};
        String[] names = {"sphere 4", "sphere 8", "sphere 12", "cylinder 3", "cylinder 6"};
        for (int i = 0; i < shapes.length; i++)
            for (int look = 0; look < 2; look++) {
                Shape3D s = shapes[i];
                s.setMaterial(new PhongMaterial(Color.BLACK));
                s.getTransforms().setAll(new javafx.scene.transform.Translate(150, 150, 0));
                if (look == 1) s.getTransforms().add(new Rotate(90, Rotate.X_AXIS)); // looking along its y axis
                root.getChildren().setAll(s);
                WritableImage image = scene.snapshot(null);
                System.out.println(names[i] + (look == 0 ? " from the front:" : " from above:") + extent(image));
                String folder = System.getenv("SHOTS");
                if (folder != null) save(image, folder + "/" + names[i].replace(' ', '-') + "-" + look + ".png");
            }
        Platform.exit();
    }
}
