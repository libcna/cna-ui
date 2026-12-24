// SPDX-License-Identifier: MIT
// The height of the header of a TabPane whose tabs have graphics 19 and 20 high, with and without a close button,
// and the parts of a tab: its label, graphic and close button.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import java.util.Locale;

public class TabGraphicLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }

    static void report(String name, TabPane pane) {
        Region header = (Region) pane.lookup(".tab-header-area");
        System.out.println(name + ": pane " + n(pane.getWidth()) + "x" + n(pane.getHeight()) + " pref " + n(pane.prefWidth(-1)) + "x" + n(pane.prefHeight(-1))
            + " header " + n(header.getHeight()) + " pref " + n(header.prefHeight(-1)) + " padding " + header.getPadding());
        for (Node tab : pane.lookupAll(".tab")) {
            Region r = (Region) tab;
            StringBuilder sb = new StringBuilder("  tab y " + n(r.getLayoutY()) + " " + n(r.getWidth()) + "x" + n(r.getHeight()) + " pref h " + n(r.prefHeight(-1)) + " padding " + r.getPadding());
            java.util.List<Node> parts = new java.util.ArrayList<>();
            java.util.ArrayDeque<javafx.scene.Parent> todo = new java.util.ArrayDeque<>();
            todo.add(r);
            while (!todo.isEmpty())
                for (Node child : todo.poll().getChildrenUnmodifiable()) {
                    parts.add(child);
                    if (child instanceof javafx.scene.Parent p) todo.add(p);
                }
            for (Node part : parts)
                sb.append("\n    " + part.getClass().getSimpleName() + part.getStyleClass() + " y " + n(part.getLayoutY()) + " " + n(part.getLayoutBounds().getWidth()) + "x" + n(part.getLayoutBounds().getHeight())
                    + (part instanceof Region ? " pref " + n(((Region) part).prefWidth(-1)) + "x" + n(((Region) part).prefHeight(-1)) + " padding " + ((Region) part).getPadding() : ""));
            System.out.println(sb);
        }
    }

    @Override
    public void start(Stage stage) {
        TabPane icons = new TabPane(new Tab("General", new Label("content")), new Tab("Address", new Label("content")));
        icons.getTabs().get(0).setGraphic(new Rectangle(19, 19));
        icons.getTabs().get(1).setGraphic(new Rectangle(20, 20));
        TabPane plain = new TabPane(new Tab("General", new Label("content")), new Tab("Address", new Label("content")));
        TabPane unclosable = new TabPane(new Tab("General", new Label("content")), new Tab("Address", new Label("content")));
        unclosable.setTabClosingPolicy(TabPane.TabClosingPolicy.UNAVAILABLE);
        unclosable.getTabs().get(0).setGraphic(new Rectangle(19, 19));
        unclosable.getTabs().get(1).setGraphic(new Rectangle(20, 20));
        TabPane tall = new TabPane(new Tab("General", new Label("content")), new Tab("Address", new Label("content")));
        tall.getTabs().get(0).setGraphic(new Rectangle(19, 30));
        tall.getTabs().get(1).setGraphic(new Rectangle(20, 22));
        TabPane big = new TabPane(new Tab("General", new Label("content")));
        big.setStyle("-fx-font-size: 20px;");
        TabPane small = new TabPane(new Tab("General", new Label("content")));
        small.setStyle("-fx-font-size: 9px;");
        stage.setScene(new Scene(new VBox(icons, plain, unclosable, tall, big, small)));
        stage.show();
        report("graphics 19 and 20", icons);
        report("no graphics", plain);
        report("graphics, not closable", unclosable);
        report("graphics 30 and 22", tall);
        report("font 20", big);
        report("font 9", small);
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.millis(300));
        wait.setOnFinished(e -> {
            report("graphics 30 and 22, 300 ms later", tall);
            Platform.exit();
        });
        wait.play();
    }
}
