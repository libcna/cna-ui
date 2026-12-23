import javafx.application.*;
import javafx.geometry.Insets;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.shape.Rectangle;
import javafx.stage.*;
import java.util.*;

/** How panes count paddings and children that are no whole pixels: preferred and minimal sizes, and where the children are put. */
public class SnapLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static Region leaf(double w, double h) { Region r = new Region(); r.setPadding(new Insets(h / 2, w / 2, h / 2, w / 2)); return r; }
    static String tell(Region p) {
        StringBuilder b = new StringBuilder("pref " + n(p.prefWidth(-1)) + " x " + n(p.prefHeight(-1)) + " min " + n(p.minWidth(-1)) + " x " + n(p.minHeight(-1)));
        p.autosize(); p.layout();
        b.append(" size ").append(n(p.getWidth())).append(" x ").append(n(p.getHeight())).append(" children");
        for (Node c : p.getChildrenUnmodifiable()) b.append(" ").append(n(c.getLayoutX())).append(",").append(n(c.getLayoutY())).append(" ").append(n(c.getLayoutBounds().getWidth())).append("x").append(n(c.getLayoutBounds().getHeight()));
        return b.toString();
    }
    public void start(Stage stage) {
        Group root = new Group();
        stage.setScene(new Scene(root, 400, 400)); stage.show();
        double[][] paddings = {{0, 0, 0, 0}, {2.2, 2.2, 3.3, 3.3}, {4.3, 8.7, 4.3, 8.7}, {0.5, 0.5, 0.5, 0.5}, {1.5, 2.5, 1.5, 2.5}, {0.4, 0.6, 0.4, 0.6}};
        for (boolean snap : new boolean[] {true, false}) for (double[] pad : paddings) {
            Insets insets = new Insets(pad[0], pad[1], pad[2], pad[3]);
            LinkedHashMap<String, Pane> panes = new LinkedHashMap<>();
            panes.put("StackPane", new StackPane(leaf(8.6, 4.4), leaf(11.9, 11.9)));
            panes.put("HBox", new HBox(1.3, leaf(8.6, 4.4), leaf(11.9, 11.9)));
            panes.put("VBox", new VBox(1.3, leaf(8.6, 4.4), leaf(11.9, 11.9)));
            panes.put("BorderPane", new BorderPane(leaf(8.6, 4.4), leaf(11.9, 11.9), null, null, leaf(3.3, 3.3)));
            FlowPane flow = new FlowPane(1.3, 1.3, leaf(8.6, 4.4), leaf(11.9, 11.9)); panes.put("FlowPane", flow);
            GridPane grid = new GridPane(); grid.setHgap(1.3); grid.setVgap(1.3); grid.add(leaf(8.6, 4.4), 0, 0); grid.add(leaf(11.9, 11.9), 1, 1); panes.put("GridPane", grid);
            AnchorPane anchor = new AnchorPane(leaf(8.6, 4.4)); AnchorPane.setLeftAnchor(anchor.getChildren().get(0), 1.3); AnchorPane.setTopAnchor(anchor.getChildren().get(0), 2.6); panes.put("AnchorPane", anchor);
            TilePane tile = new TilePane(1.3, 1.3, leaf(8.6, 4.4), leaf(11.9, 11.9)); panes.put("TilePane", tile);
            Pane plain = new Pane(leaf(8.6, 4.4)); plain.getChildren().get(0).relocate(1.3, 2.6); panes.put("Pane", plain);
            Region region = new Region(); LinkedHashMap<String, Region> all = new LinkedHashMap<>(panes); all.put("Region", region);
            Label label = new Label("x"); label.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;"); all.put("Label", label);
            Button button = new Button("x"); button.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px; -fx-padding: " + pad[0] + " " + pad[1] + " " + pad[2] + " " + pad[3] + ";"); all.put("Button", button);
            for (Map.Entry<String, Region> e : all.entrySet()) {
                Region p = e.getValue();
                p.setSnapToPixel(snap);
                if (!(p instanceof Button)) p.setPadding(insets);
                root.getChildren().setAll(p); root.applyCss();
                System.out.println((snap ? "snap " : "exact ") + e.getKey() + " padding " + pad[0] + " " + pad[1] + " " + pad[2] + " " + pad[3] + ": " + tell(p));
            }
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
