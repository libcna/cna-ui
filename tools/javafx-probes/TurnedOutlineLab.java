// SPDX-License-Identifier: MIT
// The bounds in the parent of turned shapes in JavaFX 21: arcs, curves, paths, polygons and a rounded rectangle, without
// and with a stroke, turned by 30 degrees and sheared.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.paint.Color;
import javafx.scene.shape.Arc;
import javafx.scene.shape.Line;
import javafx.scene.shape.SVGPath;
import javafx.scene.text.Text;
import javafx.scene.shape.ArcType;
import javafx.scene.shape.CubicCurve;
import javafx.scene.shape.CubicCurveTo;
import javafx.scene.shape.LineTo;
import javafx.scene.shape.MoveTo;
import javafx.scene.shape.Path;
import javafx.scene.shape.Polygon;
import javafx.scene.shape.Polyline;
import javafx.scene.shape.QuadCurve;
import javafx.scene.shape.Rectangle;
import javafx.scene.shape.Shape;
import javafx.scene.transform.Rotate;
import javafx.scene.transform.Shear;
import javafx.stage.Stage;

public class TurnedOutlineLab extends Application {
    static String text(Bounds b) {
        return String.format("%.6f %.6f %.6f %.6f", b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight());
    }

    static Shape[] shapes() {
        Path path = new Path(new MoveTo(0, 0), new CubicCurveTo(40, -60, 80, 60, 120, 0), new LineTo(60, 40));
        return new Shape[] {
            new Arc(50, 50, 60, 30, 20, 120),
            arc(ArcType.CHORD),
            arc(ArcType.ROUND),
            new CubicCurve(0, 0, 40, -60, 80, 60, 120, 0),
            new QuadCurve(0, 0, 60, -80, 120, 0),
            path,
            new Polygon(0, 0, 100, 20, 40, 70),
            new Polyline(0, 0, 100, 20, 40, 70),
            rounded(),
            new Line(0, 0, 100, 40),
            new Text(10, 30, "Hello"),
            svg(),
        };
    }

    static SVGPath svg() {
        SVGPath svg = new SVGPath();
        svg.setContent("M 0 0 Q 50 -60 100 0 L 50 50 Z");
        return svg;
    }

    static Arc arc(ArcType type) {
        Arc arc = new Arc(50, 50, 60, 30, 20, 120);
        arc.setType(type);
        return arc;
    }

    static Rectangle rounded() {
        Rectangle r = new Rectangle(10, 20, 100, 60);
        r.setArcWidth(40);
        r.setArcHeight(30);
        return r;
    }

    @Override
    public void start(Stage stage) {
        Group root = new Group();
        stage.setScene(new Scene(root, 300, 300));
        stage.show();
        String[] names = {"open arc", "chord arc", "round arc", "cubic curve", "quad curve", "path", "polygon", "polyline", "rounded rectangle", "line", "text", "svg path"};
        for (int stroke = 0; stroke < 3; stroke++) {
            Shape[] all = shapes();
            for (int i = 0; i < all.length; i++) {
                Shape s = all[i];
                if (s instanceof Text && stroke > 0)
                    continue;
                s.setFill(stroke == 2 ? null : Color.GRAY);
                if (stroke > 0) {
                    s.setStroke(Color.BLACK);
                    s.setStrokeWidth(6);
                } else {
                    s.setStroke(null);
                }
                root.getChildren().setAll(s);
                s.setRotate(30);
                String turned = text(s.getBoundsInParent());
                s.setRotate(0);
                s.getTransforms().setAll(new Shear(0.4, 0.2));
                String sheared = text(s.getBoundsInParent());
                s.getTransforms().setAll(new Rotate(-50, 10, 20));
                String rotate = text(s.getBoundsInParent());
                System.out.println(names[i] + (stroke == 0 ? "" : stroke == 1 ? ", stroke 6" : ", stroke 6 only") + ": local " + text(s.getBoundsInLocal()) + " | rotate 30 " + turned
                                   + " | shear " + sheared + " | Rotate -50 " + rotate);
            }
        }
        Platform.exit();
    }
}
