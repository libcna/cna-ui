// SPDX-License-Identifier: MIT
// What the style sheet properties of a Pagination's skin do in JavaFX 21: -fx-arrows-visible, -fx-page-information-visible,
// -fx-page-information-alignment (each side), -fx-tooltip-visible and -fx-arrow-button-gap; the places and sizes of the parts,
// their visibility, the tooltips of the buttons, and the preferred size of the control. The properties are private to the
// skin in JavaFX 21, reached by style sheets only.
// 5 pages, DejaVu Sans 13.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.Labeled;
import javafx.scene.control.Pagination;
import javafx.scene.control.Tooltip;
import javafx.scene.layout.FlowPane;
import javafx.scene.layout.Region;
import javafx.stage.Stage;

public class PaginationCssLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static void dump(Node node, String indent, StringBuilder s) {
        s.append(indent).append(node.getClass().getSimpleName()).append(" ").append(node.getStyleClass()).append(" ").append(b(node.getBoundsInParent()));
        if (!node.isVisible())
            s.append(" INVISIBLE");
        if (!node.isManaged())
            s.append(" UNMANAGED");
        if (node instanceof Labeled l) {
            s.append(" text '").append(l.getText()).append("' display ").append(l.getContentDisplay());
            Tooltip t = l.getTooltip();
            if (t != null)
                s.append(" tooltip '").append(t.getText()).append("'");
        }
        if (node instanceof Region r && !(node instanceof Labeled))
            s.append(" padding ").append(r.getPadding());
        s.append("\n");
        if (node instanceof Parent p && !(node instanceof Labeled))
            for (Node child : p.getChildrenUnmodifiable())
                dump(child, indent + "  ", s);
    }

    @Override
    public void start(Stage stage) {
        String[] styles = {"", "-fx-arrows-visible: false;", "-fx-page-information-visible: false;", "-fx-page-information-alignment: top;",
                "-fx-page-information-alignment: left;", "-fx-page-information-alignment: right;", "-fx-tooltip-visible: false;", "-fx-arrow-button-gap: 20;"};
        FlowPane root = new FlowPane();
        for (String style : styles) {
            Pagination p = new Pagination(5, 1);
            p.setStyle(style);
            p.setPageFactory(i -> new Region());
            root.getChildren().add(p);
        }
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 1400, 600));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            ((javafx.scene.control.skin.PaginationSkin) ((Pagination) root.getChildren().get(0)).getSkin()).getCssMetaData().stream()
                    .filter(m -> m.getProperty().startsWith("-fx-arrow") || m.getProperty().startsWith("-fx-page-info") || m.getProperty().startsWith("-fx-tooltip"))
                    .forEach(m -> System.out.println("css " + m.getProperty() + " initial " + m.getInitialValue(null)));
            for (int i = 0; i < styles.length; i++) {
                Pagination p = (Pagination) root.getChildren().get(i);
                StringBuilder s = new StringBuilder("== '" + styles[i] + "' size " + p.getWidth() + "x" + p.getHeight() + " pref " + p.prefWidth(-1) + "x" + p.prefHeight(-1) + " min "
                        + p.minWidth(-1) + "x" + p.minHeight(-1) + "\n");
                for (Node child : p.getChildrenUnmodifiable())
                    dump(child, "  ", s);
                System.out.print(s);
            }
            Platform.exit();
        }));
    }
}
