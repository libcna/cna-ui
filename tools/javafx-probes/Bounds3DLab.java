// SPDX-License-Identifier: MIT
// How the 2D queries of Bounds treat a box that lies elsewhere in z, how two boxes join and cut, and the empty bounds
// of a Group.
import javafx.geometry.BoundingBox;
import javafx.geometry.Bounds;
import javafx.geometry.Point2D;
import javafx.geometry.Point3D;
import javafx.scene.Group;

public class Bounds3DLab {
    public static void main(String[] args) {
        Bounds deep = new BoundingBox(0, 0, 5, 10, 10, 1);
        Bounds flat = new BoundingBox(2, 2, 3, 3);
        System.out.println("deep " + deep + " empty " + deep.isEmpty());
        System.out.println("contains(1,1) " + deep.contains(1, 1) + " contains(Point2D) " + deep.contains(new Point2D(1, 1)) + " contains(1,1,0) " + deep.contains(1, 1, 0)
            + " contains(1,1,5.5) " + deep.contains(1, 1, 5.5) + " contains(Point3D 1,1,6) " + deep.contains(new Point3D(1, 1, 6)));
        System.out.println("contains(flat) " + deep.contains(flat) + " contains(2,2,3,3) " + deep.contains(2, 2, 3, 3) + " contains(2,2,5,3,3,1) " + deep.contains(2, 2, 5, 3, 3, 1));
        System.out.println("intersects(flat) " + deep.intersects(flat) + " intersects(2,2,3,3) " + deep.intersects(2, 2, 3, 3) + " intersects(2,2,5.5,3,3,0) "
            + deep.intersects(2, 2, 5.5, 3, 3, 0) + " intersects(2,2,7,3,3,1) " + deep.intersects(2, 2, 7, 3, 3, 1));
        System.out.println("flat contains(1,1,0) " + new BoundingBox(0, 0, 10, 10).contains(1, 1, 0) + " flat contains(1,1,1) " + new BoundingBox(0, 0, 10, 10).contains(1, 1, 1));
        System.out.println("empty group " + new Group().getBoundsInLocal() + " empty " + new Group().getBoundsInLocal().isEmpty());
        System.out.println("negative depth " + new BoundingBox(0, 0, 0, 1, 1, -1).isEmpty() + " zero size " + new BoundingBox(0, 0, 0, 0, 0, 0).isEmpty());
        System.out.println("centers " + deep.getCenterX() + " " + deep.getCenterY() + " " + deep.getCenterZ() + " maxZ " + deep.getMaxZ());
        System.out.println("equal " + new BoundingBox(0, 0, 1, 1).equals(new BoundingBox(0, 0, 0, 1, 1, 0)) + " hash " + (new BoundingBox(0, 0, 1, 1).hashCode() == new BoundingBox(0, 0, 0, 1, 1, 0).hashCode()));
    }
}
