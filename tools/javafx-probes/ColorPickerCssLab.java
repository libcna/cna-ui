// SPDX-License-Identifier: MIT
// What the style sheet properties of a ColorPicker's skin do in JavaFX 21: -fx-color-label-visible and -fx-color-rect-width,
// -height, -x and -y; their first values in the skin's metadata; the parts with their places, sizes, visibility and shapes,
// and the sizes of the control. DejaVu Sans 13, the colour coral.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.ColorPicker;
import javafx.scene.control.Labeled;
import javafx.scene.layout.FlowPane;
import javafx.scene.layout.Region;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class ColorPickerCssLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static void dump(Node node, String indent, StringBuilder s) {
        s.append(indent).append(node.getClass().getSimpleName()).append(" ").append(node.getStyleClass()).append(" ").append(b(node.getBoundsInParent()));
        if (!node.isVisible())
            s.append(" INVISIBLE");
        if (!node.isManaged())
            s.append(" UNMANAGED");
        if (node instanceof Labeled l)
            s.append(" text '").append(l.getText()).append("' display ").append(l.getContentDisplay()).append(" graphic ").append(l.getGraphic() == null ? "none" : l.getGraphic().getClass().getSimpleName());
        if (node instanceof Rectangle r)
            s.append(String.format(" rect %.2f,%.2f %.2fx%.2f fill %s", r.getX(), r.getY(), r.getWidth(), r.getHeight(), r.getFill()));
        if (node instanceof Region r && !(node instanceof Labeled))
            s.append(" padding ").append(r.getPadding());
        s.append("\n");
        if (node instanceof Parent p && !(node instanceof Labeled))
            for (Node child : p.getChildrenUnmodifiable())
                dump(child, indent + "  ", s);
        else if (node instanceof Labeled l && l.getGraphic() instanceof Parent g)
            dump(g, indent + "    (graphic) ", s);
    }

    @Override
    public void start(Stage stage) {
        String[] styles = {"", "-fx-color-label-visible: false;", "-fx-color-rect-width: 30; -fx-color-rect-height: 6;", "-fx-color-rect-x: 4; -fx-color-rect-y: 3;"};
        FlowPane root = new FlowPane();
        for (String style : styles) {
            ColorPicker p = new ColorPicker(Color.CORAL);
            p.setStyle(style);
            root.getChildren().add(p);
        }
        ColorPicker button = new ColorPicker(Color.CORAL);
        button.getStyleClass().add(ColorPicker.STYLE_CLASS_BUTTON);
        root.getChildren().add(button);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 900, 300));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            ((javafx.scene.control.skin.ColorPickerSkin) ((ColorPicker) root.getChildren().get(0)).getSkin()).getCssMetaData().stream()
                    .filter(m -> m.getProperty().startsWith("-fx-color"))
                    .forEach(m -> System.out.println("css " + m.getProperty() + " initial " + m.getInitialValue(null)));
            String[] names = {"default", styles[1], styles[2], styles[3], "button style class"};
            for (int i = 0; i < names.length; i++) {
                ColorPicker p = (ColorPicker) root.getChildren().get(i);
                StringBuilder s = new StringBuilder("== '" + names[i] + "' size " + p.getWidth() + "x" + p.getHeight() + " pref " + p.prefWidth(-1) + "x" + p.prefHeight(-1) + " min " + p.minWidth(-1)
                        + "x" + p.minHeight(-1) + "\n");
                for (Node child : p.getChildrenUnmodifiable())
                    dump(child, "  ", s);
                System.out.print(s);
            }
            Platform.exit();
        }));
    }
}
