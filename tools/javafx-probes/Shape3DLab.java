// SPDX-License-Identifier: MIT
// The defaults and bounds of the 3D shapes of JavaFX 21 and what a TriangleMesh accepts.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.shape.*;
import javafx.scene.transform.Rotate;
import javafx.stage.Stage;

public class Shape3DLab extends Application {
    static void describe(String name, Shape3D s) {
        System.out.println(name + ": material " + s.getMaterial() + " drawMode " + s.getDrawMode() + " cullFace " + s.getCullFace()
            + " bounds " + s.getBoundsInLocal() + " layout " + s.getLayoutBounds() + " typeSelector " + s.getTypeSelector()
            + " styleClass " + s.getStyleClass() + " pickOnBounds " + s.isPickOnBounds() + " depthTest " + s.getDepthTest());
    }

    @Override
    public void start(Stage stage) {
        describe("Box()", new Box());
        describe("Box(100, 50, 20)", new Box(100, 50, 20));
        System.out.println("Box.DEFAULT_SIZE " + Box.DEFAULT_SIZE);
        Sphere sphere = new Sphere();
        describe("Sphere()", sphere);
        System.out.println("Sphere() divisions " + sphere.getDivisions() + " radius " + sphere.getRadius());
        for (int d : new int[] {-1, 0, 1, 2, 3, 5, 7, 64})
            System.out.println("Sphere(50, " + d + ") divisions " + new Sphere(50, d).getDivisions());
        Cylinder cylinder = new Cylinder();
        describe("Cylinder()", cylinder);
        System.out.println("Cylinder() divisions " + cylinder.getDivisions() + " radius " + cylinder.getRadius() + " height " + cylinder.getHeight());
        for (int d : new int[] {-1, 0, 1, 2, 3, 5, 64})
            System.out.println("Cylinder(50, 100, " + d + ") divisions " + new Cylinder(50, 100, d).getDivisions());
        describe("Box(-10, 20, 30)", new Box(-10, 20, 30));
        describe("Sphere(-5)", new Sphere(-5));
        MeshView empty = new MeshView();
        describe("MeshView()", empty);
        System.out.println("MeshView() mesh " + empty.getMesh());
        TriangleMesh mesh = new TriangleMesh();
        System.out.println("TriangleMesh() format " + mesh.getVertexFormat() + " sizes point " + mesh.getPointElementSize() + " normal " + mesh.getNormalElementSize()
            + " texCoord " + mesh.getTexCoordElementSize() + " face " + mesh.getFaceElementSize());
        TriangleMesh withNormals = new TriangleMesh(VertexFormat.POINT_NORMAL_TEXCOORD);
        System.out.println("TriangleMesh(POINT_NORMAL_TEXCOORD) face " + withNormals.getFaceElementSize() + " format " + withNormals.getVertexFormat()
            + " offsets point " + VertexFormat.POINT_NORMAL_TEXCOORD.getPointIndexOffset() + " normal " + VertexFormat.POINT_NORMAL_TEXCOORD.getNormalIndexOffset()
            + " texCoord " + VertexFormat.POINT_NORMAL_TEXCOORD.getTexCoordIndexOffset() + " size " + VertexFormat.POINT_NORMAL_TEXCOORD.getVertexIndexSize());
        System.out.println("POINT_TEXCOORD offsets point " + VertexFormat.POINT_TEXCOORD.getPointIndexOffset() + " normal " + VertexFormat.POINT_TEXCOORD.getNormalIndexOffset()
            + " texCoord " + VertexFormat.POINT_TEXCOORD.getTexCoordIndexOffset() + " size " + VertexFormat.POINT_TEXCOORD.getVertexIndexSize());
        mesh.getPoints().addAll(0, 0, 0, 100, 0, 0, 0, 50, 30);
        mesh.getTexCoords().addAll(0, 0);
        mesh.getFaces().addAll(0, 0, 1, 0, 2, 0);
        MeshView view = new MeshView(mesh);
        describe("MeshView(triangle)", view);
        mesh.getPoints().set(4, -20);
        System.out.println("after a point moved: " + view.getBoundsInLocal());
        mesh.getFaces().addAll(0, 0, 1, 0, 7, 0); // a point that is not there
        System.out.println("with a bad face: " + view.getBoundsInLocal() + " smoothing groups " + mesh.getFaceSmoothingGroups().size());
        TriangleMesh unused = new TriangleMesh();
        unused.getPoints().addAll(-500, -500, -500, 0, 0, 0, 10, 0, 0, 0, 10, 0);
        unused.getTexCoords().addAll(0, 0);
        unused.getFaces().addAll(1, 0, 2, 0, 3, 0);
        describe("MeshView(a point no face uses)", new MeshView(unused));
        Box box = new Box(10, 20, 30);
        box.setTranslateZ(5);
        box.setRotationAxis(Rotate.Y_AXIS);
        box.setRotate(90);
        System.out.println("turned box in parent " + box.getBoundsInParent());
        Group g = new Group(new Box(10, 10, 10));
        System.out.println("group of a box " + g.getBoundsInLocal());
        Platform.exit();
    }
}
