// SPDX-License-Identifier: MIT
// How JavaFX 21 lights shapes under a scale (run with PRISM=es2): a triangle at 45 degrees (normal (-1, 0, -1) / sqrt 2)
// and one facing the camera (normal (0, 0, -1)), scaled in several ways, under a directional light along +z, and the one
// facing the camera with only a white highlight (a black diffuse colour) under the directional light, with powers 1 and 2.
// Then the one facing the camera under a directional light at 45 degrees (direction (1, 0, 1)), diffuse and highlight.
// Prints the colour in the middle.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Point3D;
import javafx.scene.DirectionalLight;
import javafx.scene.Group;
import javafx.scene.LightBase;
import javafx.scene.PerspectiveCamera;
import javafx.scene.Scene;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.MeshView;
import javafx.scene.shape.TriangleMesh;
import javafx.stage.Stage;

public class ScaledNormal2Lab extends Application {
    private Group root;
    private Scene scene;

    private void measure(String name, float[] points, double sx, double sy, double sz, double power, LightBase light) {
        TriangleMesh mesh = new TriangleMesh();
        mesh.getPoints().addAll(points);
        mesh.getTexCoords().addAll(0, 0);
        mesh.getFaces().addAll(0, 0, 1, 0, 2, 0, 0, 0, 2, 0, 1, 0);
        MeshView view = new MeshView(mesh);
        PhongMaterial material = new PhongMaterial(power > 0 ? Color.BLACK : Color.WHITE);
        if (power > 0) {
            material.setSpecularColor(Color.WHITE);
            material.setSpecularPower(power);
        }
        view.setMaterial(material);
        view.setTranslateX(200);
        view.setTranslateY(150);
        view.setScaleX(sx);
        view.setScaleY(sy);
        view.setScaleZ(sz);
        root.getChildren().setAll(view, light);
        WritableImage image = scene.snapshot(null);
        System.out.println(String.format("%s%s scale (%s, %s, %s): middle %06x", name, power > 0 ? " power " + power : "", sx, sy, sz,
                                         image.getPixelReader().getArgb(195, 150) & 0xffffff));
    }

    @Override
    public void start(Stage stage) {
        root = new Group();
        scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        float[] slanted = {-50, -50, -50, -50, 50, -50, 50, 0, 50};
        float[] facing = {-50, -50, 0, -50, 50, 0, 50, 0, 0};
        double[][] scales = {{1, 1, 1}, {2, 2, 2}, {0.5, 0.5, 0.5}, {2, 1, 1}, {1, 2, 1}, {1, 1, 0.25}, {1, 1, 2}, {1, 1, 0.5}};
        for (double[] s : scales)
            measure("slanted", slanted, s[0], s[1], s[2], 0, new DirectionalLight());
        for (double[] s : scales)
            measure("facing", facing, s[0], s[1], s[2], 0, new DirectionalLight());
        double[][] shinyScales = {{1, 1, 1}, {1, 1, 0.5}, {1, 1, 0.75}, {1, 1, 0.9}, {1, 1, 2}, {0.5, 0.5, 0.5}, {2, 1, 1}};
        for (double power : new double[] {1, 2})
            for (double[] s : shinyScales)
                measure("facing", facing, s[0], s[1], s[2], power, new DirectionalLight());
        for (double power : new double[] {1, 2})
            for (double[] s : shinyScales)
                measure("slanted", slanted, s[0], s[1], s[2], power, new DirectionalLight());
        double[][] obliqueScales = {{1, 1, 1}, {1, 1, 0.5}, {1, 1, 2}, {2, 1, 1}, {0.5, 1, 1}, {1, 2, 1}};
        for (double power : new double[] {0, 1})
            for (double[] s : obliqueScales) {
                DirectionalLight light = new DirectionalLight();
                light.setDirection(new Point3D(1, 0, 1));
                measure("oblique", facing, s[0], s[1], s[2], power, light);
            }
        Platform.exit();
    }
}
