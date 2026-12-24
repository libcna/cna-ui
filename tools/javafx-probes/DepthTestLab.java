// SPDX-License-Identifier: MIT
// Node.depthTest and RotateTransition.axis in JavaFX 21 (run with PRISM=es2): the two rectangles of the book's
// DepthTestCheck with depthTest ENABLE, DISABLE on both, DISABLE on one, INHERIT under a parent with DISABLE; and the
// rotation axis of a node after a RotateTransition with an axis.
import javafx.animation.RotateTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.image.WritableImage;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;
import javafx.util.Duration;

public class DepthTestLab extends Application {
    @Override
    public void start(Stage stage) {
        String[] names = {"default", "both DISABLE", "red DISABLE", "green DISABLE", "group DISABLE", "group DISABLE, red ENABLE"};
        for (int k = 0; k < names.length; k++) {
            Rectangle red = new Rectangle(100, 100, Color.RED);
            red.setTranslateX(100);
            red.setTranslateY(100);
            red.setTranslateZ(400);
            Rectangle green = new Rectangle(100, 100, Color.GREEN);
            green.setTranslateX(150);
            green.setTranslateY(150);
            green.setTranslateZ(300);
            Group center = new Group(green, red);
            if (k == 1) { red.setDepthTest(DepthTest.DISABLE); green.setDepthTest(DepthTest.DISABLE); }
            if (k == 2) red.setDepthTest(DepthTest.DISABLE);
            if (k == 3) green.setDepthTest(DepthTest.DISABLE);
            if (k >= 4) center.setDepthTest(DepthTest.DISABLE);
            if (k == 5) red.setDepthTest(DepthTest.ENABLE);
            Scene scene = new Scene(new Group(center), 400, 400, true);
            scene.setFill(Color.WHITE);
            scene.setCamera(new PerspectiveCamera());
            stage.setScene(scene);
            if (k == 0) stage.show();
            WritableImage image = scene.snapshot(null);
            // where both overlap; the overlap on the screen is found by sampling around the middle
            StringBuilder sb = new StringBuilder(names[k] + ":");
            for (int[] p : new int[][] {{180, 180}, {200, 200}, {220, 220}, {150, 150}, {250, 250}})
                sb.append(String.format(" %d,%d:%06x", p[0], p[1], image.getPixelReader().getArgb(p[0], p[1]) & 0xffffff));
            System.out.println(sb);
        }
        Rectangle turned = new Rectangle(10, 10);
        RotateTransition rt = new RotateTransition(Duration.millis(100), turned);
        System.out.println("RotateTransition axis by default: " + rt.getAxis());
        rt.setAxis(Rotate.X_AXIS);
        rt.setToAngle(45);
        rt.setOnFinished(e -> {
            System.out.println("after playing with the x axis: rotationAxis " + turned.getRotationAxis() + " rotate " + turned.getRotate());
            Platform.exit();
        });
        rt.play();
    }
}
