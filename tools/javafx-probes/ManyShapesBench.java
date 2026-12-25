// SPDX-License-Identifier: MIT
// The scene of examples/many-shapes in JavaFX 21, to compare frames per second on one machine:
//   PRISM=es2 ./run.sh ManyShapesBench [count] [seconds]
// (3D needs JavaFX's OpenGL pipeline: PRISM=es2.)
import javafx.animation.AnimationTimer;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Pos;
import javafx.scene.AmbientLight;
import javafx.scene.Group;
import javafx.scene.PerspectiveCamera;
import javafx.scene.PointLight;
import javafx.scene.Scene;
import javafx.scene.SceneAntialiasing;
import javafx.scene.SubScene;
import javafx.scene.control.Label;
import javafx.scene.layout.StackPane;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.Box;
import javafx.scene.shape.Shape3D;
import javafx.scene.shape.Sphere;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class ManyShapesBench extends Application {
    static int count = 400;
    static double seconds = 0;
    static boolean boxesOnly = false;

    @Override
    public void start(Stage stage) {
        Group shapes = new Group();
        int side = (int) Math.ceil(Math.cbrt(count));
        PhongMaterial shiny = new PhongMaterial(Color.CRIMSON);
        shiny.setSpecularColor(Color.WHITE);
        shiny.setSpecularPower(24);
        PhongMaterial plain = new PhongMaterial(Color.CORNFLOWERBLUE);
        for (int i = 0; i < count; i++) {
            Shape3D s = i % 2 == 0 && !boxesOnly ? new Sphere(12) : boxesOnly ? new Box(8, 8, 8) : new Box(18, 18, 18);
            s.setMaterial(i % 2 == 0 ? shiny : plain);
            s.setTranslateX((i % side - side / 2.0) * 40);
            s.setTranslateY((i / side % side - side / 2.0) * 40);
            s.setTranslateZ((i / (side * side) - side / 2.0) * 40);
            shapes.getChildren().add(s);
        }
        Rotate turn = new Rotate(0, Rotate.Y_AXIS);
        shapes.getTransforms().add(turn);
        PointLight light = new PointLight(Color.WHITE);
        light.setTranslateX(-300);
        light.setTranslateY(-300);
        light.setTranslateZ(-600);
        Group world = new Group(shapes, light, new AmbientLight(Color.gray(0.2)));
        world.setTranslateX(400);
        world.setTranslateY(300);
        world.setTranslateZ(side * 25.0);
        SubScene space = new SubScene(world, 800, 600, true, SceneAntialiasing.DISABLED);
        space.setFill(Color.BLACK);
        space.setCamera(new PerspectiveCamera());
        Label label = new Label(count + " shapes");
        label.setTextFill(Color.WHITE);
        StackPane root = new StackPane(space, label);
        StackPane.setAlignment(label, Pos.TOP_LEFT);
        stage.setScene(new Scene(root, 800, 600));
        stage.setTitle("Many shapes");
        stage.show();
        new AnimationTimer() {
            long start, second, frames, all;

            @Override
            public void handle(long now) {
                if (start == 0)
                    start = second = now;
                turn.setAngle((now - start) / 1e9 * 20);
                frames++;
                all++;
                if (now - second >= 1_000_000_000L) {
                    double fps = frames * 1e9 / (now - second);
                    label.setText(count + " shapes, " + Math.round(fps) + " frames per second");
                    System.out.printf("fps %.1f%n", fps);
                    frames = 0;
                    second = now;
                }
                if (seconds > 0 && (now - start) / 1e9 >= seconds) {
                    System.out.printf("mean fps %.1f over %.0f s with %d shapes%n", all * 1e9 / (now - start), seconds, count);
                    stop();
                    Platform.exit();
                }
            }
        }.start();
    }

    public static void main(String[] args) {
        if (args.length > 0)
            count = Math.max(1, Integer.parseInt(args[0]));
        if (args.length > 1)
            seconds = Double.parseDouble(args[1]);
        if (args.length > 2)
            boxesOnly = args[2].equals("boxes");
        launch(args);
    }
}
