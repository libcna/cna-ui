// SPDX-License-Identifier: MIT
// More about the lights of JavaFX 21 (run with PRISM=es2): an invisible light, many lights at once, scope and
// exclusion scope through groups, a light in a sub-scene and its parent scene, and a light that is moved.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.stage.Stage;

public class LightScopeLab extends Application {
    static Box wall(double x) {
        Box b = new Box(80, 300, 10);
        b.setTranslateX(x);
        b.setTranslateY(150);
        b.setTranslateZ(5);
        b.setMaterial(new PhongMaterial(Color.WHITE));
        return b;
    }

    static PointLight light(Color c, double x) {
        PointLight l = new PointLight(c);
        l.setTranslateX(x);
        l.setTranslateY(150);
        l.setTranslateZ(-300);
        return l;
    }

    static String row(Scene scene) {
        WritableImage image = scene.snapshot(null);
        StringBuilder sb = new StringBuilder();
        for (int x = 40; x < 400; x += 80) sb.append(String.format(" %d:%06x", x, image.getPixelReader().getArgb(x, 150) & 0xffffff));
        return sb.toString();
    }

    @Override
    public void start(Stage stage) {
        Group root = new Group();
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        Box a = wall(40), b = wall(120), c = wall(200), d = wall(280), e = wall(360);
        Group left = new Group(a, b), right = new Group(d, e);
        root.getChildren().setAll(left, c, right);
        PointLight invisible = light(Color.WHITE, 200);
        invisible.setVisible(false);
        root.getChildren().add(invisible);
        System.out.println("an invisible light:" + row(scene));
        root.getChildren().remove(invisible);
        Color[] colors = {Color.rgb(64, 0, 0), Color.rgb(0, 64, 0), Color.rgb(0, 0, 64), Color.rgb(64, 64, 0), Color.rgb(0, 64, 64), Color.rgb(64, 0, 64), Color.rgb(32, 32, 32), Color.rgb(16, 16, 16), Color.rgb(8, 8, 8), Color.rgb(4, 4, 4)};
        for (int n : new int[] {1, 2, 3, 4, 5, 6, 8, 10}) {
            Group lights = new Group();
            for (int i = 0; i < n; i++) lights.getChildren().add(light(colors[i], 200));
            root.getChildren().setAll(left, c, right, lights);
            System.out.println(n + " lights at the middle:" + row(scene));
        }
        PointLight scoped = light(Color.WHITE, 200);
        scoped.getScope().addAll(left, c);
        root.getChildren().setAll(left, c, right, scoped);
        System.out.println("scope left group and the middle wall:" + row(scene));
        scoped.getScope().clear();
        scoped.getExclusionScope().add(left);
        System.out.println("exclusion scope left group:" + row(scene));
        scoped.getScope().add(a);
        System.out.println("scope wall a and exclusion scope its group:" + row(scene));
        scoped.getExclusionScope().setAll(a);
        scoped.getScope().setAll(left);
        System.out.println("scope its group and exclusion scope wall a:" + row(scene));
        scoped.getScope().clear();
        scoped.getExclusionScope().clear();
        scoped.setTranslateX(40);
        System.out.println("moved to x 40:" + row(scene));
        PointLight inSub = light(Color.WHITE, 200);
        SubScene sub = new SubScene(new Group(wall(40), inSub), 400, 300, true, SceneAntialiasing.DISABLED);
        sub.setTranslateY(0);
        root.getChildren().setAll(sub, light(Color.rgb(0, 0, 255), 360));
        System.out.println("a light in a sub-scene and a blue one outside:" + row(scene));
        Platform.exit();
    }
}
