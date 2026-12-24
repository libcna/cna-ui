// SPDX-License-Identifier: MIT
// Whether ambient lights count among the three lights a shape takes in JavaFX 21 (run with PRISM=es2), which three
// are taken when some are out of scope, and the values of the light nodes.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.stage.Stage;

public class LightCountLab extends Application {
    static PointLight light(Color c) {
        PointLight l = new PointLight(c);
        l.setTranslateX(200);
        l.setTranslateY(150);
        l.setTranslateZ(-300);
        return l;
    }

    @Override
    public void start(Stage stage) {
        for (LightBase l : new LightBase[] {new AmbientLight(), new PointLight(), new SpotLight(), new DirectionalLight()})
            System.out.println(l.getClass().getSimpleName() + ": typeSelector " + l.getTypeSelector() + " styleClass [" + l.getStyleClass() + "] bounds " + l.getBoundsInLocal()
                + " layout " + l.getLayoutBounds() + " scope " + l.getScope().size() + " pickOnBounds " + l.isPickOnBounds() + " mouseTransparent " + l.isMouseTransparent());
        Box wall = new Box(400, 300, 10);
        wall.setTranslateX(200);
        wall.setTranslateY(150);
        wall.setTranslateZ(5);
        wall.setMaterial(new PhongMaterial(Color.WHITE));
        Group root = new Group(wall);
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        Object[][] cases = {
            {"ambient 64 red first, then green, blue, white points 64", new Node[] {new AmbientLight(Color.rgb(64, 0, 0)), light(Color.rgb(0, 64, 0)), light(Color.rgb(0, 0, 64)), light(Color.rgb(64, 64, 64))}},
            {"green, blue, white points 64, then ambient 64 red", new Node[] {light(Color.rgb(0, 64, 0)), light(Color.rgb(0, 0, 64)), light(Color.rgb(64, 64, 64)), new AmbientLight(Color.rgb(64, 0, 0))}},
            {"two ambients red and green 64, then blue and white points", new Node[] {new AmbientLight(Color.rgb(64, 0, 0)), new AmbientLight(Color.rgb(0, 64, 0)), light(Color.rgb(0, 0, 64)), light(Color.rgb(64, 64, 64))}},
            {"four points, the first scoped away: red(away), green, blue, white", null},
            {"four points, the first off: red(off), green, blue, white", null},
        };
        for (Object[] c : cases) {
            Node[] lights = (Node[]) c[1];
            if (lights == null) {
                PointLight first = light(Color.rgb(64, 0, 0));
                if (((String) c[0]).contains("away")) first.getScope().add(new Group());
                else first.setLightOn(false);
                lights = new Node[] {first, light(Color.rgb(0, 64, 0)), light(Color.rgb(0, 0, 64)), light(Color.rgb(64, 64, 64))};
            }
            root.getChildren().setAll(wall);
            root.getChildren().addAll(lights);
            WritableImage image = scene.snapshot(null);
            System.out.println(c[0] + ": " + String.format("%06x", image.getPixelReader().getArgb(200, 150) & 0xffffff));
        }
        Platform.exit();
    }
}
