// SPDX-License-Identifier: MIT
// The 3D properties of nodes: translateZ, scaleZ, rotationAxis and depthTest; the local-to-parent and local-to-scene
// transforms they make, the bounds in parent with depth, and the conversions of points with z.
import javafx.geometry.Point3D;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.shape.Rectangle;
import javafx.scene.transform.Rotate;
import javafx.scene.transform.Transform;

public class Node3DLab {
    static String m(Transform t) {
        return "[" + t.getMxx() + ", " + t.getMxy() + ", " + t.getMxz() + ", " + t.getTx() + "; " + t.getMyx() + ", " + t.getMyy() + ", " + t.getMyz() + ", " + t.getTy() + "; "
            + t.getMzx() + ", " + t.getMzy() + ", " + t.getMzz() + ", " + t.getTz() + "]";
    }

    public static void main(String[] args) {
        Rectangle r = new Rectangle(10, 20, 100, 50);
        System.out.println("defaults: translateZ " + r.getTranslateZ() + " scaleZ " + r.getScaleZ() + " rotationAxis " + r.getRotationAxis() + " depthTest " + r.getDepthTest());
        r.setRotationAxis(Rotate.Y_AXIS);
        r.setRotate(30);
        r.setTranslateZ(40);
        r.setScaleZ(2);
        r.setScaleX(1.5);
        System.out.println("local to parent " + m(r.getLocalToParentTransform()));
        System.out.println("bounds in parent " + r.getBoundsInParent());
        Group inner = new Group(r);
        inner.setTranslateZ(-5);
        inner.setRotationAxis(new Point3D(1, 0, 0));
        inner.setRotate(20);
        Group root = new Group(inner);

        System.out.println("inner bounds in local " + inner.getBoundsInLocal());
        System.out.println("inner bounds in parent " + inner.getBoundsInParent());
        System.out.println("local to scene " + m(r.getLocalToSceneTransform()));
        System.out.println("localToScene(0,0,0) " + r.localToScene(0, 0, 0) + " localToScene(Point3D 10,20,5) " + r.localToScene(new Point3D(10, 20, 5)));
        System.out.println("localToScene(10,20) " + r.localToScene(10, 20));
        System.out.println("sceneToLocal(back) " + r.sceneToLocal(r.localToScene(10, 20, 5)));
        System.out.println("localToParent(1,2,3) " + r.localToParent(1, 2, 3) + " parentToLocal " + r.parentToLocal(r.localToParent(1, 2, 3)));
        System.out.println("sceneToLocal(10,20) 2D " + r.sceneToLocal(10, 20));
        System.out.println("localToScene(bounds) " + r.localToScene(r.getBoundsInLocal()));
        System.out.println("sceneToLocal(bounds) " + r.sceneToLocal(new javafx.geometry.BoundingBox(0, 0, 0, 10, 10, 10)));
        System.out.println("localToParent(bounds) " + r.localToParent(r.getBoundsInLocal()) + " parentToLocal(bounds) " + r.parentToLocal(new javafx.geometry.BoundingBox(0, 0, 0, 10, 10, 10)));
        Rectangle styled = new Rectangle(10, 10);
        Group holder = new Group(styled);
        styled.setStyle("-fx-translate-z: 12; -fx-scale-z: 3;");
        styled.applyCss();
        System.out.println("css: translateZ " + styled.getTranslateZ() + " scaleZ " + styled.getScaleZ());
        Rectangle plain = new Rectangle(0, 0, 10, 10);
        plain.setTranslateZ(7);
        System.out.println("translateZ only: bounds in parent " + plain.getBoundsInParent() + " local to parent " + m(plain.getLocalToParentTransform()));
        Rectangle tilted = new Rectangle(0, 0, 100, 100);
        tilted.setRotationAxis(Rotate.X_AXIS);
        tilted.setRotate(90);
        System.out.println("rotated 90 about x: bounds in parent " + tilted.getBoundsInParent());
        Rectangle zeroAxis = new Rectangle(0, 0, 100, 100);
        zeroAxis.setRotationAxis(new Point3D(0, 0, 0));
        zeroAxis.setRotate(45);
        System.out.println("rotate 45 about no axis: " + m(zeroAxis.getLocalToParentTransform()));
        Group g = new Group(plain, tilted);
        System.out.println("group of them: bounds in local " + g.getBoundsInLocal() + " layout " + g.getLayoutBounds());
        System.out.println("rectangle with z translate: contains(5,5) in parent? " + plain.getBoundsInParent().contains(5, 5));
    }
}
