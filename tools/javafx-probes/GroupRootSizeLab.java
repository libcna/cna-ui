import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.effect.DropShadow;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

/** The size of a scene whose root is not resizable: a Group with children away from 0, 0, rotated, with an effect. */
public class GroupRootSizeLab extends Application {
    static void report(String what, Parent root) {
        Scene scene = new Scene(root);
        Stage s = new Stage();
        s.setScene(scene);
        s.show();
        System.out.println(what + ": scene " + scene.getWidth() + " x " + scene.getHeight() + ", layoutBounds " + root.getLayoutBounds()
            + ", boundsInParent " + root.getBoundsInParent());
        s.hide();
    }
    static Rectangle at(double x, double y, double w, double h) {
        Rectangle r = new Rectangle(w, h);
        r.setLayoutX(x);
        r.setLayoutY(y);
        return r;
    }
    @Override public void start(Stage stage) {
        report("rectangle at 10, 10", new Group(at(10, 10, 50, 20)));
        report("rectangle at -10, -10", new Group(at(-10, -10, 50, 20)));
        report("rectangle at 10.5, 10.25 of 50.3 x 20.6", new Group(at(10.5, 10.25, 50.3, 20.6)));
        Group rotated = new Group(at(10, 10, 50, 20));
        rotated.setRotate(10);
        report("rotated 10", rotated);
        Group shadowed = new Group(at(10, 10, 50, 20));
        shadowed.setEffect(new DropShadow());
        report("drop shadow", shadowed);
        Group both = new Group(at(10, 10, 50, 20));
        both.setEffect(new DropShadow());
        both.setRotate(10);
        report("drop shadow and rotated 10", both);
        Group moved = new Group(at(0, 0, 50, 20));
        moved.setLayoutX(30);
        moved.setTranslateY(15);
        report("group moved by layoutX 30 and translateY 15", moved);
        Group scaled = new Group(at(0, 0, 50, 20));
        scaled.setScaleX(2);
        report("group scaled 2 across", scaled);
        Platform.exit();
    }
}
