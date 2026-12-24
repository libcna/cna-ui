// SPDX-License-Identifier: MIT
// Cameras, SubScene and the depth buffer as values: defaults, what a camera is as a node, the bounds and sizes of a
// SubScene, and what a Scene tells of its depth buffer and antialiasing.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.layout.HBox;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class CameraLab extends Application {
    @Override
    public void start(Stage stage) {
        PerspectiveCamera p = new PerspectiveCamera(), fixed = new PerspectiveCamera(true);
        ParallelCamera q = new ParallelCamera();
        System.out.println("perspective: near " + p.getNearClip() + " far " + p.getFarClip() + " fov " + p.getFieldOfView() + " vertical " + p.isVerticalFieldOfView()
            + " fixedEye " + p.isFixedEyeAtCameraZero() + " fixed(true) " + fixed.isFixedEyeAtCameraZero() + " bounds " + p.getBoundsInLocal() + " layout " + p.getLayoutBounds());
        System.out.println("parallel: near " + q.getNearClip() + " far " + q.getFarClip() + " bounds " + q.getBoundsInLocal());
        System.out.println("style classes " + p.getStyleClass() + " " + q.getStyleClass() + " type " + p.getTypeSelector() + " " + q.getTypeSelector());
        Scene plain = new Scene(new Group(), 100, 100);
        Scene deep = new Scene(new Group(), 100, 100, true);
        Scene smooth = new Scene(new Group(), 100, 100, true, SceneAntialiasing.BALANCED);
        System.out.println("scene camera " + plain.getCamera() + " depth " + plain.isDepthBuffer() + " " + deep.isDepthBuffer() + " antialiasing " + plain.getAntiAliasing() + " "
            + smooth.getAntiAliasing() + " " + SceneAntialiasing.DISABLED + " " + SceneAntialiasing.BALANCED);
        Rectangle content = new Rectangle(50, 40, Color.RED);
        SubScene sub = new SubScene(new Group(content), 200, 150);
        SubScene subDeep = new SubScene(new Group(), 100, 80, true, SceneAntialiasing.DISABLED);
        System.out.println("subscene: width " + sub.getWidth() + " height " + sub.getHeight() + " fill " + sub.getFill() + " camera " + sub.getCamera() + " depth " + sub.isDepthBuffer()
            + " " + subDeep.isDepthBuffer() + " antialiasing " + sub.getAntiAliasing() + " " + subDeep.getAntiAliasing() + " type " + sub.getTypeSelector() + " classes " + sub.getStyleClass());
        System.out.println("subscene bounds " + sub.getBoundsInLocal() + " layout " + sub.getLayoutBounds() + " resizable " + sub.isResizable() + " pref " + sub.prefWidth(-1) + " min " + sub.minWidth(-1));
        HBox box = new HBox(10, sub, subDeep);
        stage.setScene(new Scene(box));
        stage.show();
        System.out.println("in an HBox: sub " + sub.getBoundsInParent() + " subDeep " + subDeep.getBoundsInParent() + " scene " + stage.getScene().getWidth() + "x" + stage.getScene().getHeight());
        System.out.println("content scene " + content.getScene() + " parent of root " + sub.getRoot().getParent() + " subscene of content " + content.getParent().getParent());
        System.out.println("localToScene of content (0,0) " + content.localToScene(0, 0) + " sceneToLocal(15,5) " + content.sceneToLocal(15, 5));
        sub.setCamera(p);
        System.out.println("camera parent " + p.getParent() + " scene " + p.getScene());
        Platform.exit();
    }
}
