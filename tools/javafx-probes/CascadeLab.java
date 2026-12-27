// SPDX-License-Identifier: MIT
// JavaFX 21: which declaration wins in the cascade of style sheets: specificity, order, origins (inline, author, a value set by
// the program), !important, inherit, child and descendant selectors, sheets of a parent beside the scene's, comma lists, the
// universal selector, values that do not convert, and lookups.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.layout.Pane;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.scene.paint.Paint;
import javafx.stage.Stage;

import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;

public class CascadeLab extends Application {
    static String color(Paint paint) {
        if (!(paint instanceof Color c)) return String.valueOf(paint);
        return String.format("#%02x%02x%02x", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255));
    }
    static String data(String css) { return "data:text/css," + URLEncoder.encode(css, StandardCharsets.UTF_8).replace("+", "%20"); }
    static Label label(String id, String... classes) {
        Label l = new Label(id);
        l.setId(id);
        l.getStyleClass().addAll(classes);
        return l;
    }
    static void say(Label l) {
        System.out.println(String.format("%-14s fill %s size %.1f opacity %.2f underline %b", l.getId(), color(l.getTextFill()), l.getFont().getSize(), l.getOpacity(), l.isUnderline()));
    }

    @Override
    public void start(Stage stage) {
        String scene = String.join("\n",
            "Label { -fx-text-fill: #010101; }",
            ".a { -fx-text-fill: #020202; }",
            "#specific { -fx-text-fill: #030303; }",
            ".a.b { -fx-text-fill: #040404; }",
            ".order { -fx-text-fill: #050505; }",
            ".order { -fx-text-fill: #060606; }",
            ".user { -fx-text-fill: #070707; }",
            ".inline { -fx-text-fill: #080808; }",
            ".important { -fx-text-fill: #090909 !important; }",
            ".outer > .child { -fx-text-fill: #0a0a0a; }",
            ".outer .desc { -fx-text-fill: #0b0b0b; }",
            ".outer { -fx-font-size: 22px; -fx-opacity: 0.5; }",
            ".inherits { -fx-opacity: inherit; -fx-font-size: inherit; }",
            ".list1, .list2 { -fx-text-fill: #0c0c0c; }",
            "* { -fx-underline: true; }",
            ".plain { -fx-underline: false; }",
            ".bad { -fx-text-fill: #0d0d0d; }",
            ".bad { -fx-text-fill: no-such-color; }",
            ".lookup { -c1: -c2; -c2: #0e0e0e; -fx-text-fill: -c1; }",
            ".bylocal { -fx-text-fill: #0f0f0f; }",
            "#idorder.a { -fx-text-fill: #101010; }",
            ".a#idorder { -fx-text-fill: #111111; }");
        String parent = String.join("\n",
            ".bylocal { -fx-text-fill: #121212; }",
            ".parentfirst { -fx-text-fill: #131313; }");
        String sceneMore = ".parentfirst { -fx-text-fill: #141414; }";

        Label type = label("type"), a = label("a", "a"), specific = label("specific", "a"), ab = label("ab", "a", "b"), order = label("order", "order");
        Label user = label("user", "user"), inline = label("inline", "inline"), important = label("important", "important");
        Label child = label("child", "child"), desc = label("desc", "desc"), deepChild = label("deepChild", "child"), deepDesc = label("deepDesc", "desc");
        Label inherits = label("inherits", "inherits"), noInherit = label("noInherit");
        Label list1 = label("list1", "list1"), list2 = label("list2", "list2"), plain = label("plain", "plain"), bad = label("bad", "bad"), lookup = label("lookup", "lookup");
        Label bylocal = label("bylocal", "bylocal"), parentfirst = label("parentfirst", "parentfirst"), idorder = label("idorder", "a");
        user.setTextFill(Color.web("#a0a0a0"));
        inline.setStyle("-fx-text-fill: #b0b0b0;");
        important.setStyle("-fx-text-fill: #c0c0c0;");
        VBox inner = new VBox(deepChild, deepDesc);
        VBox outer = new VBox(child, desc, inner, inherits, noInherit);
        outer.getStyleClass().add("outer");
        VBox local = new VBox(bylocal, parentfirst);
        local.getStylesheets().add(data(parent));
        VBox root = new VBox(type, a, specific, ab, order, user, inline, important, outer, list1, list2, plain, bad, lookup, local, idorder);
        Scene s = new Scene(root, 400, 800);
        s.getStylesheets().addAll(data(scene), data(sceneMore));
        stage.setScene(s);
        stage.show();
        Platform.runLater(() -> {
            root.applyCss();
            for (Label l : new Label[]{type, a, specific, ab, order, user, inline, important, child, desc, deepChild, deepDesc, inherits, noInherit, list1, list2, plain, bad, lookup, bylocal, parentfirst, idorder})
                say(l);
            // The program sets a value after the style sheet: does the sheet put its own back at the next pass?
            user.setTextFill(Color.web("#a1a1a1"));
            System.out.println("after setTextFill: " + color(user.getTextFill()));
            root.applyCss();
            System.out.println("after applyCss: " + color(user.getTextFill()));
            user.getStyleClass().add("order");
            root.applyCss();
            System.out.println("after a class change: " + color(user.getTextFill()));
            Platform.exit();
        });
    }
}
