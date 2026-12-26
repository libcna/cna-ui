// SPDX-License-Identifier: MIT
// Where JavaFX 21 cuts the text of a label to its ellipsis: a label as in Ensemble8's Cursor sample (85 wide, a border of
// 1), and plain labels from 70 to 90 wide, with the text that each shows and the widths of the candidates. DejaVu Sans 13.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.layout.VBox;
import javafx.scene.text.Font;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class EllipsisWidthLab extends Application {
    static double width(String s, Font f) {
        Text t = new Text(s);
        t.setFont(f);
        return t.getLayoutBounds().getWidth();
    }

    @Override
    public void start(Stage stage) {
        VBox root = new VBox();
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        Label cursor = new Label("CLOSED_HAND");
        cursor.setPrefSize(85, 65);
        cursor.setStyle("-fx-border-color: #aaaaaa; -fx-background-color: #dddddd;");
        root.getChildren().add(cursor);
        Label[] plain = new Label[21];
        for (int i = 0; i < plain.length; i++) {
            plain[i] = new Label("CLOSED_HAND");
            plain[i].setPrefWidth(70 + i);
            plain[i].setMinWidth(70 + i);
            plain[i].setMaxWidth(70 + i);
            root.getChildren().add(plain[i]);
        }
        stage.setScene(new Scene(root, 300, 900));
        stage.show();
        Platform.runLater(() -> {
            Font f = cursor.getFont();
            System.out.println(f);
            for (String s : new String[] {"CLOSED_HAND", "CLOSED_H...", "CLOSED_HA...", "CLOSED_...", "..."})
                System.out.println("width " + s + " " + width(s, f));
            System.out.println("cursor label " + cursor.getWidth() + " insets " + cursor.getInsets() + " shows " + ((Text) cursor.lookup(".text")).getText());
            for (Label l : plain)
                System.out.println("plain " + l.getWidth() + " shows " + ((Text) l.lookup(".text")).getText());
            Platform.exit();
        });
    }
}
