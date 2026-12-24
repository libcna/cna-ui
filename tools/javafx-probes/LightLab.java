// SPDX-License-Identifier: MIT
// The light of JavaFX 21 on a large white square facing the camera (run with PRISM=es2), sampled along a row: the
// defaults of the lights, then one light at a time, attenuation, range, a spot light, a directional light, two
// lights, scope, lightOn, and a highlight from a point light that is not at the eye.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Point3D;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.stage.Stage;
import java.util.function.Consumer;

public class LightLab extends Application {
    static Group root = new Group();
    static Scene scene;

    static String row(WritableImage image) {
        StringBuilder sb = new StringBuilder();
        for (int x = 20; x < 400; x += 40)
            sb.append(String.format(" %d:%06x", x, image.getPixelReader().getArgb(x, 150) & 0xffffff));
        sb.append(String.format(" | 200,60:%06x 200,240:%06x", image.getPixelReader().getArgb(200, 60) & 0xffffff, image.getPixelReader().getArgb(200, 240) & 0xffffff));
        return sb.toString();
    }

    static void show(String name, Color specular, Node... lights) {
        Box wall = new Box(400, 300, 10);
        wall.setTranslateX(200);
        wall.setTranslateY(150);
        wall.setTranslateZ(5); // its face at z 0
        PhongMaterial m = new PhongMaterial(Color.WHITE);
        if (specular != null) m.setSpecularColor(specular);
        wall.setMaterial(m);
        root.getChildren().setAll(wall);
        root.getChildren().addAll(lights);
        System.out.println(name + ":" + row(scene.snapshot(null)));
    }

    static <T> T with(T t, Consumer<T> c) { c.accept(t); return t; }

    @Override
    public void start(Stage stage) {
        scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        PointLight p = new PointLight();
        System.out.println("PointLight() color " + p.getColor() + " on " + p.isLightOn() + " range " + p.getMaxRange() + " attenuation " + p.getConstantAttenuation() + " "
            + p.getLinearAttenuation() + " " + p.getQuadraticAttenuation() + " bounds " + p.getBoundsInLocal());
        SpotLight s = new SpotLight();
        System.out.println("SpotLight() direction " + s.getDirection() + " inner " + s.getInnerAngle() + " outer " + s.getOuterAngle() + " falloff " + s.getFalloff());
        System.out.println("DirectionalLight() direction " + new DirectionalLight().getDirection() + " color " + new DirectionalLight().getColor());
        System.out.println("AmbientLight() color " + new AmbientLight().getColor());
        show("no light", null);
        show("no light, white highlight", Color.WHITE);
        show("ambient white", null, new AmbientLight());
        show("ambient 0.3 grey", null, new AmbientLight(Color.gray(0.3)));
        show("point at 200,150,-300", null, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-300); }));
        show("point at 0,150,-100", null, with(new PointLight(), l -> { l.setTranslateY(150); l.setTranslateZ(-100); }));
        show("point at 200,150,-300 red", null, with(new PointLight(Color.RED), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-300); }));
        show("point linear 0.01", null, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-100); l.setLinearAttenuation(0.01); }));
        show("point quadratic 0.0001", null, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-100); l.setQuadraticAttenuation(0.0001); }));
        show("point constant 2", null, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-100); l.setConstantAttenuation(2); }));
        show("point range 150", null, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-100); l.setMaxRange(150); }));
        show("point off", null, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-100); l.setLightOn(false); }));
        show("point behind the wall", null, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(100); }));
        show("directional default", null, new DirectionalLight());
        show("directional 1,0,1", null, with(new DirectionalLight(), l -> l.setDirection(new Point3D(1, 0, 1))));
        show("directional 0,0,-1", null, with(new DirectionalLight(), l -> l.setDirection(new Point3D(0, 0, -1))));
        show("spot default at 200,150,-200", null, with(new SpotLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-200); }));
        show("spot inner 10 outer 30 falloff 1", null, with(new SpotLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-200); l.setInnerAngle(10); l.setOuterAngle(30); }));
        show("spot inner 10 outer 30 falloff 2", null, with(new SpotLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-200); l.setInnerAngle(10); l.setOuterAngle(30); l.setFalloff(2); }));
        show("ambient 0.3 + point at 0,150,-100", null, new AmbientLight(Color.gray(0.3)), with(new PointLight(), l -> { l.setTranslateY(150); l.setTranslateZ(-100); }));
        show("two points", null, with(new PointLight(Color.gray(0.5)), l -> { l.setTranslateY(150); l.setTranslateZ(-100); }), with(new PointLight(Color.gray(0.5)), l -> { l.setTranslateX(400); l.setTranslateY(150); l.setTranslateZ(-100); }));
        show("point at 0,150,-100 white highlight", Color.WHITE, with(new PointLight(), l -> { l.setTranslateY(150); l.setTranslateZ(-100); }));
        show("point at 200,150,-300 white highlight", Color.WHITE, with(new PointLight(), l -> { l.setTranslateX(200); l.setTranslateY(150); l.setTranslateZ(-300); }));
        show("ambient with highlight", Color.WHITE, new AmbientLight());
        show("point scoped to nothing else", null, with(new PointLight(), l -> { l.setTranslateY(150); l.setTranslateZ(-100); l.getScope().add(new Group()); }));
        Platform.exit();
    }
}
