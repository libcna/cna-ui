// SPDX-License-Identifier: MIT
// The titles of a MenuBar in JavaFX 21: the children of a title with their classes, places, sizes, visibility and whether
// they are managed; the padding of the title and of its label. DejaVu Sans 13.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.Labeled;
import javafx.scene.control.Menu;
import javafx.scene.control.MenuBar;
import javafx.scene.control.MenuItem;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class MenuBarArrowLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static void dump(Node node, String indent, StringBuilder s) {
        s.append(indent).append(node.getClass().getSimpleName()).append(" ").append(node.getStyleClass()).append(" ").append(b(node.getBoundsInParent()));
        if (!node.isVisible())
            s.append(" INVISIBLE");
        if (!node.isManaged())
            s.append(" UNMANAGED");
        if (node instanceof Region r)
            s.append(" padding ").append(r.getPadding()).append(String.format(" pref %.2fx%.2f", r.prefWidth(-1), r.prefHeight(-1)));
        if (node instanceof Labeled l)
            s.append(" text '").append(l.getText()).append("'");
        s.append("\n");
        if (node instanceof Parent p)
            for (Node child : p.getChildrenUnmodifiable())
                dump(child, indent + "  ", s);
    }

    @Override
    public void start(Stage stage) {
        MenuBar bar = new MenuBar(new Menu("File", null, new MenuItem("Open")), new Menu("Edit"));
        VBox root = new VBox(bar);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 300, 100));
        stage.show();
        Platform.runLater(() -> {
            StringBuilder s = new StringBuilder();
            dump(bar, "", s);
            System.out.print(s);
            Platform.exit();
        });
    }
}
