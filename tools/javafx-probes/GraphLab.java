import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.control.Button;
import javafx.scene.control.TextField;
import javafx.scene.layout.*;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

/** The rules of the scene graph: where a node may be, what a parent tells its children, and where the focus goes. */
public class GraphLab extends Application {
    static StringBuilder log = new StringBuilder();
    static java.util.List<Object[]> steps = new java.util.ArrayList<>();
    /** Every step runs in a frame of its own; what comes with the frames after it stands behind "||". */
    static void step(String name, Runnable action) { steps.add(new Object[] {name, action}); }
    static void run() {
        new javafx.animation.AnimationTimer() {
            int at = 0, wait = 0; String name; String first;
            @Override public void handle(long now) {
                if (name != null && ++wait < 3) return;
                if (name != null) {
                    String later = log.toString().trim();
                    System.out.println(name + ": " + (first.isEmpty() ? "nothing" : first) + (later.isEmpty() ? "" : " || " + later));
                    name = null;
                }
                while (at < steps.size() && ((String) steps.get(at)[0]).startsWith("#")) System.out.println(steps.get(at++)[0]);
                if (at == steps.size()) { stop(); Platform.exit(); return; }
                log.setLength(0);
                try { ((Runnable) steps.get(at)[1]).run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
                name = (String) steps.get(at++)[0]; first = log.toString().trim(); log.setLength(0); wait = 0;
            }
        }.start();
    }
    static String id(Node n) { return n == null ? "null" : n.getId(); }
    static String kids(Parent p) { StringBuilder b = new StringBuilder("["); for (Node n : p.getChildrenUnmodifiable()) b.append(b.length() > 1 ? " " : "").append(id(n)); return b + "]"; }
    static void watch(Node n) {
        String t = n.getId();
        n.parentProperty().addListener((o, a, b) -> log.append(t).append(".parent ").append(id(a)).append("->").append(id(b)).append(' '));
        n.sceneProperty().addListener((o, a, b) -> log.append(t).append(".scene ").append(a == null ? "null" : "set").append("->").append(b == null ? "null" : "set").append(' '));
        n.disabledProperty().addListener((o, a, b) -> log.append(t).append(".disabled=").append(b).append(' '));
        n.focusedProperty().addListener((o, a, b) -> log.append(t).append(".focused=").append(b).append(' '));
    }
    static <T extends Node> T named(T n, String name) { n.setId(name); watch(n); return n; }
    @Override public void start(Stage stage) {
        Pane a = named(new Pane(), "a"), b = named(new Pane(), "b");
        Group g = named(new Group(), "g");
        Rectangle r = named(new Rectangle(10, 10), "r"), s = named(new Rectangle(5, 5), "s");
        Button one = named(new Button("1"), "one"), two = named(new Button("2"), "two"), three = named(new Button("3"), "three");
        TextField field = named(new TextField(), "field");
        VBox root = named(new VBox(a, b, g, one, two, three, field), "root");
        Scene scene = new Scene(root, 300, 300);
        scene.focusOwnerProperty().addListener((o, x, y) -> log.append("owner ").append(id(x)).append("->").append(id(y)).append(' '));
        stage.setScene(scene); stage.show();
        step("focus owner", () -> log.append(id(scene.getFocusOwner())));

        step("# places", null);
        step("add r to a", () -> a.getChildren().add(r));
        step("add r to a again", () -> a.getChildren().add(r));
        step("children of a", () -> log.append(kids(a)));
        step("add r to b", () -> { b.getChildren().add(r); log.append("| a ").append(kids(a)).append(" b ").append(kids(b)); });
        step("add r to the group", () -> { g.getChildren().add(r); log.append("| b ").append(kids(b)).append(" g ").append(kids(g)); });
        step("add a to itself", () -> a.getChildren().add(a));
        step("add root to a", () -> a.getChildren().add(root));
        step("add b to a, a to b", () -> { a.getChildren().add(b); log.append("| "); b.getChildren().add(a); });
        step("children", () -> log.append("root ").append(kids(root)).append(" a ").append(kids(a)).append(" b ").append(kids(b)));
        step("b back to the root", () -> root.getChildren().add(1, b));
        step("setAll with a duplicate", () -> a.getChildren().setAll(s, s));
        step("children of a after it", () -> log.append(kids(a)));
        step("add null", () -> a.getChildren().add(null));
        step("clip r with s", () -> { a.getChildren().setAll(s); log.setLength(0); r.setClip(s); log.append("| a ").append(kids(a)).append(" clip ").append(id(r.getClip())).append(" parent of s ").append(id(s.getParent())); });
        step("clip r with itself", () -> r.setClip(r));
        step("s as clip of two", () -> { a.getChildren().clear(); log.setLength(0); r.setClip(s); log.append("| "); one.setClip(s); log.append("| r ").append(id(r.getClip())).append(" one ").append(id(one.getClip())); });
        step("add a clip to a parent", () -> { a.getChildren().add(s); log.append("| ").append(kids(a)).append(" clip of r ").append(id(r.getClip())); });
        step("clear clips", () -> { r.setClip(null); one.setClip(null); a.getChildren().clear(); });
        step("root of another scene", () -> { Pane other = named(new Pane(), "other"); Scene second = new Scene(other); log.setLength(0); a.getChildren().add(other); log.append("| root of second ").append(id(second.getRoot())); a.getChildren().clear(); });
        step("a child as the root of a scene", () -> { Scene second = new Scene(new Pane()); log.setLength(0); second.setRoot(b); log.append("| root ").append(kids(root)).append(" second ").append(id(second.getRoot())); });
        step("children of the root", () -> log.append(kids(root)));
        step("scene root to null", () -> { Scene lone = new Scene(new Pane()); lone.setRoot(null); });
        step("toFront, toBack", () -> { one.toBack(); log.append(kids(root)).append(' '); one.toFront(); log.append(kids(root)).append(' '); root.getChildren().remove(one); root.getChildren().add(2, one); log.append(kids(root)); });
        step("toFront of the last", () -> three.getParent().getChildrenUnmodifiable().get(root.getChildren().size() - 1).toFront());

        step("# disabled", null);
        step("disable the root", () -> root.setDisable(true));
        step("states", () -> log.append("root ").append(root.isDisable()).append('/').append(root.isDisabled()).append(" one ").append(one.isDisable()).append('/').append(one.isDisabled()).append(" owner ").append(id(scene.getFocusOwner())));
        step("disable one under a disabled root", () -> one.setDisable(true));
        step("enable the root", () -> root.setDisable(false));
        step("enable one", () -> one.setDisable(false));
        step("add a node to a disabled parent", () -> { a.setDisable(true); log.setLength(0); a.getChildren().add(r); log.append("| r ").append(r.isDisabled()); a.getChildren().clear(); log.append(" then ").append(r.isDisabled()); a.setDisable(false); });

        step("# focus", null);
        step("request one", () -> one.requestFocus());
        step("request one again", () -> one.requestFocus());
        step("request two", () -> two.requestFocus());
        step("disable the focused", () -> two.setDisable(true));
        step("enable it", () -> two.setDisable(false));
        step("request a disabled node", () -> { three.setDisable(true); log.setLength(0); three.requestFocus(); three.setDisable(false); });
        step("request an invisible node", () -> { three.setVisible(false); log.setLength(0); three.requestFocus(); three.setVisible(true); });
        step("request a node that is not traversable", () -> { three.setFocusTraversable(false); log.setLength(0); three.requestFocus(); three.setFocusTraversable(true); });
        step("request a shape", () -> { a.getChildren().add(r); log.setLength(0); r.requestFocus(); });
        step("request a pane", () -> a.requestFocus());
        step("hide the focused", () -> { two.requestFocus(); log.setLength(0); two.setVisible(false); });
        step("show it", () -> two.setVisible(true));
        step("remove the focused", () -> { two.requestFocus(); log.setLength(0); root.getChildren().remove(two); });
        step("states", () -> log.append("two focused ").append(two.isFocused()).append(" owner ").append(id(scene.getFocusOwner())));
        step("add it again", () -> root.getChildren().add(two));
        step("request before the scene", () -> { Button lone = named(new Button("l"), "lone"); lone.requestFocus(); log.append("| "); root.getChildren().add(lone); log.append("| owner ").append(id(scene.getFocusOwner())); });
        step("disable the parent of the focused", () -> { field.requestFocus(); log.setLength(0); root.setDisable(true); });
        step("enable the parent", () -> root.setDisable(false));
        step("focus within", () -> { field.requestFocus(); log.setLength(0); log.append("field ").append(field.isFocusWithin()).append(" root ").append(root.isFocusWithin()).append(" one ").append(one.isFocusWithin()).append(" visible ").append(field.isFocusVisible()); });
        step("hide the window", () -> stage.hide());
        step("states hidden", () -> log.append("owner ").append(id(scene.getFocusOwner())).append(" field focused ").append(field.isFocused()));
        step("show the window", () -> stage.show());
        step("states shown", () -> log.append("owner ").append(id(scene.getFocusOwner())).append(" field focused ").append(field.isFocused()));
        run();
    }
    public static void main(String[] x) { launch(x); }
}
