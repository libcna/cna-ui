// SPDX-License-Identifier: MIT
// The bounds that place the book's Tetrahedron in JavaFX 21: of its MeshView in parent and of the group turned
// around their middle.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class TetraBoundsLab extends Application {
    @Override
    public void start(Stage stage) {
        TriangleMesh mesh = new TriangleMesh();
        mesh.getPoints().addAll(10, 10, 10, 20, 20, 0, 0, 20, 0, 10, 20, 20);
        mesh.getTexCoords().addAll(0, 0);
        mesh.getFaces().addAll(0, 0, 2, 0, 1, 0, 0, 0, 1, 0, 3, 0, 0, 0, 3, 0, 2, 0, 1, 0, 3, 0, 2, 0);
        MeshView view = new MeshView(mesh);
        view.setTranslateX(250);
        view.setTranslateY(50);
        view.setTranslateZ(400);
        view.setScaleX(10);
        view.setScaleY(20);
        view.setScaleZ(10);
        PointLight light = new PointLight(Color.RED);
        light.setTranslateX(250);
        light.setTranslateY(-100);
        light.setTranslateZ(250);
        Group root = new Group(view, light);
        root.setRotationAxis(Rotate.Y_AXIS);
        root.setRotate(45);
        System.out.println("mesh view local " + view.getBoundsInLocal());
        System.out.println("mesh view in parent " + view.getBoundsInParent());
        System.out.println("group layout " + root.getLayoutBounds());
        System.out.println("group in parent " + root.getBoundsInParent());
        System.out.println("light in parent " + light.getBoundsInParent());
        System.out.println("group localToParent " + root.getLocalToParentTransform());
        Platform.exit();
    }
}
