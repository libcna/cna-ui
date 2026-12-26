// SPDX-License-Identifier: MIT
// Background images in JavaFX 21: an image of 20 by 20 (left half red, right half blue, its lowest row green) on a region of 130 by 70
// in each repeat, size and position; one row (y = 5) and one column (x = 5) of the result, R/B/G for the image, '.' for the white
// background.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Scene;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

public class BackgroundImageLab extends Application {
    static String code(Color c) {
        if (c.getRed() > 0.6 && c.getGreen() < 0.4 && c.getBlue() < 0.4) return "R";
        if (c.getBlue() > 0.6 && c.getRed() < 0.4 && c.getGreen() < 0.4) return "B";
        if (c.getGreen() > 0.4 && c.getRed() < 0.4 && c.getBlue() < 0.4) return "G";
        if (c.getRed() > 0.9 && c.getGreen() > 0.9 && c.getBlue() > 0.9) return ".";
        return "?";
    }

    @Override
    public void start(Stage stage) {
        WritableImage image = new WritableImage(20, 20);
        for (int y = 0; y < 20; y++)
            for (int x = 0; x < 20; x++)
                image.getPixelWriter().setColor(x, y, y == 19 ? Color.LIME : x < 10 ? Color.RED : Color.BLUE);
        Object[][] cases = {
                {"REPEAT", new BackgroundImage(image, BackgroundRepeat.REPEAT, BackgroundRepeat.REPEAT, BackgroundPosition.DEFAULT, BackgroundSize.DEFAULT)},
                {"NO_REPEAT", new BackgroundImage(image, BackgroundRepeat.NO_REPEAT, BackgroundRepeat.NO_REPEAT, BackgroundPosition.DEFAULT, BackgroundSize.DEFAULT)},
                {"SPACE", new BackgroundImage(image, BackgroundRepeat.SPACE, BackgroundRepeat.SPACE, BackgroundPosition.DEFAULT, BackgroundSize.DEFAULT)},
                {"ROUND", new BackgroundImage(image, BackgroundRepeat.ROUND, BackgroundRepeat.ROUND, BackgroundPosition.DEFAULT, BackgroundSize.DEFAULT)},
                {"REPEAT CENTER", new BackgroundImage(image, BackgroundRepeat.REPEAT, BackgroundRepeat.REPEAT, BackgroundPosition.CENTER, BackgroundSize.DEFAULT)},
                {"NO_REPEAT right 10 bottom 5", new BackgroundImage(image, BackgroundRepeat.NO_REPEAT, BackgroundRepeat.NO_REPEAT, new BackgroundPosition(Side.RIGHT, 10, false, Side.BOTTOM, 5, false), BackgroundSize.DEFAULT)},
                {"NO_REPEAT cover", new BackgroundImage(image, BackgroundRepeat.NO_REPEAT, BackgroundRepeat.NO_REPEAT, BackgroundPosition.DEFAULT, new BackgroundSize(BackgroundSize.AUTO, BackgroundSize.AUTO, true, true, false, true))},
                {"NO_REPEAT contain", new BackgroundImage(image, BackgroundRepeat.NO_REPEAT, BackgroundRepeat.NO_REPEAT, BackgroundPosition.DEFAULT, new BackgroundSize(BackgroundSize.AUTO, BackgroundSize.AUTO, true, true, true, false))},
                {"REPEAT 30x10", new BackgroundImage(image, BackgroundRepeat.REPEAT, BackgroundRepeat.REPEAT, BackgroundPosition.DEFAULT, new BackgroundSize(30, 10, false, false, false, false))},
                {"REPEAT 50% auto", new BackgroundImage(image, BackgroundRepeat.REPEAT, BackgroundRepeat.REPEAT, BackgroundPosition.DEFAULT, new BackgroundSize(0.5, BackgroundSize.AUTO, true, true, false, false))},
                {"SPACE x, ROUND y", new BackgroundImage(image, BackgroundRepeat.SPACE, BackgroundRepeat.ROUND, BackgroundPosition.DEFAULT, BackgroundSize.DEFAULT)},
        };
        VBox root = new VBox(4);
        Region[] regions = new Region[cases.length];
        for (int i = 0; i < cases.length; i++) {
            regions[i] = new Region();
            regions[i].setMinSize(130, 70);
            regions[i].setMaxSize(130, 70);
            regions[i].setBackground(new Background(new BackgroundFill[] {new BackgroundFill(Color.WHITE, null, null)}, new BackgroundImage[] {(BackgroundImage) cases[i][1]}));
            root.getChildren().add(regions[i]);
        }
        stage.setScene(new Scene(root, 140, cases.length * 74));
        stage.show();
        Platform.runLater(() -> {
            for (int i = 0; i < cases.length; i++) {
                PixelReader reader = regions[i].snapshot(null, null).getPixelReader();
                StringBuilder row = new StringBuilder(), column = new StringBuilder();
                for (int x = 0; x < 130; x++) row.append(code(reader.getColor(x, 5)));
                for (int y = 0; y < 70; y++) column.append(code(reader.getColor(5, y)));
                System.out.println(cases[i][0]);
                System.out.println("  row    " + row);
                System.out.println("  column " + column);
            }
            Platform.exit();
        });
    }
}
