// SPDX-License-Identifier: MIT
// How JavaFX 21 lights scaled shapes under a point light (run with PRISM=es2): the triangles of ScaledNormal2Lab under a
// point light far ahead (nearly the directional light along +z there) and one far ahead and to the left, diffuse and with
// only a highlight. Prints the colour in the middle.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.PerspectiveCamera;
import javafx.scene.PointLight;
import javafx.scene.Scene;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.MeshView;
import javafx.scene.shape.TriangleMesh;
import javafx.stage.Stage;

public class ScaledNormal3Lab extends Application {
    private Group root;
    private Scene scene;

    private void measure(String name, float[] points, double[] s, double power, double lx, double lz) {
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
        view.setScaleX(s[0]);
        view.setScaleY(s[1]);
        view.setScaleZ(s[2]);
        PointLight lamp = new PointLight(Color.WHITE);
        lamp.setTranslateX(200 + lx);
        lamp.setTranslateY(150);
        lamp.setTranslateZ(lz);
        root.getChildren().setAll(view, lamp);
        WritableImage image = scene.snapshot(null);
        System.out.println(String.format("%s%s light (%s, %s) scale (%s, %s, %s): middle %06x", name, power > 0 ? " power " + power : "", lx, lz, s[0], s[1], s[2],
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
        double[][] scales = {{1, 1, 1}, {2, 2, 2}, {0.5, 0.5, 0.5}, {1, 1, 2}, {1, 1, 0.5}, {2, 1, 1}};
        for (double[] s : scales)
            measure("slanted", slanted, s, 0, 0, -100000);
        for (double[] s : scales)
            measure("facing", facing, s, 0, 0, -100000);
        for (double[] s : scales)
            measure("slanted", slanted, s, 0, -100000, -100000);
        for (double[] s : scales)
            measure("facing", facing, s, 2, 0, -100000);
        for (double[] s : scales)
            measure("facing", facing, s, 1, -100000, -100000);
        Platform.exit();
    }
}
