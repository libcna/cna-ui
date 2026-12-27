// SPDX-License-Identifier: MIT
// JavaFX 21: the layout bounds and baseline offset of Text with TextBoundsType.LOGICAL_VERTICAL_CENTER beside LOGICAL and VISUAL, for
// several texts and font sizes, one line and two.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Scene;
import javafx.scene.layout.Pane;
import javafx.scene.text.Font;
import javafx.scene.text.Text;
import javafx.scene.text.TextBoundsType;
import javafx.stage.Stage;

public class VerticalCenterLab extends Application {
    @Override
    public void start(Stage stage) {
        Pane root = new Pane();
        stage.setScene(new Scene(root, 400, 300));
        stage.show();
        Platform.runLater(() -> {
            for (int k = 6; k <= 120; k++) {
                Text t = new Text("x");
                t.setFont(Font.font(k));
                t.setBoundsType(TextBoundsType.LOGICAL_VERTICAL_CENTER);
                root.getChildren().setAll(t);
                Bounds b = t.getLayoutBounds();
                System.out.println(String.format("size %d -> ascent %.3f descent %.3f", k, -b.getMinY(), b.getHeight() + b.getMinY()));
            }
            for (double size : new double[]{13, 20, 40})
                for (String s : new String[]{"Ag", "ace", "x", "ÁÉ", "a\nb"})
                    for (TextBoundsType type : TextBoundsType.values()) {
                        Text t = new Text(s);
                        t.setFont(Font.font(size));
                        t.setBoundsType(type);
                        root.getChildren().setAll(t);
                        Bounds b = t.getLayoutBounds();
                        System.out.println(String.format("%.0f '%s' %s -> y %.3f h %.3f baseline %.3f", size, s.replace("\n", "\\n"), type, b.getMinY(), b.getHeight(), t.getBaselineOffset()));
                    }
            Platform.exit();
        });
    }
}
