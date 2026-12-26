// SPDX-License-Identifier: MIT
// BackgroundRepeat.ROUND in JavaFX 21: how many tiles of a given width fit a region of 130 by 20. The image is 20 by 20, left half
// red, right half blue, drawn at the width asked; the count of red runs in the row y = 10 is the count of tiles.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

public class RoundRepeatLab extends Application {
    @Override
    public void start(Stage stage) {
        WritableImage image = new WritableImage(20, 20);
        for (int y = 0; y < 20; y++)
            for (int x = 0; x < 20; x++)
                image.getPixelWriter().setColor(x, y, x < 10 ? Color.RED : Color.BLUE);
        double[] widths = {17, 19, 20, 21, 25, 26, 27, 30, 35, 40, 50, 60, 70, 100, 140, 300};
        VBox root = new VBox();
        Region[] regions = new Region[widths.length];
        for (int i = 0; i < widths.length; i++) {
            regions[i] = new Region();
            regions[i].setMinSize(130, 20);
            regions[i].setMaxSize(130, 20);
            regions[i].setBackground(new Background(new BackgroundImage(image, BackgroundRepeat.ROUND, BackgroundRepeat.NO_REPEAT, BackgroundPosition.DEFAULT,
                    new BackgroundSize(widths[i], 20, false, false, false, false))));
            root.getChildren().add(regions[i]);
        }
        stage.setScene(new Scene(root, 140, widths.length * 20));
        stage.show();
        Platform.runLater(() -> {
            for (int i = 0; i < widths.length; i++) {
                PixelReader reader = regions[i].snapshot(null, null).getPixelReader();
                int runs = 0;
                boolean red = false;
                for (int x = 0; x < 130; x++) {
                    Color c = reader.getColor(x, 10);
                    boolean r = c.getRed() > 0.6 && c.getBlue() < 0.4;
                    if (r && !red) runs++;
                    red = r;
                }
                System.out.printf("width %.0f: 130/w = %.3f, tiles %d, at x 5 %s%n", widths[i], 130 / widths[i], runs, reader.getColor(5, 10));
            }
            Platform.exit();
        });
    }
}
