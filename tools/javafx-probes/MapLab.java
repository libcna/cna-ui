// SPDX-License-Identifier: MIT
// What the specular and self-illumination maps of PhongMaterial do in JavaFX 21 (run with PRISM=es2): a white or
// black wall lit from the eye, with maps of one colour, sampled along a row.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.paint.PhongMaterial;
import javafx.scene.shape.Box;
import javafx.stage.Stage;

public class MapLab extends Application {
    static WritableImage plain(Color c) {
        WritableImage image = new WritableImage(8, 8);
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) image.getPixelWriter().setColor(x, y, c);
        return image;
    }

    @Override
    public void start(Stage stage) {
        Box wall = new Box(400, 300, 10);
        wall.setTranslateX(200);
        wall.setTranslateY(150);
        wall.setTranslateZ(5);
        Group root = new Group(wall);
        Scene scene = new Scene(root, 400, 300, true);
        scene.setFill(Color.BLACK);
        scene.setCamera(new PerspectiveCamera());
        stage.setScene(scene);
        stage.show();
        Object[][] cases = {
            {"black, self-illumination 25% grey", Color.BLACK, null, null, plain(Color.gray(0.25))},
            {"white 50% grey, self-illumination 25% red", Color.gray(0.5), null, null, plain(Color.rgb(64, 0, 0))},
            {"black, specular map red, no specular colour", Color.BLACK, null, plain(Color.RED), null},
            {"black, specular map red, specular white", Color.BLACK, Color.WHITE, plain(Color.RED), null},
            {"black, specular map 50% grey, specular blue", Color.BLACK, Color.BLUE, plain(Color.gray(0.5)), null},
            {"black, specular map white with alpha 0.5, specular white", Color.BLACK, Color.WHITE, plain(Color.color(1, 1, 1, 0.5)), null},
        };
        for (Object[] c : cases) {
            PhongMaterial m = new PhongMaterial((Color) c[1]);
            m.setSpecularColor((Color) c[2]);
            m.setSpecularMap((WritableImage) c[3]);
            m.setSelfIlluminationMap((WritableImage) c[4]);
            m.setSpecularPower(4);
            wall.setMaterial(m);
            WritableImage image = scene.snapshot(null);
            StringBuilder sb = new StringBuilder(c[0] + ":");
            for (int x = 20; x < 400; x += 60) sb.append(String.format(" %d:%06x", x, image.getPixelReader().getArgb(x, 150) & 0xffffff));
            System.out.println(sb);
        }
        Platform.exit();
    }
}
