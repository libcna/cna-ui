// SPDX-License-Identifier: MIT
// How JavaFX 21 smooths the faces of a TriangleMesh without normals (run with PRISM=es2): two triangles that share an
// edge, folded 90 degrees along it, lit from the eye; the colour along a row across both, without smoothing groups,
// with one group, with two groups, and with the shared points given twice.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.stage.Stage;

public class SmoothingLab extends Application {
    @Override
    public void start(Stage stage) {
        Group root = new Group();
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        String[] names = {"no groups", "groups 1 1", "groups 1 2", "points twice"};
        for (int k = 0; k < names.length; k++) {
            TriangleMesh mesh = new TriangleMesh();
            // the fold: the edge from (200,50,0) to (200,250,0); one triangle goes to the left and back, one to the right and back
            mesh.getPoints().addAll(200, 50, 0, 200, 250, 0, 60, 150, 140, 340, 150, 140, 200, 50, 0, 200, 250, 0);
            mesh.getTexCoords().addAll(0, 0);
            if (k < 3) mesh.getFaces().addAll(0, 0, 2, 0, 1, 0, 0, 0, 1, 0, 3, 0);
            else mesh.getFaces().addAll(0, 0, 2, 0, 1, 0, 4, 0, 5, 0, 3, 0);
            if (k == 1) mesh.getFaceSmoothingGroups().addAll(1, 1);
            if (k == 2) mesh.getFaceSmoothingGroups().addAll(1, 2);
            MeshView view = new MeshView(mesh);
            view.setMaterial(new PhongMaterial(Color.WHITE));
            view.setCullFace(CullFace.NONE);
            root.getChildren().setAll(view);
            WritableImage image = scene.snapshot(null);
            StringBuilder sb = new StringBuilder(names[k] + ":");
            for (int x = 110; x <= 290; x += 20) sb.append(String.format(" %d:%06x", x, image.getPixelReader().getArgb(x, 150) & 0xffffff));
            System.out.println(sb);
        }
        Platform.exit();
    }
}
