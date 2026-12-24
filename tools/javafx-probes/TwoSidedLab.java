// SPDX-License-Identifier: MIT
// How JavaFX 21 smooths faces that share points but face opposite ways (run with PRISM=es2), as in the book's
// Tetrahedron: a triangle given as front and back face over the same points, a red point light in front; and the
// tetrahedron itself, sampled on its faces.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class TwoSidedLab extends Application {
    @Override
    public void start(Stage stage) {
        Group root = new Group();
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.WHITE);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        for (int k = 0; k < 3; k++) {
            TriangleMesh mesh = new TriangleMesh();
            mesh.getPoints().addAll(100, 50, 0, 300, 100, 60, 150, 250, 0);
            mesh.getTexCoords().addAll(0, 0);
            mesh.getFaces().addAll(0, 0, 2, 0, 1, 0); // the front
            if (k >= 1) mesh.getFaces().addAll(0, 0, 1, 0, 2, 0); // the back over the same points
            if (k == 2) mesh.getFaceSmoothingGroups().addAll(1, 2);
            MeshView view = new MeshView(mesh);
            PointLight light = new PointLight(Color.RED);
            light.setTranslateX(200);
            light.setTranslateY(150);
            light.setTranslateZ(-300);
            root.getChildren().setAll(view, light);
            WritableImage image = scene.snapshot(null);
            System.out.println(new String[] {"front only", "front and back, no groups", "front and back, groups 1 2"}[k] + ": "
                + String.format("150,100:%06x 200,150:%06x 250,120:%06x", image.getPixelReader().getArgb(150, 100) & 0xffffff, image.getPixelReader().getArgb(200, 150) & 0xffffff,
                    image.getPixelReader().getArgb(250, 120) & 0xffffff));
        }
        Platform.exit();
    }
}
