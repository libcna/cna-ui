// SPDX-License-Identifier: MIT
// Blend of an ImageInput (stripes of DARKSLATEBLUE and LIGHTSTEELBLUE, 10 pixels wide) below a ColorInput rgb(230,120,40,0.8)
// above, on a rectangle of 60 by 60, in JavaFX 21: the color of a light and a dark stripe in each mode, on white.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.effect.Blend;
import javafx.scene.effect.BlendMode;
import javafx.scene.effect.ColorInput;
import javafx.scene.effect.ImageInput;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.layout.Pane;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class BlendInputsLab extends Application {
    @Override
    public void start(Stage stage) {
        WritableImage stripes = new WritableImage(60, 60);
        for (int y = 0; y < 60; y++)
            for (int x = 0; x < 60; x++)
                stripes.getPixelWriter().setColor(x, y, (x / 10) % 2 == 1 ? Color.DARKSLATEBLUE : Color.LIGHTSTEELBLUE);
        BlendMode[] modes = {BlendMode.MULTIPLY, BlendMode.SCREEN, BlendMode.OVERLAY, BlendMode.DIFFERENCE, BlendMode.ADD, BlendMode.LIGHTEN};
        Pane pane = new Pane();
        pane.setStyle("-fx-background-color: white;");
        for (int i = 0; i < modes.length; i++) {
            Rectangle r = new Rectangle(60, 60);
            r.setEffect(new Blend(modes[i], new ImageInput(stripes), new ColorInput(0, 0, 60, 60, Color.rgb(230, 120, 40, 0.8))));
            r.setLayoutX(i * 70);
            pane.getChildren().add(r);
        }
        stage.setScene(new Scene(pane, 420, 60));
        stage.show();
        Platform.runLater(() -> {
            PixelReader reader = pane.snapshot(null, null).getPixelReader();
            for (int i = 0; i < modes.length; i++)
                System.out.println(modes[i] + " light " + reader.getColor(i * 70 + 5, 30) + " dark " + reader.getColor(i * 70 + 15, 30));
            Platform.exit();
        });
    }
}
