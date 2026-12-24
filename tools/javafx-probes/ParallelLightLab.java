// SPDX-License-Identifier: MIT
// Where the default light of JavaFX 21 is with a parallel camera or none (run with PRISM=es2): a white wall facing the
// camera, sampled along a row and a column, in scenes of two sizes, and a wall turned 60 degrees about y.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.Box;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class ParallelLightLab extends Application {
    @Override
    public void start(Stage stage) {
        boolean first = true;
        for (int[] size : new int[][] {{400, 300}, {600, 600}})
            for (int camera = 0; camera < 3; camera++)
                for (int turn : new int[] {0, 60}) {
                    int w = size[0], h = size[1];
                    Box wall = new Box(w, h, 10);
                    wall.setTranslateX(w / 2.0);
                    wall.setTranslateY(h / 2.0);
                    wall.setTranslateZ(5);
                    wall.setRotationAxis(Rotate.Y_AXIS);
                    wall.setRotate(turn);
                    wall.setMaterial(new PhongMaterial(Color.WHITE));
                    Scene scene = new Scene(new Group(wall), w, h, true);
                    scene.setFill(Color.BLACK);
                    if (camera == 1) scene.setCamera(new ParallelCamera());
                    if (camera == 2) scene.setCamera(new PerspectiveCamera());
                    stage.setScene(scene);
                    if (first) { stage.show(); first = false; }
                    WritableImage image = scene.snapshot(null);
                    StringBuilder sb = new StringBuilder(w + "x" + h + " " + (camera == 0 ? "no camera" : camera == 1 ? "parallel" : "perspective") + " turned " + turn + ": row");
                    for (int i = 1; i < 10; i++) sb.append(String.format(" %06x", image.getPixelReader().getArgb(w * i / 10, h / 2) & 0xffffff));
                    sb.append(" column");
                    for (int i = 1; i < 10; i += 2) sb.append(String.format(" %06x", image.getPixelReader().getArgb(w / 2, h * i / 10) & 0xffffff));
                    System.out.println(sb);
                }
        Platform.exit();
    }
}
