// SPDX-License-Identifier: MIT
// JavaFX 21: the size a ScrollPane with fitToWidth and fitToHeight gives content smaller and larger than its viewport, for a Region
// with and without a maximum size and a VBox.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.ScrollPane;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ScrollFitLab extends Application {
    @Override
    public void start(Stage stage) {
        VBox root = new VBox();
        Region[] contents = new Region[5];
        ScrollPane[] panes = new ScrollPane[5];
        String[] names = {"region pref 100x100", "region pref 100x100 max MAX", "region pref 100x100 max 150x120", "vbox pref 100x100", "region pref 400x600 max 300x500"};
        for (int i = 0; i < 5; i++) {
            contents[i] = i == 3 ? new VBox() : new Region();
            contents[i].setPrefSize(i == 4 ? 400 : 100, i == 4 ? 600 : 100);
            if (i == 1) contents[i].setMaxSize(Double.MAX_VALUE, Double.MAX_VALUE);
            if (i == 2) contents[i].setMaxSize(150, 120);
            if (i == 4) contents[i].setMaxSize(300, 500);
            panes[i] = new ScrollPane(contents[i]);
            panes[i].setPrefSize(200, 150);
            panes[i].setMaxSize(200, 150);
            panes[i].setFitToWidth(true);
            panes[i].setFitToHeight(true);
            root.getChildren().add(panes[i]);
        }
        stage.setScene(new Scene(root, 300, 800));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            for (int i = 0; i < 5; i++)
                System.out.println(names[i] + ", fit both -> content " + contents[i].getWidth() + "x" + contents[i].getHeight() + ", max " + contents[i].maxWidth(-1) + "x"
                        + contents[i].maxHeight(-1) + ", viewport " + panes[i].getViewportBounds().getWidth() + "x" + panes[i].getViewportBounds().getHeight());
            Platform.exit();
        }));
    }
}
