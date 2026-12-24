import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.stage.Stage;

/** Where and how large a stage appears that was not placed: without a scene, with scenes of several sizes, larger than the screen. */
public class StagePlaceLab extends Application {
    static void report(String what, Stage s) {
        System.out.println(what + ": x=" + s.getX() + " y=" + s.getY() + " width=" + s.getWidth() + " height=" + s.getHeight()
            + (s.getScene() != null ? " scene " + s.getScene().getWidth() + "x" + s.getScene().getHeight() : ""));
    }
    @Override public void start(Stage primary) {
        primary.show();
        report("primary without a scene", primary);
        double[][] sizes = {{100, 70}, {300, 200}, {777, 501}, {400, 400}, {900, 700}, {801, 601}, {1, 1}};
        for (double[] size : sizes) {
            Stage s = new Stage();
            s.setScene(new Scene(new Group(), size[0], size[1]));
            s.show();
            report("scene " + (int) size[0] + "x" + (int) size[1], s);
            s.hide();
        }
        Stage sized = new Stage();
        sized.setWidth(250);
        sized.setHeight(150);
        sized.show();
        report("setWidth 250 setHeight 150, no scene", sized);
        sized.hide();
        Stage centered = new Stage();
        centered.setScene(new Scene(new Group(), 100, 70));
        centered.setX(5);
        centered.setY(5);
        centered.show();
        centered.centerOnScreen();
        report("centerOnScreen after placing at 5, 5", centered);
        centered.hide();
        Stage noScene = new Stage();
        noScene.show();
        report("second stage without a scene", noScene);
        Platform.exit();
    }
}
