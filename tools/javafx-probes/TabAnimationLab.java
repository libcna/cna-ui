// SPDX-License-Identifier: MIT
// What -fx-open-tab-animation and -fx-close-tab-animation do in JavaFX 21: the header of a tab that is added and of one that
// is closed, its width, scale, translation, opacity and clip every 20 ms, for GROW (the default) and NONE; the first values in
// the skin's metadata; when the closed tab leaves the tabs and its header leaves the header area.

import javafx.animation.AnimationTimer;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.Tab;
import javafx.scene.control.TabPane;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class TabAnimationLab extends Application {
    static Node header(TabPane pane, int index) {
        Parent area = (Parent) pane.lookup(".tab-header-area");
        Parent headers = (Parent) area.lookup(".headers-region");
        int i = 0;
        for (Node n : headers.getChildrenUnmodifiable())
            if (n.getStyleClass().contains("tab") && i++ == index)
                return n;
        return null;
    }

    static String describe(Node n) {
        if (n == null)
            return "none";
        return String.format("w %.1f at %.1f sx %.2f tx %.1f op %.2f%s", n.getLayoutBounds().getWidth(), n.getLayoutX(), n.getScaleX(), n.getTranslateX(), n.getOpacity(),
                n.getClip() == null ? "" : String.format(" clip %.1fx%.1f", n.getClip().getLayoutBounds().getWidth(), n.getClip().getLayoutBounds().getHeight()));
    }

    @Override
    public void start(Stage stage) {
        TabPane grow = new TabPane(new Tab("One"), new Tab("Two"));
        TabPane none = new TabPane(new Tab("One"), new Tab("Two"));
        none.setStyle("-fx-open-tab-animation: NONE; -fx-close-tab-animation: NONE;");
        VBox root = new VBox(grow, none);
        stage.setScene(new Scene(root, 400, 300));
        stage.show();
        Platform.runLater(() -> {
            ((javafx.scene.control.skin.TabPaneSkin) grow.getSkin()).getCssMetaData().stream().filter(m -> m.getProperty().contains("tab-animation"))
                    .forEach(m -> System.out.println("css " + m.getProperty() + " initial " + m.getInitialValue(null)));
            System.out.println("before: grow headers " + describe(header(grow, 0)) + " | " + describe(header(grow, 1)));
            grow.getTabs().add(new Tab("Three"));
            none.getTabs().add(new Tab("Three"));
            new AnimationTimer() {
                long start = -1, last = -1;
                boolean closed;

                @Override
                public void handle(long now) {
                    if (start < 0)
                        start = now;
                    if (last >= 0 && now - last < 20_000_000)
                        return;
                    last = now;
                    double t = (now - start) / 1e9;
                    System.out.println(String.format("t %.3f tabs %d/%d grow2 %s | none2 %s | grow1 %s", t, grow.getTabs().size(), none.getTabs().size(), describe(header(grow, 2)),
                            describe(header(none, 2)), describe(header(grow, 1))));
                    if (t > 0.8 && !closed) {
                        closed = true;
                        System.out.println("closing the second tabs");
                        grow.getTabs().remove(1);
                        none.getTabs().remove(1);
                    }
                    if (t > 1.8) {
                        stop();
                        Platform.exit();
                    }
                }
            }.start();
        });
    }
}
