// SPDX-License-Identifier: MIT
// The colours JavaFX 21 gives 3D shapes without lights and materials (run with PRISM=es2): boxes and a sphere seen
// through a perspective camera, sampled at their middles and at a slanted face.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.*;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class DefaultLightLab extends Application {
    static String at(WritableImage image, int x, int y) {
        return String.format("(%d,%d)=%06x", x, y, image.getPixelReader().getArgb(x, y) & 0xffffff);
    }

    @Override
    public void start(Stage stage) {
        Group root = new Group();
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.WHITE);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        String[] names = {"no material", "red", "red specular white power 32", "red specular white power 4", "diffuse 50% grey", "diffuse null"};
        PhongMaterial[] materials = {null, new PhongMaterial(Color.RED), new PhongMaterial(Color.RED), new PhongMaterial(Color.RED), new PhongMaterial(Color.gray(0.5)),
            new PhongMaterial(null)};
        materials[2].setSpecularColor(Color.WHITE);
        materials[3].setSpecularColor(Color.WHITE);
        materials[3].setSpecularPower(4);
        System.out.println("PhongMaterial() " + new PhongMaterial().getDiffuseColor() + " specular " + new PhongMaterial().getSpecularColor() + " power " + new PhongMaterial().getSpecularPower());
        for (int i = 0; i < names.length; i++) {
            Box front = new Box(100, 100, 100);
            front.setTranslateX(100);
            front.setTranslateY(150);
            Box turned = new Box(100, 100, 100);
            turned.setTranslateX(300);
            turned.setTranslateY(150);
            turned.setRotationAxis(Rotate.Y_AXIS);
            turned.setRotate(30);
            Sphere ball = new Sphere(40);
            ball.setTranslateX(200);
            ball.setTranslateY(250);
            for (Shape3D s : new Shape3D[] {front, turned, ball}) s.setMaterial(materials[i]);
            root.getChildren().setAll(front, turned, ball);
            WritableImage image = scene.snapshot(null);
            System.out.println(names[i] + ": front " + at(image, 100, 150) + " " + at(image, 70, 120) + " " + at(image, 130, 180) + " turned " + at(image, 290, 150) + " " + at(image, 330, 150)
                + " sphere " + at(image, 200, 250) + " " + at(image, 185, 235) + " " + at(image, 228, 250) + " " + at(image, 200, 282));
        }
        Platform.exit();
    }
}
