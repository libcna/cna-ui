// SPDX-License-Identifier: MIT
// Whether JavaFX 21 CSS takes a color written as Color.toString() gives it (0xrrggbbaa), and the padding and insets of the
// content of a TitledPane, also when the pane is higher than its content.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Insets;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.control.TitledPane;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

public class CssHexTitledLab extends Application {
    @Override
    public void start(Stage stage) {
        StackPane hex = new StackPane(), hash = new StackPane();
        hex.setPrefSize(50, 20);
        hash.setPrefSize(50, 20);
        hex.setStyle("-fx-background-color: " + Color.LAVENDER.toString() + ";");
        hash.setStyle("-fx-background-color: #e6e6fa;");
        Label inside = new Label("collapsible false");
        TitledPane pane = new TitledPane("Title", inside);
        Label tall = new Label("in a tall pane");
        TitledPane high = new TitledPane("High", tall);
        high.setPrefHeight(150);
        VBox root = new VBox(hex, hash, pane, high);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 300, 300));
        stage.show();
        Platform.runLater(() -> {
            System.out.println("Color.LAVENDER.toString() = " + Color.LAVENDER);
            System.out.println("0x style background: " + (hex.getBackground() == null ? "none" : hex.getBackground().getFills().get(0).getFill()));
            System.out.println("# style background: " + (hash.getBackground() == null ? "none" : hash.getBackground().getFills().get(0).getFill()));
            Region content = (Region) pane.lookup(".content");
            System.out.println("content padding " + content.getPadding() + " insets " + content.getInsets() + " label at " + inside.getLayoutX() + "," + inside.getLayoutY()
                    + " in parent " + inside.getParent().getClass().getSimpleName() + " " + inside.getParent().getStyleClass());
            Region highContent = (Region) high.lookup(".content");
            System.out.println("tall pane: content " + highContent.getWidth() + "x" + highContent.getHeight() + " label at " + tall.getLayoutX() + "," + tall.getLayoutY() + " size "
                    + tall.getWidth() + "x" + tall.getHeight() + " alignment of the content " + ((StackPane) highContent).getAlignment());
            Platform.exit();
        });
    }
}
