import javafx.application.*;
import javafx.beans.property.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;

/** What a Scene does with a root that is null, the root of another scene or a child elsewhere, and what a parent does
 *  with the root of a scene as a new child: the exception, and the state afterwards. */
public class SceneRootLab extends Application {
    static String name(Object o) { return o == null ? "null" : o == a ? "a" : o == b ? "b" : o == c ? "c" : o == x ? "x" : o == y ? "y" : o.getClass().getSimpleName(); }
    static Group a, b, c;
    static Scene x, y;
    static void state(String step) {
        System.out.println("  " + step + ": x.root " + name(x.getRoot()) + ", y.root " + name(y == null ? null : y.getRoot()) + ", a.scene " + name(a.getScene()) + ", a.parent " + name(a.getParent())
            + ", b.scene " + name(b.getScene()) + ", b.parent " + name(b.getParent()) + ", c.scene " + name(c.getScene()) + ", c.parent " + name(c.getParent())
            + ", root style a " + a.getStyleClass().contains("root") + " b " + b.getStyleClass().contains("root"));
    }
    static void attempt(String what, Runnable r) {
        System.out.println(what);
        try { r.run(); System.out.println("  no exception"); }
        catch (RuntimeException e) { System.out.println("  " + e.getClass().getSimpleName() + ": " + e.getMessage()); }
    }
    static void fresh() { a = new Group(); b = new Group(); c = new Group(); x = new Scene(a); y = new Scene(b); }
    public void start(Stage stage) {
        a = new Group(); b = new Group(); c = new Group();
        attempt("new Scene(null)", () -> new Scene(null));
        attempt("new Scene(null, 100, 100)", () -> new Scene(null, 100, 100));
        fresh();
        attempt("x.setRoot(null)", () -> x.setRoot(null)); state("after");
        fresh();
        attempt("x.setRoot(b), b the root of y", () -> x.setRoot(b)); state("after");
        fresh();
        attempt("new Scene(b), b the root of y", () -> new Scene(b)); state("after");
        fresh();
        a.getChildren().add(c);
        attempt("y.setRoot(c), c a child of a", () -> y.setRoot(c)); state("after");
        fresh();
        attempt("b.getChildren().add(a), a the root of x", () -> b.getChildren().add(a)); state("after");
        fresh();
        attempt("c.getChildren().add(a), a the root of x, c in no scene", () -> c.getChildren().add(a)); state("after");
        fresh();
        ObjectProperty<Parent> source = new SimpleObjectProperty<>(a);
        x.rootProperty().bind(source);
        attempt("bound root, source set to b, the root of y", () -> source.set(b));
        System.out.println("  bound " + x.rootProperty().isBound()); state("after");
        fresh();
        ObjectProperty<Parent> nothing = new SimpleObjectProperty<>(a);
        x.rootProperty().bind(nothing);
        attempt("bound root, source set to null", () -> nothing.set(null));
        System.out.println("  bound " + x.rootProperty().isBound()); state("after");
        attempt("then x.getRoot()", () -> System.out.println("  root " + name(x.getRoot())));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
