// SPDX-License-Identifier: MIT
// The text that each OverrunStyle of JavaFX 21 leaves of a sentence in labels of several widths, with DejaVu Sans of 13 pixels.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.control.OverrunStyle;
import javafx.scene.layout.VBox;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class OverrunLab extends Application {
    @Override
    public void start(Stage stage) {
        String sentence = "The quick brown fox jumps over the lazy dog";
        VBox root = new VBox();
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        double[] widths = {190, 120, 80};
        Label[][] labels = new Label[OverrunStyle.values().length][widths.length];
        for (OverrunStyle style : OverrunStyle.values())
            for (int w = 0; w < widths.length; w++) {
                Label label = new Label(sentence);
                label.setTextOverrun(style);
                label.setPrefWidth(widths[w]);
                label.setMinWidth(widths[w]);
                label.setMaxWidth(widths[w]);
                labels[style.ordinal()][w] = label;
                root.getChildren().add(label);
            }
        stage.setScene(new Scene(root, 400, 900));
        stage.show();
        Platform.runLater(() -> {
            for (OverrunStyle style : OverrunStyle.values())
                for (int w = 0; w < widths.length; w++)
                    System.out.println(style + " " + (int) widths[w] + ": '" + ((Text) labels[style.ordinal()][w].lookup(".text")).getText() + "'");
            Platform.exit();
        });
    }
}
