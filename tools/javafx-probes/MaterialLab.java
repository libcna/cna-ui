// SPDX-License-Identifier: MIT
// What PhongMaterial of JavaFX 21 prints and accepts.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.stage.Stage;

public class MaterialLab extends Application {
    @Override
    public void start(Stage stage) {
        PhongMaterial m = new PhongMaterial();
        System.out.println("PhongMaterial(): " + m);
        System.out.println("PhongMaterial(RED): " + new PhongMaterial(Color.RED));
        m.setSpecularColor(Color.WHITE);
        m.setSpecularPower(-5);
        m.setDiffuseMap(new WritableImage(2, 2));
        System.out.println("with specular WHITE, power -5 and a map: " + m + " power " + m.getSpecularPower());
        m.setDiffuseColor(null);
        System.out.println("diffuse null: " + m.getDiffuseColor());
        PhongMaterial five = new PhongMaterial(Color.BLUE, null, null, null, null);
        System.out.println("five arguments: " + five);
        Platform.exit();
    }
}
