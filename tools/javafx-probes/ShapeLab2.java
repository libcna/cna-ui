import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.layout.Pane;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.stage.Stage;

public class ShapeLab2 extends Application {
    static String f(double v) { return String.valueOf(Math.round(v * 100) / 100.0).replaceAll("\\.0$", ""); }
    static String b(Bounds b) { return f(b.getMinX()) + "," + f(b.getMinY()) + " " + f(b.getWidth()) + "x" + f(b.getHeight()); }
    static void show(String name, Node node) { System.out.println(name + ": layout " + b(node.getLayoutBounds()) + " | parent " + b(node.getBoundsInParent())); }
    static <T extends Shape> T stroke(T shape, double width) { shape.setStroke(Color.BLACK); shape.setStrokeWidth(width); return shape; }
    static Line line(double x2, double y2, StrokeLineCap cap) { Line l = new Line(10, 10, x2, y2); l.setStrokeWidth(6); l.setStrokeLineCap(cap); return l; }
    @Override
    public void start(Stage stage) {
        stage.setScene(new Scene(new Pane(), 400, 300));
        stage.show();
        Platform.runLater(() -> {
            Line d = new Line(0, 0, 1, 1);
            System.out.println("defaults: cap " + d.getStrokeLineCap() + " join " + d.getStrokeLineJoin() + " miter " + d.getStrokeMiterLimit() + " type " + d.getStrokeType() + " width " + d.getStrokeWidth()
                + "; rectangle stroke " + new Rectangle().getStroke() + " fill " + new Rectangle().getFill() + "; line stroke " + d.getStroke() + " fill " + d.getFill()
                + "; path stroke " + new Path().getStroke() + " fill " + new Path().getFill() + "; polyline stroke " + new Polyline().getStroke() + " fill " + new Polyline().getFill()
                + "; polygon stroke " + new Polygon().getStroke() + " fill " + new Polygon().getFill() + "; arc fill " + new Arc().getFill() + "; quad " + new QuadCurve().getFill() + "; svg " + new SVGPath().getFill() + " stroke " + new SVGPath().getStroke());
            for (StrokeLineCap cap : StrokeLineCap.values()) {
                show("line diagonal " + cap, line(60, 40, cap));
                show("line horizontal " + cap, line(60, 10, cap));
                show("line vertical " + cap, line(10, 40, cap));
            }
            show("polygon without stroke", new Polygon(0, 0, 100, 0, 50, 20));
            Polygon round = stroke(new Polygon(0, 0, 100, 0, 50, 20), 4); round.setStrokeLineJoin(StrokeLineJoin.ROUND);
            show("polygon round join", round);
            Polygon inside = stroke(new Polygon(0, 0, 100, 0, 50, 20), 4); inside.setStrokeType(StrokeType.INSIDE);
            show("polygon inside", inside);
            Polygon outside = stroke(new Polygon(0, 0, 100, 0, 50, 20), 4); outside.setStrokeType(StrokeType.OUTSIDE);
            show("polygon outside", outside);
            for (StrokeLineCap cap : StrokeLineCap.values()) { Polyline p = new Polyline(0, 0, 40, 30, 80, 0); p.setStrokeWidth(2); p.setStrokeLineCap(cap); show("polyline " + cap, p); }
            show("quad curve stroked 4", stroke(new QuadCurve(0, 0, 50, 100, 100, 0), 4));
            show("cubic curve stroked 4", stroke(new CubicCurve(0, 0, 30, 90, 70, -40, 100, 0), 4));
            show("arc open stroked 4", stroke(new Arc(50, 50, 40, 20, 0, 90), 4));
            Arc chord = stroke(new Arc(50, 50, 40, 20, 0, 90), 4); chord.setType(ArcType.CHORD);
            show("arc chord stroked 4", chord);
            show("svg stroked 4", stroke(new SVGPath() {{ setContent("M10 10 H 90 V 60 Z"); }}, 4));
            show("path width 4", stroke(new Path(new MoveTo(10, 10), new LineTo(60, 10), new LineTo(60, 50)), 4));
            Path closed = stroke(new Path(new MoveTo(10, 10), new LineTo(60, 10), new LineTo(60, 50), new ClosePath()), 4);
            show("closed path width 4", closed);
            Path filled = new Path(new MoveTo(10, 10), new LineTo(60, 10), new LineTo(60, 50), new ClosePath()); filled.setStroke(null); filled.setFill(Color.RED);
            show("path filled without stroke", filled);
            show("rect stroked 4 default type", stroke(new Rectangle(10, 20, 100, 50), 4));
            Rectangle roundRect = stroke(new Rectangle(10, 20, 100, 50), 4); roundRect.setArcWidth(20); roundRect.setArcHeight(20);
            show("rounded rect stroked 4", roundRect);
            Circle circle = new Circle(50, 50, 20); circle.setRotate(45);
            show("circle rotated 45", circle);
            Ellipse ellipse = new Ellipse(50, 50, 40, 10); ellipse.setRotate(45);
            show("ellipse rotated 45", ellipse);
            Polygon triangle = new Polygon(0, 0, 100, 0, 50, 20); triangle.setRotate(90);
            show("triangle rotated 90", triangle);
            Polygon triangle30 = new Polygon(0, 0, 100, 0, 50, 20); triangle30.setRotate(30);
            show("triangle rotated 30", triangle30);
            Line rl = line(60, 10, StrokeLineCap.BUTT); rl.setRotate(45);
            show("horizontal butt line rotated 45", rl);
            Circle sc = stroke(new Circle(50, 50, 20), 4); sc.setScaleX(2);
            show("stroked circle scaled 2 in x", sc);
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
