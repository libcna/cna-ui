import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.layout.Pane;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.scene.transform.*;
import javafx.stage.Stage;

public class ShapeLab extends Application {
    static String f(double v) { return String.valueOf(Math.round(v * 100) / 100.0).replaceAll("\\.0$", ""); }
    static String b(Bounds b) { return f(b.getMinX()) + "," + f(b.getMinY()) + " " + f(b.getWidth()) + "x" + f(b.getHeight()); }
    static void show(String name, Node node) { System.out.println(name + ": layout " + b(node.getLayoutBounds()) + " | parent " + b(node.getBoundsInParent())); }
    static <T extends Shape> T stroke(T shape, double width, StrokeType type) { shape.setStroke(Color.BLACK); shape.setStrokeWidth(width); shape.setStrokeType(type); return shape; }
    @Override
    public void start(Stage stage) {
        Pane root = new Pane();
        stage.setScene(new Scene(root, 400, 300));
        stage.show();
        Platform.runLater(() -> {
            show("rect no stroke", new Rectangle(10, 20, 100, 50));
            show("rect centered 4", stroke(new Rectangle(10, 20, 100, 50), 4, StrokeType.CENTERED));
            show("rect inside 4", stroke(new Rectangle(10, 20, 100, 50), 4, StrokeType.INSIDE));
            show("rect outside 4", stroke(new Rectangle(10, 20, 100, 50), 4, StrokeType.OUTSIDE));
            show("circle centered 3", stroke(new Circle(50, 60, 20), 3, StrokeType.CENTERED));
            show("ellipse outside 2", stroke(new Ellipse(50, 60, 30, 10), 2, StrokeType.OUTSIDE));
            Line line = new Line(10, 10, 60, 40); line.setStrokeWidth(6);
            show("line butt 6", line);
            Line square = new Line(10, 10, 60, 40); square.setStrokeWidth(6); square.setStrokeLineCap(StrokeLineCap.SQUARE);
            show("line square 6", square);
            Line round = new Line(10, 10, 60, 10); round.setStrokeWidth(6); round.setStrokeLineCap(StrokeLineCap.ROUND);
            show("line round 6 horizontal", round);
            Polygon miter = stroke(new Polygon(0, 0, 100, 0, 50, 20), 4, StrokeType.CENTERED);
            show("polygon miter", miter);
            Polygon bevel = stroke(new Polygon(0, 0, 100, 0, 50, 20), 4, StrokeType.CENTERED); bevel.setStrokeLineJoin(StrokeLineJoin.BEVEL);
            show("polygon bevel", bevel);
            Polygon limited = stroke(new Polygon(0, 0, 100, 0, 50, 5), 4, StrokeType.CENTERED); limited.setStrokeMiterLimit(2);
            show("polygon sharp, miter limit 2", limited);
            Polyline poly = new Polyline(0, 0, 40, 30, 80, 0); poly.setStrokeWidth(2);
            show("polyline", poly);
            show("arc open", new Arc(50, 50, 40, 20, 0, 90));
            Arc round2 = new Arc(50, 50, 40, 20, 45, 180); round2.setType(ArcType.ROUND);
            show("arc round", round2);
            show("quad curve", new QuadCurve(0, 0, 50, 100, 100, 0));
            show("cubic curve", new CubicCurve(0, 0, 30, 90, 70, -40, 100, 0));
            Path path = new Path(new MoveTo(10, 10), new LineTo(60, 10), new QuadCurveTo(80, 40, 60, 70), new ArcTo(20, 20, 0, 10, 70, false, true), new ClosePath());
            show("path", path);
            show("svg path", new SVGPath() {{ setContent("M10 10 H 90 V 60 Q 50 100 10 60 Z"); }});
            Rectangle rotated = new Rectangle(0, 0, 100, 50); rotated.setRotate(30);
            show("rect rotate 30", rotated);
            Rectangle scaled = new Rectangle(10, 10, 100, 50); scaled.setScaleX(2); scaled.setScaleY(0.5);
            show("rect scale 2, 0.5", scaled);
            Rectangle moved = new Rectangle(10, 10, 100, 50); moved.setTranslateX(7); moved.setLayoutX(20); moved.setLayoutY(5);
            show("rect translate and layout", moved);
            Rectangle transforms = new Rectangle(0, 0, 100, 50); transforms.getTransforms().addAll(new Rotate(90, 0, 0), new Translate(10, 20), new Scale(2, 2));
            show("rect rotate, translate, scale in the list", transforms);
            Rectangle sheared = new Rectangle(0, 0, 100, 50); sheared.getTransforms().add(new Shear(0.5, 0));
            show("rect shear", sheared);
            Rectangle pivot = new Rectangle(0, 0, 100, 50); pivot.getTransforms().add(new Rotate(45, 100, 50));
            show("rect rotate 45 about its corner", pivot);
            Group group = new Group(new Rectangle(10, 10, 20, 20), stroke(new Circle(100, 50, 10), 2, StrokeType.OUTSIDE));
            group.setRotate(90);
            show("group rotated 90", group);
            Group nested = new Group(group); nested.setScaleX(2);
            show("group in a scaled group", nested);
            Rectangle arcs = new Rectangle(0, 0, 100, 50); arcs.setArcWidth(20); arcs.setArcHeight(20); arcs.setRotate(45);
            show("rounded rect rotate 45", arcs);
            Rectangle clip = new Rectangle(0, 0, 100, 50); clip.setClip(new Circle(0, 0, 30));
            show("rect clipped by a circle", clip);
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
