// SPDX-License-Identifier: MIT
// How JavaFX 21 turns normals under an uneven scale (run with PRISM=es2): a flat triangle at 45 degrees in the plane
// x = z (its normal (-1, 0, -1) / sqrt 2), scaled by sz along z, lit by a directional light along +z. The true normal
// gives a brightness of 1 / sqrt(1 + 1 / sz^2) ... and the model matrix sz / sqrt(1 + sz^2).
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.stage.Stage;

public class ScaledNormalLab extends Application {
    @Override
    public void start(Stage stage) {
        Group root = new Group();
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        for (double sz : new double[] {1, 2, 0.5, 4}) {
            TriangleMesh mesh = new TriangleMesh();
            mesh.getPoints().addAll(-50, -50, -50, -50, 50, -50, 50, 0, 50);
            mesh.getTexCoords().addAll(0, 0);
            mesh.getFaces().addAll(0, 0, 1, 0, 2, 0, 0, 0, 2, 0, 1, 0);
            MeshView view = new MeshView(mesh);
            view.setMaterial(new PhongMaterial(Color.WHITE));
            view.setTranslateX(200);
            view.setTranslateY(150);
            view.setScaleZ(sz);
            DirectionalLight light = new DirectionalLight();
            root.getChildren().setAll(view, light);
            WritableImage image = scene.snapshot(null);
            System.out.println(String.format("scale z %s: middle %06x", sz, image.getPixelReader().getArgb(195, 150) & 0xffffff));
        }
        Platform.exit();
    }
}
