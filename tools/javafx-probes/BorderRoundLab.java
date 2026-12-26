// SPDX-License-Identifier: MIT
// BorderRepeat.ROUND and SPACE in JavaFX 21: a border image of 30 by 30 sliced at 10 on each side, its top middle slice left half red and
// right half blue, as the border (widths 10) of regions of several widths; the count of red runs along the top edge (y = 5, between
// the corners) is the count of tiles, and the first red column where they start.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.geometry.Insets;
import javafx.stage.Stage;

public class BorderRoundLab extends Application {
    @Override
    public void start(Stage stage) {
        WritableImage image = new WritableImage(30, 30);
        for (int y = 0; y < 30; y++)
            for (int x = 0; x < 30; x++)
                image.getPixelWriter().setColor(x, y, x >= 10 && x < 20 && y < 10 ? (x < 15 ? Color.RED : Color.BLUE) : Color.GRAY);
        double[] widths = {45, 50, 125, 127, 128, 130};
        BorderRepeat[] repeats = {BorderRepeat.ROUND, BorderRepeat.SPACE, BorderRepeat.REPEAT};
        VBox root = new VBox();
        Region[][] regions = new Region[repeats.length][widths.length];
        for (int r = 0; r < repeats.length; r++)
            for (int i = 0; i < widths.length; i++) {
                Region region = new Region();
                region.setMinSize(widths[i], 30);
                region.setMaxSize(widths[i], 30);
                region.setBorder(new Border(new BorderImage(image, new BorderWidths(10), Insets.EMPTY, new BorderWidths(10), false, repeats[r], repeats[r])));
                regions[r][i] = region;
                root.getChildren().add(region);
            }
        stage.setScene(new Scene(root, 140, repeats.length * widths.length * 30));
        stage.show();
        Platform.runLater(() -> {
            for (int r = 0; r < repeats.length; r++)
                for (int i = 0; i < widths.length; i++) {
                    PixelReader reader = regions[r][i].snapshot(null, null).getPixelReader();
                    int runs = 0, first = -1;
                    boolean red = false;
                    StringBuilder row = new StringBuilder();
                    for (int x = 10; x < widths[i] - 10; x++) {
                        Color c = reader.getColor(x, 5);
                        boolean isRed = c.getRed() > 0.6 && c.getBlue() < 0.4 && c.getGreen() < 0.4;
                        boolean isBlue = c.getBlue() > 0.6 && c.getRed() < 0.4;
                        row.append(isRed ? 'R' : isBlue ? 'B' : c.getOpacity() < 0.1 || c.getRed() > 0.9 && c.getGreen() > 0.9 ? '.' : '?');
                        if (isRed && !red) {
                            runs++;
                            if (first < 0) first = x;
                        }
                        red = isRed;
                    }
                    System.out.printf("%s width %.0f (edge %.0f, %.2f slices): tiles %d, first at %d  %s%n", repeats[r], widths[i], widths[i] - 20, (widths[i] - 20) / 10, runs, first, row);
                }
            Platform.exit();
        });
    }
}
