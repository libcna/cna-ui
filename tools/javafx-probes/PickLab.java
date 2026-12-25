// SPDX-License-Identifier: MIT
// What JavaFX 21 picks in 3D (run with PRISM=es2): clicks by its Robot on the two squares of the book's
// DepthTestCheck where they overlap, with and without a depth buffer; on a Box, a Sphere and a MeshView through a
// perspective camera, printing the PickResult.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Point2D;
import javafx.scene.*;
import javafx.scene.input.MouseButton;
import javafx.scene.input.MouseEvent;
import javafx.scene.input.PickResult;
import javafx.scene.paint.Color;
import javafx.scene.robot.Robot;
import javafx.scene.shape.*;
import javafx.stage.Stage;
import java.util.ArrayList;
import java.util.List;

public class PickLab extends Application {
    final List<Runnable> steps = new ArrayList<>();
    Stage stage;
    Robot robot;

    void next() {
        if (steps.isEmpty()) { Platform.exit(); return; }
        Runnable r = steps.remove(0);
        new Thread(() -> { try { Thread.sleep(700); } catch (InterruptedException e) { } Platform.runLater(r); }).start();
    }

    void clickAt(Scene scene, double x, double y, String what) {
        scene.setOnMousePressed(e -> {
            PickResult p = e.getPickResult();
            System.out.println(what + ": node " + (p.getIntersectedNode() == null ? "null" : p.getIntersectedNode().getClass().getSimpleName() + " " + p.getIntersectedNode().getId())
                + " point " + p.getIntersectedPoint() + " distance " + p.getIntersectedDistance() + " face " + p.getIntersectedFace() + " texCoord " + p.getIntersectedTexCoord()
                + " normal " + p.getIntersectedNormal() + " target " + (e.getTarget() instanceof Node n ? n.getId() : "scene") + " x " + e.getX() + " y " + e.getY() + " z " + e.getZ()
                + " sceneX " + e.getSceneX() + " sceneY " + e.getSceneY());
            next();
        });
        Point2D screen = new Point2D(stage.getX() + scene.getX() + x, stage.getY() + scene.getY() + y);
        robot.mouseMove(screen);
        robot.mousePress(MouseButton.PRIMARY);
        robot.mouseRelease(MouseButton.PRIMARY);
    }

    Scene squares(boolean depth, boolean addRedFirst) {
        Rectangle red = new Rectangle(100, 100, Color.RED);
        red.setId("red");
        red.setTranslateX(100);
        red.setTranslateY(100);
        red.setTranslateZ(400);
        Rectangle green = new Rectangle(100, 100, Color.GREEN);
        green.setId("green");
        green.setTranslateX(150);
        green.setTranslateY(150);
        green.setTranslateZ(300);
        Group g = addRedFirst ? new Group(red, green) : new Group(green, red);
        g.setId("group");
        Scene scene = new Scene(g, 400, 400, depth);
        scene.setCamera(new PerspectiveCamera());
        return scene;
    }

    @Override
    public void start(Stage stage) {
        this.stage = stage;
        robot = new Robot();
        for (boolean depth : new boolean[] {true, false})
            for (boolean redFirst : new boolean[] {false, true}) {
                String what = "squares depth " + depth + (redFirst ? " red added first" : " green added first") + " at 200,200";
                steps.add(() -> { Scene s = squares(depth, redFirst); stage.setScene(s); next(); });
                steps.add(() -> clickAt(stage.getScene(), 200, 200, what));
            }
        steps.add(() -> {
            Box box = new Box(100, 100, 100);
            box.setId("box");
            box.setTranslateX(150);
            box.setTranslateY(150);
            box.setRotationAxis(new javafx.geometry.Point3D(1, 1, 0));
            box.setRotate(30);
            box.setOnMousePressed(e -> System.out.println("  at the box itself: x " + e.getX() + " y " + e.getY() + " z " + e.getZ() + " sceneX " + e.getSceneX() + " sceneY " + e.getSceneY()));
            Sphere sphere = new Sphere(60);
            sphere.setId("sphere");
            sphere.setTranslateX(300);
            sphere.setTranslateY(150);
            sphere.setTranslateZ(100);
            TriangleMesh mesh = new TriangleMesh();
            mesh.getPoints().addAll(0, 0, 0, 0, 100, 0, 100, 0, 50);
            mesh.getTexCoords().addAll(0, 0, 0, 1, 1, 0);
            mesh.getFaces().addAll(0, 0, 1, 1, 2, 2);
            MeshView view = new MeshView(mesh);
            view.setId("mesh");
            view.setTranslateX(40);
            view.setTranslateY(250);
            view.setCullFace(CullFace.NONE);
            Group g = new Group(box, sphere, view);
            g.setId("group");
            Scene s = new Scene(g, 400, 400, true);
            s.setCamera(new PerspectiveCamera());
            stage.setScene(s);
            next();
        });
        int[][] points = {{150, 150}, {130, 170}, {300, 150}, {320, 130}, {60, 270}, {10, 10}};
        for (int[] p : points) steps.add(() -> clickAt(stage.getScene(), p[0], p[1], "shapes at " + p[0] + "," + p[1]));
        steps.add(() -> {
            Cylinder cylinder = new Cylinder(60, 120);
            cylinder.setId("cylinder");
            cylinder.setTranslateX(200);
            cylinder.setTranslateY(200);
            cylinder.setRotationAxis(javafx.geometry.Point3D.ZERO.add(1, 0, 0));
            cylinder.setRotate(-30); // its top end turned towards the camera
            Group g = new Group(cylinder);
            g.setId("group");
            Scene s = new Scene(g, 400, 400, true);
            s.setCamera(new PerspectiveCamera());
            stage.setScene(s);
            next();
        });
        int[][] onCylinder = {{200, 200}, {250, 210}, {157, 220}, {200, 150}, {230, 140}};
        for (int[] p : onCylinder) steps.add(() -> clickAt(stage.getScene(), p[0], p[1], "cylinder at " + p[0] + "," + p[1]));
        steps.add(() -> {
            Cylinder cylinder = (Cylinder) ((Group) stage.getScene().getRoot()).getChildren().get(0);
            cylinder.setRotate(90); // its -y end towards the camera
            next();
        });
        int[][] onEnd = {{200, 200}, {230, 180}, {170, 225}};
        for (int[] p : onEnd) steps.add(() -> clickAt(stage.getScene(), p[0], p[1], "cylinder end at " + p[0] + "," + p[1]));
        stage.setScene(new Scene(new Group(), 400, 400));
        stage.show();
        next();
    }
}
