// SPDX-License-Identifier: MIT
// The margin that JavaFX 21 wants beside a text cut to its ellipsis, found by labels of fractional widths (not snapped to
// pixels): for "CLOSED_HAND" and "Hello, wide world" at DejaVu Sans 13 and 20, the narrowest width at which each cut shows.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.layout.VBox;
import javafx.scene.text.Font;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class EllipsisWidth2Lab extends Application {
    @Override
    public void start(Stage stage) {
        VBox root = new VBox();
        String[] texts = {"CLOSED_HAND", "Hello, wide world"};
        double[] sizes = {13, 20};
        java.util.List<Label> labels = new java.util.ArrayList<>();
        for (String text : texts)
            for (double size : sizes)
                for (int w = 400; w <= 1600; w++) {
                    Label l = new Label(text);
                    l.setSnapToPixel(false);
                    l.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
                    l.setMinWidth(w / 10.0);
                    l.setPrefWidth(w / 10.0);
                    l.setMaxWidth(w / 10.0);
                    labels.add(l);
                }
        root.getChildren().addAll(labels);
        root.setSnapToPixel(false);
        stage.setScene(new Scene(root, 300, 900));
        stage.show();
        Platform.runLater(() -> {
            String last = "";
            for (Label l : labels) {
                String shown = ((Text) l.lookup(".text")).getText();
                String key = l.getText() + " " + l.getFont().getSize() + " " + shown;
                if (!key.equals(last)) {
                    Text t = new Text(shown);
                    t.setFont(l.getFont());
                    System.out.printf("%s @%.0f shows '%s' (%.4f) from width %.1f%n", l.getText(), l.getFont().getSize(), shown, t.getLayoutBounds().getWidth(), l.getWidth());
                    last = key;
                }
            }
            Platform.exit();
        });
    }
}
