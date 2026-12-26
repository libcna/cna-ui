// SPDX-License-Identifier: MIT
// The title of a TitledPane in JavaFX 21: its children, their places and sizes, the padding of the title and of the arrow
// button, the text that it shows and its fill, with the default alignment, a centred one, a graphic, a narrow pane that
// cuts the text, and a pane that cannot collapse. DejaVu Sans 13.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.geometry.Pos;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.control.TitledPane;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Rectangle;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class TitledTitleLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static void show(String name, TitledPane pane) {
        Region title = (Region) pane.lookup(".title");
        StringBuilder s = new StringBuilder(name + ": pane " + b(pane.getLayoutBounds()) + " title " + title.getClass().getSimpleName() + " " + b(title.getBoundsInParent())
                + " padding " + title.getPadding() + " pref " + title.prefWidth(-1) + "x" + title.prefHeight(-1));
        for (Node child : title.getChildrenUnmodifiable()) {
            s.append("\n    ").append(child.getClass().getSimpleName()).append(" ").append(child.getStyleClass()).append(" ").append(b(child.getBoundsInParent()))
                    .append(" layout ").append(child.getLayoutX()).append(",").append(child.getLayoutY());
            if (child instanceof Text t)
                s.append(" text '").append(t.getText()).append("' fill ").append(t.getFill()).append(" font ").append(t.getFont().getSize());
            if (child instanceof Region r) {
                s.append(" padding ").append(r.getPadding()).append(" pref ").append(r.prefWidth(-1)).append("x").append(r.prefHeight(-1));
                for (Node inner : r.getChildrenUnmodifiable())
                    if (inner instanceof Region a)
                        s.append("\n        ").append(a.getStyleClass()).append(" ").append(b(a.getBoundsInParent())).append(" layout ").append(b(a.getLayoutBounds()))
                                .append(" at ").append(a.getLayoutX()).append(",").append(a.getLayoutY()).append(" padding ").append(a.getPadding())
                                .append(" rotate ").append(a.getRotate()).append(" pref ").append(a.prefWidth(-1)).append("x").append(a.prefHeight(-1));
            }
        }
        System.out.println(s);
    }

    @Override
    public void start(Stage stage) {
        TitledPane plain = new TitledPane("Options", new Label("content"));
        TitledPane centred = new TitledPane("Centred", new Label("content"));
        centred.setAlignment(Pos.CENTER);
        TitledPane graphic = new TitledPane("Graphic", new Label("content"));
        graphic.setGraphic(new Rectangle(10, 10));
        TitledPane narrow = new TitledPane("A rather long title", new Label("c"));
        narrow.setMaxWidth(90);
        TitledPane fixed = new TitledPane("Fixed", new Label("content"));
        fixed.setCollapsible(false);
        TitledPane red = new TitledPane("Red", new Label("content"));
        TitledPane closed = new TitledPane("Closed", new Label("content"));
        closed.setExpanded(false);
        closed.setAnimated(false);
        red.setStyle("-fx-text-fill: red;");
        VBox root = new VBox(plain, centred, graphic, narrow, fixed, red, closed);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 300, 600));
        stage.show();
        Platform.runLater(() -> {
            show("plain", plain);
            show("centred", centred);
            show("graphic", graphic);
            show("narrow", narrow);
            show("fixed", fixed);
            show("red", red);
            show("closed", closed);
            Platform.exit();
        });
    }
}
