import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.effect.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class ShadowLab extends Application {
    @Override public void start(Stage stage) {
        Group root = new Group();
        stage.setScene(new Scene(root, 100, 100));
        stage.show();
        for (BlurType type : BlurType.values()) {
            StringBuilder s = new StringBuilder(type + ":");
            for (double r : new double[] {0, 0.5, 1, 1.5, 2, 2.5, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 20, 30, 50, 127}) {
                Rectangle x = new Rectangle(40, 20);
                x.setEffect(new DropShadow(type, Color.BLACK, r, 0, 0, 0));
                root.getChildren().setAll(x);
                s.append(' ').append(r).append("=").append(-x.getBoundsInLocal().getMinX());
            }
            System.out.println(s);
        }
        StringBuilder s = new StringBuilder("width/height:");
        for (double[] wh : new double[][] {{1, 1}, {5, 9}, {21, 41}, {10, 10}, {12, 30}, {255, 3}, {0, 0}}) {
            Rectangle x = new Rectangle(40, 20);
            DropShadow d = new DropShadow(); d.setWidth(wh[0]); d.setHeight(wh[1]);
            x.setEffect(d);
            root.getChildren().setAll(x);
            s.append(' ').append(wh[0]).append('x').append(wh[1]).append("=").append(-x.getBoundsInLocal().getMinX()).append(',').append(-x.getBoundsInLocal().getMinY()).append(" r").append(d.getRadius());
        }
        System.out.println(s);
        s = new StringBuilder("spread:");
        for (double sp : new double[] {0, 0.5, 1}) {
            Rectangle x = new Rectangle(40, 20);
            x.setEffect(new DropShadow(BlurType.THREE_PASS_BOX, Color.BLACK, 10, sp, 0, 0));
            root.getChildren().setAll(x);
            s.append(' ').append(sp).append("=").append(-x.getBoundsInLocal().getMinX());
        }
        System.out.println(s);
        s = new StringBuilder("Shadow, InnerShadow, GaussianBlur, MotionBlur, BoxBlur:");
        Rectangle x = new Rectangle(40, 20);
        root.getChildren().setAll(x);
        for (Effect e : new Effect[] {new Shadow(10, Color.BLACK), new Shadow(BlurType.GAUSSIAN, Color.BLACK, 5), new InnerShadow(10, 3, 3, Color.BLACK), new GaussianBlur(0), new GaussianBlur(2.5), new GaussianBlur(63), new GaussianBlur(100), new MotionBlur(0, 10), new MotionBlur(45, 10), new MotionBlur(90, 6.5), new BoxBlur(5, 5, 1), new BoxBlur(5, 5, 3), new BoxBlur(4, 7, 2), new BoxBlur(1, 1, 3), new BoxBlur(0, 0, 1), new BoxBlur(300, 2, 5)}) {
            x.setEffect(e);
            s.append(' ').append(e.getClass().getSimpleName()).append('=').append(-x.getBoundsInLocal().getMinX()).append(',').append(-x.getBoundsInLocal().getMinY());
        }
        System.out.println(s);
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
