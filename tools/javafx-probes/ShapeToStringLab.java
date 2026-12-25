// SPDX-License-Identifier: MIT
// What toString() of shapes and texts writes in JavaFX 21.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.paint.Color;
import javafx.scene.paint.LinearGradient;
import javafx.scene.paint.Stop;
import javafx.scene.shape.*;
import javafx.scene.text.Font;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class ShapeToStringLab extends Application {
    static void show(String name, Object node) {
        System.out.println(name + ": " + node.toString().replaceAll("@[0-9a-f]+", "@HASH"));
    }

    @Override
    public void start(Stage stage) {
        Rectangle r = new Rectangle(1, 2, 30, 40);
        show("rectangle", r);
        Rectangle styled = new Rectangle(1.5, 2.25, 30, 40);
        styled.setId("box");
        styled.getStyleClass().addAll("a", "b");
        styled.setArcWidth(5);
        styled.setArcHeight(6);
        styled.setStroke(Color.RED);
        styled.setStrokeWidth(3);
        styled.setFill(null);
        show("rectangle styled", styled);
        Rectangle classed = new Rectangle(10, 20);
        classed.getStyleClass().add("c");
        classed.setFill(new LinearGradient(0, 0, 1, 0, true, null, new Stop(0, Color.RED), new Stop(1, Color.BLUE)));
        show("rectangle classed", classed);
        show("rectangle default", new Rectangle());
        show("circle", new Circle(5, 6, 7));
        Circle c2 = new Circle(5, Color.GREEN);
        c2.setStroke(Color.BLACK);
        show("circle stroked", c2);
        show("ellipse", new Ellipse(1, 2, 3, 4));
        show("line", new Line(1, 2, 3, 4));
        Arc arc = new Arc(1, 2, 3, 4, 5, 6);
        arc.setType(ArcType.ROUND);
        show("arc", arc);
        show("polygon", new Polygon(1, 2, 3, 4, 5, 6));
        show("polyline", new Polyline(1, 2, 3, 4));
        show("path", new Path(new MoveTo(1, 2), new LineTo(3, 4), new ClosePath()));
        show("cubic", new CubicCurve(1, 2, 3, 4, 5, 6, 7, 8));
        show("quad", new QuadCurve(1, 2, 3, 4, 5, 6));
        SVGPath svg = new SVGPath();
        svg.setContent("M 0 0 L 1 1");
        show("svg", svg);
        show("text", new Text(1, 2, "Hello"));
        Text t = new Text("Hi");
        t.setId("t");
        t.setFont(Font.font("System", 20));
        show("text styled", t);
        show("text empty", new Text());
        show("moveTo", new MoveTo(1, 2));
        show("lineTo", new LineTo(1, 2));
        show("hlineTo", new HLineTo(3));
        show("vlineTo", new VLineTo(4));
        show("cubicTo", new CubicCurveTo(1, 2, 3, 4, 5, 6));
        show("quadTo", new QuadCurveTo(1, 2, 3, 4));
        show("arcTo", new ArcTo(1, 2, 3, 4, 5, true, false));
        show("close", new ClosePath());
        show("arcTo sweep", new ArcTo(1, 2, 3, 4, 5, false, true));
        show("arcTo both", new ArcTo(1, 2, 3, 4, 5, true, true));
        LineTo relative = new LineTo(1, 2);
        relative.setAbsolute(false);
        show("lineTo relative", relative);
        Text stroked = new Text("S");
        stroked.setStroke(Color.RED);
        show("text stroked", stroked);
        Rectangle inside = new Rectangle(5, 5);
        inside.setStroke(Color.BLUE);
        inside.setStrokeType(StrokeType.INSIDE);
        inside.setStrokeDashOffset(2);
        show("rectangle inside", inside);
        Platform.exit();
    }
}
