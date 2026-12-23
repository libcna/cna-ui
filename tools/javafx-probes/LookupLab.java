import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.shape.Rectangle;
import javafx.scene.text.Text;
import javafx.stage.Stage;
import java.util.*;

/** What lookup() and lookupAll() find for selectors of many kinds. */
public class LookupLab extends Application {
    static String name(Node n) {
        if (n == null) return "null";
        String type = n.getClass().getSimpleName();
        if (n.getId() != null) return type + "#" + n.getId();
        if (n instanceof Labeled l && l.getText() != null && !l.getText().isEmpty()) return type + "'" + l.getText() + "'";
        if (n instanceof Text t) return type + "'" + t.getText() + "'";
        return type + n.getStyleClass();
    }
    static String names(Collection<Node> all) {
        List<String> list = new ArrayList<>();
        for (Node n : all) list.add(name(n));
        return list.toString();
    }
    @Override public void start(Stage stage) {
        Button ok = new Button("OK"); ok.setId("ok"); ok.getStyleClass().add("primary");
        Button cancel = new Button("Cancel"); cancel.getStyleClass().addAll("secondary", "wide");
        Label title = new Label("Title"); title.setId("title");
        CheckBox check = new CheckBox("Check"); check.setSelected(true);
        TextField field = new TextField("text"); field.setId("field"); field.setDisable(true);
        HBox buttons = new HBox(ok, cancel); buttons.setId("buttons"); buttons.getStyleClass().add("bar");
        Rectangle rect = new Rectangle(10, 10); rect.setId("rect"); rect.getStyleClass().add("shape");
        Group group = new Group(rect, new Text("in group")); group.getStyleClass().add("holder");
        VBox inner = new VBox(new Label("Deep"), check); inner.getStyleClass().addAll("bar", "inner");
        ListView<String> list = new ListView<>(); list.getItems().addAll("a", "b"); list.setId("list"); list.setPrefHeight(80);
        VBox root = new VBox(title, buttons, field, group, inner, list); root.setId("root");
        Label detached = new Label("Detached"); detached.setId("detached");
        Scene scene = new Scene(root, 300, 400);
        stage.setScene(scene);
        stage.show();
        root.applyCss(); root.layout();
        String[] selectors = {"#ok", "#nothing", ".button", ".primary", ".secondary.wide", ".wide.secondary", ".bar", ".bar .button", ".bar > .button", "#root > .button", "#root .button", "VBox", "HBox", "Button",
            "Button.primary", "Label", "Text", ".label", ".text", "#buttons Button", "#buttons > #ok", ".bar .label", ".inner > .label", ".check-box", ".check-box:selected", ".check-box:hover", ":selected", ":disabled",
            ".text-field:disabled", "#field", "*", ".holder > *", "Group", "Rectangle", ".shape", "#rect", ".list-view", ".list-cell", ".list-view .list-cell", "#list .text", ".root", "#root", ".button, .label", " .button ",
            ".BUTTON", "button", "#OK", ".bar  >  .button", ".bar>.button", "#buttons.bar", "HBox#buttons", "HBox.bar#buttons", ".bar .button .text", "VBox > HBox > Button", "#title .text", ".box", "", ".", "#", ">", ".a..b", "#ok#ok"};
        System.out.println("# root.lookup / lookupAll / scene.lookup");
        for (String s : selectors) {
            String one, all, sc;
            try { one = name(root.lookup(s)); } catch (Exception e) { one = e.getClass().getSimpleName(); }
            try { all = names(root.lookupAll(s)); } catch (Exception e) { all = e.getClass().getSimpleName(); }
            try { sc = name(scene.lookup(s)); } catch (Exception e) { sc = e.getClass().getSimpleName(); }
            System.out.println("'" + s + "': " + one + " | " + all.length() + " " + (all.length() > 260 ? all.substring(0, 260) + "..." : all) + " | " + sc);
        }
        System.out.println("# elsewhere");
        System.out.println("buttons.lookup(.button): " + name(buttons.lookup(".button")) + " all " + names(buttons.lookupAll(".button")));
        System.out.println("buttons.lookup(.bar): " + name(buttons.lookup(".bar")) + " all " + names(buttons.lookupAll(".bar")));
        System.out.println("buttons.lookup(#root): " + name(buttons.lookup("#root")) + " buttons.lookup(#title): " + name(buttons.lookup("#title")));
        System.out.println("ok.lookup(#ok): " + name(ok.lookup("#ok")) + " ok.lookup(.button): " + name(ok.lookup(".button")) + " ok.lookup(.text): " + name(ok.lookup(".text")) + " ok.lookupAll(*): " + names(ok.lookupAll("*")));
        System.out.println("rect.lookup(#rect): " + name(rect.lookup("#rect")) + " rect.lookup(.shape): " + name(rect.lookup(".shape")) + " rect.lookup(Rectangle): " + name(rect.lookup("Rectangle")) + " rect.lookupAll(.x): " + names(rect.lookupAll(".x")));
        System.out.println("detached.lookup(#detached): " + name(detached.lookup("#detached")) + " detached.lookup(.label): " + name(detached.lookup(".label")) + " detached.lookup(.text): " + name(detached.lookup(".text")));
        System.out.println("lookup(null): " + tryIt(() -> name(root.lookup(null))) + " lookupAll(null): " + tryIt(() -> names(root.lookupAll(null))));
        System.out.println("type selectors: " + root.getTypeSelector() + " " + ok.getTypeSelector() + " " + rect.getTypeSelector() + " " + group.getTypeSelector() + " " + list.getTypeSelector() + " " + new Text().getTypeSelector() + " " + new Region().getTypeSelector() + " " + new Pane().getTypeSelector() + " " + new StackPane() { }.getTypeSelector());
        System.out.println("pseudo classes: check " + check.getPseudoClassStates() + " field " + field.getPseudoClassStates() + " ok " + ok.getPseudoClassStates() + " root " + root.getPseudoClassStates());
        System.out.println("style classes: " + ok.getStyleClass() + " " + root.getStyleClass() + " " + rect.getStyleClass() + " " + list.getStyleClass() + " " + new Text().getStyleClass() + " " + new Group().getStyleClass() + " " + new Pane().getStyleClass() + " " + new Region().getStyleClass() + " " + new ImageHolder().view.getStyleClass());
        System.out.println("toString: " + ok.toString().replaceAll("@[0-9a-f]+", "@X") + " | " + root.toString().replaceAll("@[0-9a-f]+", "@X") + " | " + rect.toString().replaceAll("@[0-9a-f]+", "@X") + " | " + new Label("x").toString().replaceAll("@[0-9a-f]+", "@X") + " | " + new Pane().toString().replaceAll("@[0-9a-f]+", "@X") + " | " + new Text("t").toString().replaceAll("@[0-9a-f]+", "@X") + " | " + group.toString().replaceAll("@[0-9a-f]+", "@X"));
        Platform.exit();
    }
    static class ImageHolder { javafx.scene.image.ImageView view = new javafx.scene.image.ImageView(); }
    interface Thrower { Object get() throws Exception; }
    static String tryIt(Thrower s) { try { return String.valueOf(s.get()); } catch (Exception e) { return e.getClass().getSimpleName(); } }
    public static void main(String[] a) { launch(a); }
}
