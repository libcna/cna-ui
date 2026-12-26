// SPDX-License-Identifier: MIT
// Which data URIs JavaFX 21 takes as style sheets: plain, percent-encoded, base64, with a charset.

import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.util.Base64;

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class DataUriLab extends Application {
    @Override
    public void start(Stage stage) {
        String css = ".r { -fx-background-color: #ff0000; }";
        String[] uris = {"data:text/css," + css, "data:text/css," + URLEncoder.encode(css, StandardCharsets.UTF_8).replace("+", "%20"),
                "data:text/css;base64," + Base64.getEncoder().encodeToString(css.getBytes(StandardCharsets.UTF_8)),
                "data:text/css;charset=utf-8," + css, "data:text/css;charset=utf-8;base64," + Base64.getEncoder().encodeToString(css.getBytes(StandardCharsets.UTF_8)),
                "data:,"+ css, "data:text/plain," + css};
        VBox root = new VBox();
        Region[] regions = new Region[uris.length];
        for (int i = 0; i < uris.length; i++) {
            regions[i] = new Region();
            regions[i].getStyleClass().add("r");
            regions[i].getStylesheets().add(uris[i]);
            root.getChildren().add(regions[i]);
        }
        stage.setScene(new Scene(root, 100, 100));
        stage.show();
        Platform.runLater(() -> {
            for (int i = 0; i < uris.length; i++)
                System.out.println(uris[i].substring(0, Math.min(uris[i].length(), 40)) + " -> " + (regions[i].getBackground() == null ? "no background" : regions[i].getBackground().getFills().get(0).getFill()));
            Platform.exit();
        });
    }
}
