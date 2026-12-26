// SPDX-License-Identifier: MIT
// The parts of a ProgressIndicator in JavaFX 21: for progress 0, 0.4 and 1, and unknown progress, every node under the
// control with its class, style classes, place and size, padding, visibility, opacity, rotation, shape and background, so
// that CNAUI can build the same parts. DejaVu Sans 13; a second indicator at 20 pixels and one 100 by 100.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.ProgressIndicator;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Region;
import javafx.scene.shape.Shape;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class IndicatorPartsLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static void dump(Node node, String indent, StringBuilder s) {
        s.append(indent).append(node.getClass().getSimpleName()).append(" ").append(node.getStyleClass()).append(" parent ").append(b(node.getBoundsInParent()))
                .append(" layout ").append(b(node.getLayoutBounds())).append(" at ").append(String.format("%.2f,%.2f", node.getLayoutX(), node.getLayoutY()));
        if (!node.isVisible())
            s.append(" INVISIBLE");
        if (node.getOpacity() != 1)
            s.append(" opacity ").append(String.format("%.3f", node.getOpacity()));
        if (node.getRotate() != 0)
            s.append(" rotate ").append(String.format("%.2f", node.getRotate()));
        if (!node.getTransforms().isEmpty())
            s.append(" transforms ").append(node.getTransforms());
        if (node.getScaleX() != 1 || node.getScaleY() != 1)
            s.append(" scale ").append(node.getScaleX()).append(",").append(node.getScaleY());
        if (node.getClip() != null)
            s.append(" clip ").append(node.getClip().getClass().getSimpleName()).append(" ").append(b(node.getClip().getLayoutBounds()));
        if (node instanceof Region r) {
            s.append(" padding ").append(r.getPadding()).append(" pref ").append(String.format("%.2fx%.2f", r.prefWidth(-1), r.prefHeight(-1)));
            if (r.getShape() != null)
                s.append(" shape ").append(r.getShape().getClass().getSimpleName()).append(" ").append(b(r.getShape().getLayoutBounds())).append(" scaleShape ").append(r.isScaleShape());
            if (r.getBackground() != null)
                r.getBackground().getFills().forEach(f -> s.append(" fill[").append(f.getFill()).append(" insets ").append(f.getInsets()).append(" radii ").append(f.getRadii().getTopLeftHorizontalRadius()).append("]"));
        }
        if (node instanceof Text t)
            s.append(" text '").append(t.getText()).append("' font ").append(t.getFont().getSize()).append(" fill ").append(t.getFill()).append(" origin ").append(t.getTextOrigin());
        else if (node instanceof Shape sh)
            s.append(" shape fill ").append(sh.getFill()).append(" stroke ").append(sh.getStroke());
        s.append("\n");
        if (node instanceof Parent p)
            for (Node child : p.getChildrenUnmodifiable())
                dump(child, indent + "  ", s);
    }

    @Override
    public void start(Stage stage) {
        ProgressIndicator zero = new ProgressIndicator(0);
        ProgressIndicator part = new ProgressIndicator(0.4);
        ProgressIndicator done = new ProgressIndicator(1);
        ProgressIndicator unknown = new ProgressIndicator();
        ProgressIndicator big = new ProgressIndicator(0.4);
        big.setStyle("-fx-font-size: 20px;");
        ProgressIndicator large = new ProgressIndicator(0.4);
        large.setPrefSize(100, 100);
        ProgressIndicator largeUnknown = new ProgressIndicator();
        largeUnknown.setPrefSize(100, 100);
        HBox root = new HBox(zero, part, done, unknown, big, large, largeUnknown);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root, 700, 200));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            String[] names = {"zero", "part", "done", "unknown", "big", "large", "largeUnknown"};
            ProgressIndicator[] all = {zero, part, done, unknown, big, large, largeUnknown};
            for (int i = 0; i < all.length; i++) {
                StringBuilder s = new StringBuilder("== " + names[i] + " size " + all[i].getWidth() + "x" + all[i].getHeight() + " padding " + all[i].getPadding() + "\n");
                for (Node child : all[i].getChildrenUnmodifiable())
                    dump(child, "  ", s);
                System.out.print(s);
            }
            Platform.exit();
        }));
    }
}
