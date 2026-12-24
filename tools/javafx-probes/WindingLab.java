// SPDX-License-Identifier: MIT
// Which way round a triangle of a TriangleMesh faces the camera in JavaFX 21 (run with PRISM=es2), how a back face is
// lit when nothing is culled, and how wide the lines of DrawMode.LINE are.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.stage.Stage;

public class WindingLab extends Application {
    static MeshView triangle(float x, float[] order) {
        TriangleMesh mesh = new TriangleMesh();
        mesh.getPoints().addAll(x, 50, 0, x + 100, 50, 0, x, 150, 0);
        mesh.getTexCoords().addAll(0, 0);
        mesh.getFaces().addAll((int) order[0], 0, (int) order[1], 0, (int) order[2], 0);
        MeshView view = new MeshView(mesh);
        view.setMaterial(new PhongMaterial(Color.WHITE));
        return view;
    }

    @Override
    public void start(Stage stage) {
        Group root = new Group();
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        for (CullFace cull : CullFace.values()) {
            MeshView a = triangle(20, new float[] {0, 1, 2}); // right, then down on the screen
            MeshView b = triangle(220, new float[] {0, 2, 1});
            a.setCullFace(cull);
            b.setCullFace(cull);
            root.getChildren().setAll(a, b);
            WritableImage image = scene.snapshot(null);
            System.out.println("cull " + cull + ": 0,1,2 " + String.format("%06x", image.getPixelReader().getArgb(50, 80) & 0xffffff) + " 0,2,1 "
                + String.format("%06x", image.getPixelReader().getArgb(250, 80) & 0xffffff));
        }
        MeshView a = triangle(20, new float[] {0, 2, 1}); // the front
        a.setDrawMode(DrawMode.LINE);
        a.setCullFace(CullFace.NONE);
        root.getChildren().setAll(a);
        WritableImage image = scene.snapshot(null);
        StringBuilder sb = new StringBuilder("line mode, column x=60 from y 45 to 56:");
        for (int y = 45; y <= 56; y++) sb.append(String.format(" %06x", image.getPixelReader().getArgb(60, y) & 0xffffff));
        sb.append("; row y=100 from x 15 to 26:");
        for (int x = 15; x <= 26; x++) sb.append(String.format(" %06x", image.getPixelReader().getArgb(x, 100) & 0xffffff));
        sb.append("; inside 40,70: " + String.format("%06x", image.getPixelReader().getArgb(40, 70) & 0xffffff));
        System.out.println(sb);
        Platform.exit();
    }
}
