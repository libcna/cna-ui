import javafx.application.Application;
import javafx.application.Platform;
import javafx.css.PseudoClass;
import javafx.geometry.Insets;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class CssLab extends Application {
    static String color(javafx.scene.paint.Paint paint) {
        if (!(paint instanceof Color c)) return String.valueOf(paint);
        return String.format("#%02x%02x%02x%s", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255), c.getOpacity() < 1 ? String.format("/%.2f", c.getOpacity()) : "");
    }
    static String bg(Region r) { return r.getBackground() == null || r.getBackground().getFills().isEmpty() ? "none" : color(r.getBackground().getFills().get(0).getFill()); }
    static String f(double v) { return String.valueOf(Math.round(v * 100) / 100.0).replaceAll("\\.0$", ""); }
    static void say(String name, String value) { System.out.println(name + ": " + value); }
    @Override
    public void start(Stage stage) {
        String css = String.join("\n",
            ".root { -my-color: #102030; -fx-font-size: 20px; }",
            ".box { -fx-background-color: red; -fx-padding: 1 2 3 4; }",
            ".box.special { -fx-background-color: green; }",
            "#one { -fx-background-color: blue; }",
            ".outer .box { -fx-padding: 5; }",
            ".outer > .box { -fx-padding: 6; }",
            "Pane.box { -fx-padding: 7; }",
            ".box:hover { -fx-background-color: yellow; }",
            ".box:custom { -fx-background-color: -my-color; }",
            ".later { -fx-background-color: #010101; }",
            ".earlier { -fx-background-color: #020202; }",
            ".label { -fx-text-fill: -my-color; }",
            ".derived { -fx-background-color: derive(#808080, 50%); }",
            ".ladder { -fx-background-color: ladder(#202020, white 49%, black 50%); }",
            ".em { -fx-padding: 0.5em; -fx-font-size: 2em; }",
            ".opacity { -fx-opacity: 0.25; -fx-rotate: 30; -fx-translate-x: 7; }",
            ".rect { -fx-fill: lime; -fx-stroke: navy; -fx-stroke-width: 3; }",
            ".important { -fx-background-color: purple !important; }",
            ".inner-text { -fx-font-weight: bold; }",
            ".parent-font { -fx-font-size: 30px; -fx-font-family: 'Monospaced'; }",
            ".radius { -fx-background-radius: 4 8; -fx-background-insets: 1 2; -fx-border-color: red blue; -fx-border-width: 1 2 3 4; }",
            ".filled { -fx-background-color: white, black; -fx-background-radius: 4 8, 2; -fx-background-insets: 1 2, 3; }",
            ".size { -fx-pref-width: 123; -fx-min-height: 45; -fx-max-width: 200; }",
            ".unknown-value { -fx-padding: none; -fx-background-color: notacolor; }",
            ".a .b .c { -fx-padding: 8; }",
            ".c { -fx-padding: 9; }",
            "* { -fx-opacity: 1; }");
        Pane plain = new Pane(); plain.getStyleClass().add("box");
        Pane special = new Pane(); special.getStyleClass().addAll("box", "special");
        Pane one = new Pane(); one.getStyleClass().addAll("box", "special"); one.setId("one");
        Pane inline = new Pane(); inline.getStyleClass().add("box"); inline.setId("one"); inline.setStyle("-fx-background-color: #abcdef; -fx-padding: 11;");
        Pane set = new Pane(); set.getStyleClass().add("box"); set.setPadding(new Insets(13)); set.setBackground(new Background(new BackgroundFill(Color.WHITE, null, null)));
        StackPane stack = new StackPane(); stack.getStyleClass().add("box");
        Pane inOuter = new Pane(); inOuter.getStyleClass().add("box");
        Pane deep = new Pane(); deep.getStyleClass().add("box");
        VBox middle = new VBox(deep);
        VBox outer = new VBox(inOuter, middle); outer.getStyleClass().add("outer");
        Pane custom = new Pane(); custom.getStyleClass().add("box"); custom.pseudoClassStateChanged(PseudoClass.getPseudoClass("custom"), true);
        Pane order1 = new Pane(); order1.getStyleClass().addAll("later", "earlier");
        Pane order2 = new Pane(); order2.getStyleClass().addAll("earlier", "later");
        Label label = new Label("text");
        Pane derived = new Pane(); derived.getStyleClass().add("derived");
        Pane ladder = new Pane(); ladder.getStyleClass().add("ladder");
        Label em = new Label("em"); em.getStyleClass().add("em");
        Pane opacity = new Pane(); opacity.getStyleClass().add("opacity");
        Rectangle rect = new Rectangle(10, 10); rect.getStyleClass().add("rect");
        Pane important = new Pane(); important.getStyleClass().add("important"); important.setStyle("-fx-background-color: orange;");
        Text text = new Text("t"); text.getStyleClass().add("inner-text");
        Label child = new Label("child");
        VBox fontParent = new VBox(child, text); fontParent.getStyleClass().add("parent-font");
        Pane radius = new Pane(); radius.getStyleClass().add("radius");
        Pane size = new Pane(); size.getStyleClass().add("size");
        Pane filled = new Pane(); filled.getStyleClass().add("filled");
        Pane unknown = new Pane(); unknown.getStyleClass().add("unknown-value");
        Pane c = new Pane(); c.getStyleClass().add("c");
        VBox b = new VBox(c); b.getStyleClass().add("b");
        VBox a = new VBox(b); a.getStyleClass().add("a");
        VBox root = new VBox(plain, special, one, inline, set, stack, outer, custom, order1, order2, label, derived, ladder, em, opacity, rect, important, fontParent, radius, size, unknown, a, filled);
        Scene scene = new Scene(root, 300, 600);
        scene.getStylesheets().add("data:text/css," + css.replace("%", "%25").replace("\n", " ").replace("#", "%23").replace(" ", "%20").replace("'", "%27"));
        stage.setScene(scene);
        stage.show();
        Platform.runLater(() -> {
            say("class", bg(plain) + " padding " + plain.getPadding().getTop() + "," + plain.getPadding().getRight() + "," + plain.getPadding().getBottom() + "," + plain.getPadding().getLeft());
            say("two classes", bg(special));
            say("id", bg(one));
            say("inline style", bg(inline) + " padding " + inline.getPadding().getTop());
            say("set by the program", bg(set) + " padding " + set.getPadding().getTop());
            say("another type with the class", "padding " + stack.getPadding().getTop());
            say("child of outer", "padding " + inOuter.getPadding().getTop());
            say("descendant of outer", "padding " + deep.getPadding().getTop());
            say("custom pseudo class", bg(custom));
            say("order of classes later,earlier", bg(order1) + " and earlier,later " + bg(order2));
            say("looked-up color in a label", color(label.getTextFill()) + " font " + f(label.getFont().getSize()));
            say("derive", bg(derived));
            say("ladder", bg(ladder));
            say("em", "padding " + f(em.getPadding().getTop()) + " font " + f(em.getFont().getSize()));
            say("opacity", f(opacity.getOpacity()) + " rotate " + f(opacity.getRotate()) + " translate " + f(opacity.getTranslateX()));
            say("shape", color(rect.getFill()) + " " + color(rect.getStroke()) + " " + f(rect.getStrokeWidth()));
            say("important against inline", bg(important));
            say("font from the parent", "label " + f(child.getFont().getSize()) + " " + child.getFont().getFamily() + ", text " + f(text.getFont().getSize()) + " " + text.getFont().getStyle());
            say("radius", radius.getBackground() == null ? "no background" : f(radius.getBackground().getFills().get(0).getRadii().getTopLeftHorizontalRadius()));
            say("border", radius.getBorder() == null ? "no border" : color(radius.getBorder().getStrokes().get(0).getTopStroke()) + "," + color(radius.getBorder().getStrokes().get(0).getRightStroke()) + "," + color(radius.getBorder().getStrokes().get(0).getBottomStroke()) + " widths " + radius.getBorder().getStrokes().get(0).getWidths().getTop() + "," + radius.getBorder().getStrokes().get(0).getWidths().getLeft() + " insets " + radius.getInsets().getTop() + "," + radius.getInsets().getLeft());
            say("two fills", filled.getBackground().getFills().size() + ": " + bg(filled) + " radius " + f(filled.getBackground().getFills().get(0).getRadii().getTopLeftHorizontalRadius()) + "," + f(filled.getBackground().getFills().get(0).getRadii().getTopRightHorizontalRadius()) + " insets " + filled.getBackground().getFills().get(0).getInsets().getTop() + "," + filled.getBackground().getFills().get(0).getInsets().getRight()
                + "; second " + color(filled.getBackground().getFills().get(1).getFill()) + " radius " + f(filled.getBackground().getFills().get(1).getRadii().getTopLeftHorizontalRadius()) + " insets " + filled.getBackground().getFills().get(1).getInsets().getTop());
            say("sizes", f(size.getPrefWidth()) + " " + f(size.getMinHeight()) + " " + f(size.getMaxWidth()));
            say("values that mean nothing", bg(unknown) + " padding " + unknown.getPadding().getTop());
            say("three levels against one class", "padding " + c.getPadding().getTop());
            plain.getStyleClass().add("special");
            plain.applyCss();
            say("class added later", bg(plain));
            inline.setStyle(null);
            inline.applyCss();
            say("inline style taken away", bg(inline) + " padding " + inline.getPadding().getTop());
            set.setBackground(null);
            set.applyCss();
            say("set to null by the program", bg(set));
            root.setStyle("-my-color: #ff0000;");
            root.applyCss();
            say("looked-up color changed at the root", color(label.getTextFill()) + " and " + bg(custom));
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
