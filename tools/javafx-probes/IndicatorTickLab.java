// SPDX-License-Identifier: MIT
// The size of the tick of a finished ProgressIndicator in JavaFX 21, for square rooms from 18 to 120 with a font of 13 and
// for fonts from 6 to 32 at the preferred size, together with the radius of the circle, of the pie and the text height.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.ProgressIndicator;
import javafx.scene.layout.FlowPane;
import javafx.scene.layout.StackPane;
import javafx.stage.Stage;

public class IndicatorTickLab extends Application {
    static String row(ProgressIndicator p) {
        Node ind = p.lookup(".indicator"), prog = p.lookup(".progress"), tick = p.lookup(".tick"), text = p.lookup(".percentage");
        return String.format("circle %.0f pie %.2f tick %.2f at %.2f,%.2f text %.2f font %.2f%s", ind.getBoundsInParent().getWidth(), prog.getBoundsInParent().getWidth(), tick.getBoundsInParent().getWidth(),
                tick.getBoundsInParent().getMinX(), tick.getBoundsInParent().getMinY(), text.getBoundsInParent().getHeight(), ((javafx.scene.text.Text) text).getFont().getSize(), text.isVisible() ? "" : " notext");
    }

    @Override
    public void start(Stage stage) {
        FlowPane root = new FlowPane();
        for (int s = 18; s <= 120; s += 3) {
            ProgressIndicator p = new ProgressIndicator(1);
            p.setMaxSize(Double.MAX_VALUE, Double.MAX_VALUE);
            StackPane box = new StackPane(p);
            box.setMinSize(s, s + 17);
            box.setPrefSize(s, s + 17);
            box.setMaxSize(s, s + 17);
            box.setUserData("room " + s + "x" + (s + 17));
            root.getChildren().add(box);
        }
        for (int f = 6; f <= 32; f++) {
            ProgressIndicator p = new ProgressIndicator(1);
            p.setStyle("-fx-font-size: " + f + "px;");
            StackPane box = new StackPane(p);
            box.setUserData("font " + f);
            root.getChildren().add(box);
        }
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 1600, 1200));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            for (Node box : root.getChildren())
                System.out.println(box.getUserData() + ": " + row((ProgressIndicator) ((StackPane) box).getChildren().get(0)));
            Platform.exit();
        }));
    }
}
