// SPDX-License-Identifier: MIT
// Where JavaFX 21 puts the text node of a labelled control: its origin, layoutX/Y, layout bounds and bounds in the parent, for
// labels of a font of 13 and 20, tall and aligned at the top, middle, bottom and baseline, wrapped over two lines, with a
// graphic above; and the bounds of a plain Text of the same font with each origin.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.geometry.Pos;
import javafx.geometry.VPos;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.ContentDisplay;
import javafx.scene.control.Label;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Rectangle;
import javafx.scene.text.Font;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class TextOriginLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static void show(String name, Label l) {
        Text t = (Text) l.lookup(".text");
        System.out.println(String.format("%s: label %.0fx%.0f text origin %s at %.2f,%.2f layout %s parent %s baselineOffset %.2f", name, l.getWidth(), l.getHeight(), t.getTextOrigin(),
                t.getLayoutX(), t.getLayoutY(), b(t.getLayoutBounds()), b(t.getBoundsInParent()), t.getBaselineOffset()));
    }

    @Override
    public void start(Stage stage) {
        Label plain = new Label("Options"), big = new Label("Options");
        big.setStyle("-fx-font-size: 20px;");
        Label top = new Label("Top"), middle = new Label("Middle"), bottom = new Label("Bottom"), baseline = new Label("Base");
        Label[] tall = {top, middle, bottom, baseline};
        Pos[] pos = {Pos.TOP_LEFT, Pos.CENTER_LEFT, Pos.BOTTOM_LEFT, Pos.BASELINE_LEFT};
        for (int i = 0; i < 4; i++) {
            tall[i].setMinHeight(40);
            tall[i].setPrefHeight(40);
            tall[i].setAlignment(pos[i]);
        }
        Label wrapped = new Label("A text that wraps over two lines");
        wrapped.setWrapText(true);
        wrapped.setMaxWidth(120);
        Label graphic = new Label("Below", new Rectangle(10, 10));
        graphic.setContentDisplay(ContentDisplay.TOP);
        Text[] texts = new Text[3];
        VPos[] origins = {VPos.BASELINE, VPos.TOP, VPos.CENTER};
        for (int i = 0; i < 3; i++) {
            texts[i] = new Text("Options");
            texts[i].setFont(Font.font("DejaVu Sans", 13));
            texts[i].setTextOrigin(origins[i]);
        }
        VBox root = new VBox(plain, big, top, middle, bottom, baseline, wrapped, graphic, texts[0], texts[1], texts[2]);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 300, 500));
        stage.show();
        Platform.runLater(() -> {
            show("plain 13", plain);
            show("plain 20", big);
            show("tall top", top);
            show("tall center", middle);
            show("tall bottom", bottom);
            show("tall baseline", baseline);
            show("wrapped", wrapped);
            show("graphic top", graphic);
            for (Text t : texts)
                System.out.println(String.format("Text origin %s layout %s baselineOffset %.2f", t.getTextOrigin(), b(t.getLayoutBounds()), t.getBaselineOffset()));
            Platform.exit();
        });
    }
}
