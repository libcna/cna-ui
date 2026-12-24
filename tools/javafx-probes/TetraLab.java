// SPDX-License-Identifier: MIT
// The book's Tetrahedron in JavaFX 21 (run with PRISM=es2), with its two-sided faces and with the front faces only,
// with and without smoothing groups: the colours on a grid over the 200x150 scene.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class TetraLab extends Application {
    static final float[] POINTS = {10, 10, 10, 20, 20, 0, 0, 20, 0, 10, 20, 20};
    static final float[] TEX = {0.50f, 0.33f, 0.25f, 0.75f, 0.50f, 1.00f, 0.66f, 0.66f, 1.00f, 0.35f, 0.90f, 0.00f, 0.10f, 0.00f, 0.00f, 0.35f};
    static final int[] FRONT = {0, 0, 2, 1, 1, 3, 0, 0, 1, 4, 3, 5, 0, 0, 3, 6, 2, 7, 1, 3, 3, 2, 2, 1};
    static final int[] BOTH = {0, 0, 2, 1, 1, 3, 0, 0, 1, 3, 2, 1, 0, 0, 1, 4, 3, 5, 0, 0, 3, 5, 1, 4, 0, 0, 3, 6, 2, 7, 0, 0, 2, 7, 3, 6, 1, 3, 3, 2, 2, 1, 1, 3, 2, 1, 3, 2};

    @Override
    public void start(Stage stage) {
        String[] names = {"two-sided", "front only", "two-sided, every face its own group", "front only, every face its own group"};
        boolean first = true;
        for (int k = 0; k < names.length; k++) {
            TriangleMesh mesh = new TriangleMesh();
            mesh.getPoints().addAll(POINTS);
            mesh.getTexCoords().addAll(TEX);
            int[] faces = k % 2 == 0 ? BOTH : FRONT;
            mesh.getFaces().addAll(faces);
            if (k >= 2)
                for (int f = 0; f < faces.length / 6; f++) mesh.getFaceSmoothingGroups().addAll(1 << f);
            MeshView meshView = new MeshView(mesh);
            meshView.setTranslateX(250);
            meshView.setTranslateY(50);
            meshView.setTranslateZ(400);
            meshView.setScaleX(10.0);
            meshView.setScaleY(20.0);
            meshView.setScaleZ(10.0);
            PerspectiveCamera camera = new PerspectiveCamera(false);
            camera.setTranslateX(100);
            camera.setTranslateY(0);
            camera.setTranslateZ(100);
            PointLight redLight = new PointLight();
            redLight.setColor(Color.RED);
            redLight.setTranslateX(250);
            redLight.setTranslateY(-100);
            redLight.setTranslateZ(250);
            Group root = new Group(meshView, redLight);
            root.setRotationAxis(Rotate.Y_AXIS);
            root.setRotate(45);
            Scene scene = new Scene(root, 200, 150, true);
            scene.setCamera(camera);
            stage.setScene(scene);
            if (first) { stage.show(); first = false; }
            WritableImage image = scene.snapshot(null);
            StringBuilder sb = new StringBuilder(names[k] + ":");
            for (int y = 20; y < 150; y += 20)
                for (int x = 60; x < 200; x += 15) {
                    int c = image.getPixelReader().getArgb(x, y) & 0xffffff;
                    if (c != 0xffffff) sb.append(String.format(" %d,%d:%06x", x, y, c));
                }
            System.out.println(sb);
        }
        Platform.exit();
    }
}
