import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.geometry.Point2D;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.effect.*;
import javafx.scene.layout.Pane;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.scene.paint.Color;
import javafx.scene.shape.Circle;
import javafx.scene.shape.Rectangle;
import javafx.scene.transform.Rotate;
import javafx.scene.transform.Scale;
import javafx.scene.transform.Shear;
import javafx.scene.transform.Translate;
import javafx.stage.Stage;
import java.util.Locale;

/** Bounds and conversions of coordinates of nodes with transforms, effects, clips and groups. */
public class CoordLab extends Application {
    static String n(double v) { String s = String.format(Locale.ROOT, "%.3f", v); return s.equals("-0.000") ? "0.000" : s; }
    static String b(Bounds x) { return x.isEmpty() ? "empty" : n(x.getMinX()) + "," + n(x.getMinY()) + " " + n(x.getWidth()) + "x" + n(x.getHeight()); }
    static String p(Point2D x) { return x == null ? "null" : n(x.getX()) + "," + n(x.getY()); }
    static void show(String name, Node node) {
        System.out.println(name + ": layout " + b(node.getLayoutBounds()) + " local " + b(node.getBoundsInLocal()) + " parent " + b(node.getBoundsInParent())
            + " | toParent " + p(node.localToParent(10, 5)) + " toScene " + p(node.localToScene(10, 5)) + " fromScene " + p(node.sceneToLocal(100, 80)) + " fromParent " + p(node.parentToLocal(50, 40))
            + " | boundsToScene " + b(node.localToScene(node.getBoundsInLocal())) + " contains(10,5) " + node.contains(10, 5) + " contains(-1,-1) " + node.contains(-1, -1) + " intersects " + node.intersects(-5, -5, 6, 6));
    }
    @Override public void start(Stage stage) {
        Pane root = new Pane();
        Rectangle plain = new Rectangle(40, 20, Color.RED);
        Rectangle placed = new Rectangle(5, 6, 40, 20);
        placed.setLayoutX(30); placed.setLayoutY(10);
        Rectangle moved = new Rectangle(40, 20);
        moved.setTranslateX(7); moved.setTranslateY(-3); moved.setLayoutX(20);
        Rectangle scaled = new Rectangle(40, 20);
        scaled.setScaleX(2); scaled.setScaleY(0.5); scaled.setLayoutX(100); scaled.setLayoutY(50);
        Rectangle rotated = new Rectangle(40, 20);
        rotated.setRotate(90); rotated.setLayoutX(100); rotated.setLayoutY(100);
        Rectangle turned = new Rectangle(40, 20);
        turned.setRotate(30); turned.setScaleX(1.5); turned.setTranslateX(10); turned.setLayoutX(60); turned.setLayoutY(60);
        Rectangle listed = new Rectangle(40, 20);
        listed.getTransforms().addAll(new Translate(10, 20), new Rotate(45), new Scale(2, 1));
        Rectangle both = new Rectangle(40, 20);
        both.getTransforms().add(new Rotate(90, 20, 10)); both.setScaleX(2); both.setTranslateX(5); both.setLayoutX(50);
        Rectangle sheared = new Rectangle(40, 20);
        sheared.getTransforms().add(new Shear(0.5, 0)); sheared.setLayoutY(150);
        Rectangle stroked = new Rectangle(40, 20);
        stroked.setStroke(Color.BLACK); stroked.setStrokeWidth(4); stroked.setRotate(45);
        Circle circle = new Circle(50, 60, 10);
        circle.setScaleX(3);
        Rectangle shadow = new Rectangle(40, 20);
        shadow.setEffect(new DropShadow(10, 3, 4, Color.BLACK));
        Rectangle blurred = new Rectangle(40, 20);
        blurred.setEffect(new GaussianBlur(8));
        Rectangle boxBlur = new Rectangle(40, 20);
        boxBlur.setEffect(new BoxBlur(6, 4, 2));
        Rectangle inner = new Rectangle(40, 20);
        inner.setEffect(new InnerShadow(10, Color.BLACK));
        Rectangle glow = new Rectangle(40, 20);
        glow.setEffect(new Glow(0.8));
        Rectangle bloom = new Rectangle(40, 20);
        bloom.setEffect(new Bloom());
        Rectangle reflected = new Rectangle(40, 20);
        reflected.setEffect(new Reflection(2, 0.5, 0.5, 0));
        Rectangle chained = new Rectangle(40, 20);
        DropShadow outer = new DropShadow(5, 0, 0, Color.BLACK); outer.setInput(new GaussianBlur(4));
        chained.setEffect(outer);
        Rectangle spread = new Rectangle(40, 20);
        DropShadow wide = new DropShadow(BlurType.ONE_PASS_BOX, Color.BLACK, 20, 0.5, -6, 2); spread.setEffect(wide);
        Rectangle clipped = new Rectangle(40, 20);
        clipped.setClip(new Rectangle(10, 5, 100, 10));
        Rectangle clippedShadow = new Rectangle(40, 20);
        clippedShadow.setEffect(new DropShadow(10, Color.BLACK)); clippedShadow.setClip(new Circle(20, 10, 8));
        Rectangle hidden = new Rectangle(40, 20);
        hidden.setVisible(false);
        Rectangle unmanaged = new Rectangle(3, 4, 40, 20);
        unmanaged.setManaged(false);
        Group group = new Group(new Rectangle(10, 10, 20, 20), new Circle(50, 50, 5));
        group.setLayoutX(200); group.setRotate(45);
        Group emptyGroup = new Group();
        Group nested = new Group(new Group(new Rectangle(-10, -5, 20, 10)));
        nested.setScaleX(2); nested.setLayoutX(300); nested.setLayoutY(20);
        Group withHidden = new Group(new Rectangle(0, 0, 10, 10), hiddenChild());
        Group withEffect = new Group(new Rectangle(0, 0, 10, 10));
        withEffect.setEffect(new DropShadow(4, Color.BLACK));
        Group movedChild = new Group(translated());
        Region region = new Region();
        region.setPrefSize(60, 30); region.setLayoutX(10); region.setLayoutY(200); region.setRotate(180); region.setScaleX(0.5);
        StackPane stack = new StackPane(new Rectangle(20, 10));
        stack.setLayoutX(100); stack.setLayoutY(200); stack.setPrefSize(80, 40); stack.setTranslateX(5);
        Pane pane = new Pane(new Rectangle(70, 50, 10, 10));
        pane.setLayoutX(200); pane.setLayoutY(200); pane.setPrefSize(40, 30);
        root.getChildren().addAll(plain, placed, moved, scaled, rotated, turned, listed, both, sheared, stroked, circle, shadow, blurred, boxBlur, inner, glow, bloom, reflected, chained, spread, clipped, clippedShadow, hidden, unmanaged, group, emptyGroup, nested, withHidden, withEffect, movedChild, region, stack, pane);
        root.setLayoutX(0);
        stage.setScene(new Scene(root, 500, 400));
        stage.show();
        root.applyCss(); root.layout();
        String[] names = {"plain", "placed", "moved", "scaled", "rotated", "turned", "listed", "both", "sheared", "stroked", "circle", "shadow", "blurred", "boxBlur", "inner", "glow", "bloom", "reflected", "chained", "spread", "clipped", "clippedShadow", "hidden", "unmanaged", "group", "emptyGroup", "nested", "withHidden", "withEffect", "movedChild", "region", "stack", "pane"};
        for (int i = 0; i < names.length; ++i) show(names[i], root.getChildren().get(i));
        show("child of group", group.getChildren().get(0));
        show("child of nested", ((Group) nested.getChildren().get(0)).getChildren().get(0));
        show("child of stack", stack.getChildren().get(0));
        show("child of pane", pane.getChildren().get(0));
        show("root", root);
        System.out.println("group sizes: " + n(group.prefWidth(-1)) + "x" + n(group.prefHeight(-1)) + " min " + n(group.minWidth(-1)) + " max " + n(group.maxWidth(-1)) + " resizable " + group.isResizable() + " empty " + n(emptyGroup.prefWidth(-1)));
        System.out.println("localToParent(bounds): " + b(turned.localToParent(turned.getBoundsInLocal())) + " parentToLocal(bounds): " + b(turned.parentToLocal(turned.getBoundsInParent())) + " sceneToLocal(bounds): " + b(rotated.sceneToLocal(new javafx.geometry.BoundingBox(100, 100, 20, 20))));
        System.out.println("transforms: " + b(listed.getLocalToParentTransform().transform(listed.getBoundsInLocal())) + " scene " + p(group.getChildren().get(0).getLocalToSceneTransform().transform(0, 0)) + " det " + n(turned.getLocalToParentTransform().determinant()));
        Platform.exit();
    }
    static Node hiddenChild() { Rectangle r = new Rectangle(100, 100, 50, 50); r.setVisible(false); return r; }
    static Node translated() { Rectangle r = new Rectangle(10, 10); r.setTranslateX(30); r.setLayoutY(15); r.setRotate(45); return r; }
    public static void main(String[] a) { launch(a); }
}
