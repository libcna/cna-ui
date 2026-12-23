import javafx.application.*;
import javafx.collections.ListChangeListener;
import javafx.scene.control.*;
import javafx.stage.*;

/**
 * What the list of toggles of a ToggleGroup does when it is changed itself, and what it reports. Every scenario
 * starts with two new groups g and h and three new radio buttons a, b and c.
 */
public class ToggleListLab extends Application {
    static ToggleGroup g, h;
    static RadioButton a, b, c;
    static String name(Object o) { return o == null ? "null" : o == g ? "g" : o == h ? "h" : o == a ? "a" : o == b ? "b" : o == c ? "c" : "?"; }
    static void state() {
        StringBuilder s = new StringBuilder("  g [");
        for (Toggle t : g.getToggles()) s.append(' ').append(name(t));
        s.append(" ] h [");
        for (Toggle t : h.getToggles()) s.append(' ').append(name(t));
        s.append(" ] groups ").append(name(a.getToggleGroup())).append(name(b.getToggleGroup())).append(name(c.getToggleGroup()))
         .append(" selected ").append(a.isSelected() ? "a" : "-").append(b.isSelected() ? "b" : "-").append(c.isSelected() ? "c" : "-")
         .append(" g.selected ").append(name(g.getSelectedToggle())).append(" h.selected ").append(name(h.getSelectedToggle()));
        System.out.println(s);
    }
    static void fresh(String scenario) {
        System.out.println(scenario);
        g = new ToggleGroup(); h = new ToggleGroup();
        a = new RadioButton("a"); b = new RadioButton("b"); c = new RadioButton("c");
        for (ToggleGroup group : new ToggleGroup[] {g, h}) {
            group.getToggles().addListener((ListChangeListener<Toggle>) ch -> {
                StringBuilder s = new StringBuilder("    " + name(group) + " reports");
                while (ch.next()) {
                    if (ch.wasRemoved()) { s.append(" removed"); for (Toggle t : ch.getRemoved()) s.append(' ').append(name(t)); }
                    if (ch.wasAdded()) { s.append(" added"); for (Toggle t : ch.getAddedSubList()) s.append(' ').append(name(t)); }
                }
                System.out.println(s);
            });
            group.selectedToggleProperty().addListener((o, was, now) -> System.out.println("    " + name(group) + ".selected " + name(was) + " -> " + name(now)));
        }
        for (RadioButton t : new RadioButton[] {a, b, c})
            t.selectedProperty().addListener((o, was, now) -> System.out.println("    " + name(t) + ".selected " + was + " -> " + now));
        for (RadioButton t : new RadioButton[] {a, b, c})
            t.toggleGroupProperty().addListener((o, was, now) -> System.out.println("    " + name(t) + ".group " + name(was) + " -> " + name(now)
                    + " (g has it " + g.getToggles().contains(t) + ", h has it " + h.getToggles().contains(t) + ")"));
    }
    static void attempt(String what, Runnable r) {
        System.out.println("  " + what);
        try { r.run(); } catch (RuntimeException e) { System.out.println("    " + e.getClass().getSimpleName() + ": " + e.getMessage()); }
        state();
    }
    public void start(Stage stage) {
        fresh("adding, selecting, removing");
        attempt("g.addAll(a, b, c)", () -> g.getToggles().addAll(a, b, c));
        attempt("b.setSelected(true)", () -> b.setSelected(true));
        attempt("g.remove(b)", () -> g.getToggles().remove(b));
        attempt("c.setSelected(true)", () -> c.setSelected(true));
        attempt("g.clear()", () -> g.getToggles().clear());

        fresh("moving to another group");
        attempt("g.addAll(a, b)", () -> g.getToggles().addAll(a, b));
        attempt("a.setSelected(true)", () -> a.setSelected(true));
        attempt("h.add(a)", () -> h.getToggles().add(a));
        attempt("b.setToggleGroup(h)", () -> b.setToggleGroup(h));

        fresh("selected toggles that join");
        attempt("a.setSelected(true); b.setSelected(true)", () -> { a.setSelected(true); b.setSelected(true); });
        attempt("g.add(a)", () -> g.getToggles().add(a));
        attempt("g.add(b)", () -> g.getToggles().add(b));

        fresh("duplicates");
        attempt("g.addAll(a, b)", () -> g.getToggles().addAll(a, b));
        attempt("g.add(a)", () -> g.getToggles().add(a));
        attempt("g.set(0, a)", () -> g.getToggles().set(0, a));
        attempt("g.set(0, b)", () -> g.getToggles().set(0, b));
        attempt("g.setAll(b, a)", () -> g.getToggles().setAll(b, a));
        attempt("g.setAll(c)", () -> g.getToggles().setAll(c));

        fresh("the same toggle twice in one change");
        attempt("g.addAll(a, a)", () -> g.getToggles().addAll(a, a));

        fresh("replacing");
        attempt("g.addAll(a, b)", () -> g.getToggles().addAll(a, b));
        attempt("a.setSelected(true)", () -> a.setSelected(true));
        attempt("g.set(0, c)", () -> g.getToggles().set(0, c));

        fresh("a selected toggle that leaves by setToggleGroup");
        attempt("g.addAll(a, b)", () -> g.getToggles().addAll(a, b));
        attempt("a.setSelected(true)", () -> a.setSelected(true));
        attempt("a.setToggleGroup(h)", () -> a.setToggleGroup(h));
        attempt("a.setSelected(true)", () -> a.setSelected(true));
        attempt("a.setToggleGroup(null)", () -> a.setToggleGroup(null));

        fresh("the one toggle replaced by itself");
        attempt("g.add(a)", () -> g.getToggles().add(a));
        attempt("g.set(0, a)", () -> g.getToggles().set(0, a));
        attempt("g.setAll(a)", () -> g.getToggles().setAll(a));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
