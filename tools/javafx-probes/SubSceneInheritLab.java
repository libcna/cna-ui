// SPDX-License-Identifier: MIT
// JavaFX 21: what crosses the border of a SubScene in CSS: an inherited font size, a descendant selector that names a parent
// outside, a looked-up color defined outside, and inherit.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.SubScene;
import javafx.scene.control.Label;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

public class SubSceneInheritLab extends Application {
    static String data(String css) { return "data:text/css," + java.net.URLEncoder.encode(css, java.nio.charset.StandardCharsets.UTF_8).replace("+", "%20"); }
    static String color(javafx.scene.paint.Paint p) {
        Color c = (Color) p;
        return String.format("#%02x%02x%02x", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255));
    }

    @Override
    public void start(Stage stage) {
        Label plain = new Label("plain"), desc = new Label("desc"), looked = new Label("looked"), inherits = new Label("inherits");
        desc.getStyleClass().add("desc");
        looked.getStyleClass().add("looked");
        inherits.getStyleClass().add("inherits");
        VBox content = new VBox(plain, desc, looked, inherits);
        SubScene sub = new SubScene(content, 200, 150);
        sub.getStyleClass().add("sub");
        Label beside = new Label("beside");
        beside.getStyleClass().addAll("desc", "looked", "inherits");
        VBox outer = new VBox(beside, sub);
        outer.getStyleClass().add("outer");
        outer.setStyle("-fx-font-size: 22px; -my-color: #123456; -fx-opacity: 0.5;");
        Scene scene = new Scene(new VBox(outer), 300, 300);
        scene.getStylesheets().add(data(".outer .desc { -fx-text-fill: #0a0b0c; } .sub .desc { -fx-underline: true; } .looked { -fx-text-fill: -my-color; } .inherits { -fx-opacity: inherit; }"));
        stage.setScene(scene);
        stage.show();
        Platform.runLater(() -> {
            outer.applyCss();
            for (Label l : new Label[]{beside, plain, desc, looked, inherits})
                System.out.println(String.format("%-8s size %.1f fill %s underline %b opacity %.2f", l.getText(), l.getFont().getSize(), color(l.getTextFill()), l.isUnderline(), l.getOpacity()));
            Platform.exit();
        });
    }
}
