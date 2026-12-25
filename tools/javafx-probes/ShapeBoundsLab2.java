// SPDX-License-Identifier: MIT
// Layout bounds of the shapes of the book's ArcTest, LineTest, ArcToTest and CombiningShapesTest in JavaFX 21.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.stage.Stage;

public class ShapeBoundsLab2 extends Application {
    static void p(String name, Shape s) { System.out.println(name + ": " + s.getLayoutBounds()); }

    @Override
    public void start(Stage stage) {
        for (ArcType type : new ArcType[] {ArcType.OPEN, ArcType.CHORD, ArcType.ROUND})
            for (boolean stroke : new boolean[] {false, true}) {
                Arc arc = new Arc(0, 0, 50, 100, 0, 90);
                arc.setType(type);
                if (stroke) arc.setStroke(Color.BLACK);
                p("arc " + type + (stroke ? " stroked" : ""), arc);
            }
        p("line ()", new Line());
        Line l2 = new Line(0, 0, 50, 0);
        l2.setStrokeWidth(1);
        p("line 0,0,50,0 width 1", l2);
        Line l3 = new Line(0, 50, 50, 0);
        l3.setStrokeWidth(2);
        p("line 0,50,50,0 width 2", l3);
        Line l4 = new Line(0, 0, 50, 50);
        l4.setStrokeWidth(5);
        p("line 0,0,50,50 width 5", l4);
        Circle c1 = new Circle(0, 0, 20), c2 = new Circle(15, 0, 20);
        Shape u = Shape.union(c1, c2);
        u.setStroke(Color.BLACK);
        p("union stroked", u);
        Shape i = Shape.intersect(c1, c2);
        i.setStroke(Color.BLACK);
        p("intersect stroked", i);
        Shape s = Shape.subtract(c1, c2);
        s.setStroke(Color.BLACK);
        p("subtract stroked", s);
        Platform.exit();
    }
}
