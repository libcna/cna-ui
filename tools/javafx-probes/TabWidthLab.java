import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** What decides the preferred width of a tab pane. */
public class TabWidthLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.1f", v); }
    public void start(Stage stage) {
        VBox box = new VBox(); box.setFillWidth(false);
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        List<TabPane> panes = new ArrayList<>();
        String[][] cases = {{}, {"Tab"}, {"Tab", "Tab"}, {"A much longer title"}, {"Tab", "Tab", "Tab", "Tab"}, {"i"}};
        for (String[] names : cases) for (TabPane.TabClosingPolicy policy : new TabPane.TabClosingPolicy[] {TabPane.TabClosingPolicy.SELECTED_TAB, TabPane.TabClosingPolicy.UNAVAILABLE, TabPane.TabClosingPolicy.ALL_TABS}) {
            TabPane p = new TabPane(); p.setTabClosingPolicy(policy);
            for (String name : names) p.getTabs().add(new Tab(name, new Region()));
            panes.add(p); box.getChildren().add(p);
        }
        TabPane wide = new TabPane(new Tab("Tab", new Label("a content that is wider than the tabs are"))); panes.add(wide); box.getChildren().add(wide);
        stage.setScene(new Scene(box, 900, 1200)); stage.show();
        box.applyCss(); box.layout();
        for (TabPane p : panes) {
            StringBuilder b = new StringBuilder();
            for (Tab t : p.getTabs()) b.append(t.getText()).append("|");
            Node header = p.lookup(".tab-header-area"), region = p.lookup(".headers-region"), buttons = p.lookup(".control-buttons-tab");
            b.append(" ").append(p.getTabClosingPolicy()).append(": pref ").append(n(p.prefWidth(-1))).append(" x ").append(n(p.prefHeight(-1))).append(" min ").append(n(p.minWidth(-1))).append(" x ").append(n(p.minHeight(-1)));
            if (header != null) b.append(" header pref ").append(n(header.prefWidth(-1))).append(" headers ").append(n(region.prefWidth(-1))).append(" buttons ").append(n(buttons.prefWidth(-1)));
            for (Node tab : p.lookupAll(".tab")) b.append(" tab ").append(n(tab.prefWidth(-1))).append("x").append(n(tab.prefHeight(-1)));
            System.out.println(b);
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
