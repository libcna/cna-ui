// SPDX-License-Identifier: MIT
// How a specular map changes the highlight in JavaFX 21 (run with PRISM=es2): a black wall lit from the eye, a white
// specular colour, a map of white with several alphas, several specular powers; the effective power fitted from the
// highlight along a row against (R.V)^power, and its strength at the middle.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.Box;
import javafx.stage.Stage;

public class SpecularMapLab extends Application {
    @Override
    public void start(Stage stage) {
        Box wall = new Box(400, 300, 10);
        wall.setTranslateX(200);
        wall.setTranslateY(150);
        wall.setTranslateZ(5);
        Scene scene = new Scene(new Group(wall), 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        double d = 150 / Math.tan(Math.toRadians(15));
        for (double alpha : new double[] {-1, 1, 0.75, 0.5, 0.25, 0.1})
            for (double power : new double[] {1, 4, 32}) {
                PhongMaterial m = new PhongMaterial(Color.BLACK);
                m.setSpecularColor(Color.WHITE);
                m.setSpecularPower(power);
                if (alpha >= 0) {
                    WritableImage map = new WritableImage(8, 8);
                    for (int y = 0; y < 8; y++)
                        for (int x = 0; x < 8; x++) map.getPixelWriter().setColor(x, y, Color.color(1, 1, 1, alpha));
                    m.setSpecularMap(map);
                }
                wall.setMaterial(m);
                WritableImage image = scene.snapshot(null);
                double middle = (image.getPixelReader().getArgb(200, 150) & 255) / 255.0;
                StringBuilder sb = new StringBuilder(String.format("map alpha %s power %s: middle %.3f fitted power", alpha < 0 ? "none" : alpha, power, middle));
                for (int x : new int[] {20, 80, 140}) {
                    double v = (image.getPixelReader().getArgb(x, 150) & 255) / 255.0;
                    double dx = 200 - x, nl = d / Math.hypot(dx, d), rv = 2 * nl * nl - 1;
                    sb.append(String.format(" %d:%.2f", x, middle > 0 && v > 0 ? Math.log(v / middle) / Math.log(rv) : Double.NaN));
                }
                System.out.println(sb);
            }
        Platform.exit();
    }
}
