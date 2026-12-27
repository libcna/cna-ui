// SPDX-License-Identifier: MIT
// JavaFX 21: the user agent style sheet of a SubScene: does it replace the default look for the nodes inside, or add to it; do
// the scene's own sheets and its user agent sheet reach inside; what a sheet on the sub scene's root does.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Insets;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.SubScene;
import javafx.scene.control.Button;
import javafx.scene.control.Label;
import javafx.scene.layout.Background;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.scene.paint.Paint;
import javafx.stage.Stage;

public class SubSceneStyleLab extends Application {
    static String color(Paint p) {
        if (!(p instanceof Color c)) return String.valueOf(p).length() > 20 ? "gradient" : String.valueOf(p);
        return String.format("#%02x%02x%02x", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255));
    }
    static String describe(Region r, Label text) {
        Background b = r.getBackground();
        Insets p = r.getPadding();
        return String.format("fills %d first %s padding %.2f,%.2f text %s size %.1f", b == null ? 0 : b.getFills().size(), b == null || b.getFills().isEmpty() ? "none" : color(b.getFills().get(0).getFill()),
                p.getTop(), p.getLeft(), color(text.getTextFill()), text.getFont().getSize());
    }
    static String data(String css) { return "data:text/css," + java.net.URLEncoder.encode(css, java.nio.charset.StandardCharsets.UTF_8).replace("+", "%20"); }

    @Override
    public void start(Stage stage) {
        Button outside = new Button("outside"), inside = new Button("inside");
        Label outsideLabel = new Label("outside"), insideLabel = new Label("inside");
        VBox content = new VBox(inside, insideLabel);
        SubScene sub = new SubScene(content, 200, 100);
        VBox root = new VBox(outside, outsideLabel, sub);
        Scene scene = new Scene(root, 300, 300);
        stage.setScene(scene);
        stage.show();
        String ua = data(".button { -fx-background-color: #112233; } .label { -fx-text-fill: #445566; }");
        Runnable say = () -> {
            root.applyCss();
            System.out.println("  outside button " + describe(outside, outsideLabel));
            System.out.println("  inside button  " + describe(inside, insideLabel));
        };
        Platform.runLater(() -> {
            System.out.println("nothing set");
            say.run();
            sub.setUserAgentStylesheet(ua);
            System.out.println("sub scene user agent sheet");
            say.run();
            scene.getStylesheets().add(data(".button { -fx-padding: 9; } .label { -fx-font-size: 20; }"));
            System.out.println("and a sheet of the scene");
            say.run();
            content.getStylesheets().add(data(".label { -fx-text-fill: #778899; }"));
            System.out.println("and a sheet on the sub scene's root");
            say.run();
            sub.setUserAgentStylesheet(null);
            System.out.println("sub scene sheet taken away");
            say.run();
            scene.setUserAgentStylesheet(data(".button { -fx-background-color: #aabbcc; }"));
            System.out.println("scene user agent sheet");
            say.run();
            sub.setUserAgentStylesheet(ua);
            System.out.println("both user agent sheets");
            say.run();
            Platform.exit();
        });
    }
}
