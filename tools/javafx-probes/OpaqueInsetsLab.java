// SPDX-License-Identifier: MIT
// What -fx-opaque-insets gives Region.getOpaqueInsets() in JavaFX 21: one size, four sizes, em units, and none.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class OpaqueInsetsLab extends Application {
    @Override
    public void start(Stage stage) {
        String[] styles = {"", "-fx-opaque-insets: 2;", "-fx-opaque-insets: 1 2 3 4;", "-fx-opaque-insets: 1em;"};
        VBox root = new VBox();
        for (String style : styles) {
            Region r = new Region();
            r.setStyle(style);
            root.getChildren().add(r);
        }
        root.setStyle("-fx-font-size: 13px;");
        stage.setScene(new Scene(root, 100, 100));
        stage.show();
        Platform.runLater(() -> {
            for (int i = 0; i < styles.length; i++)
                System.out.println("'" + styles[i] + "' -> " + ((Region) root.getChildren().get(i)).getOpaqueInsets());
            Platform.exit();
        });
    }
}
