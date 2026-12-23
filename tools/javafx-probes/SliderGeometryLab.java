import javafx.application.*;
import javafx.geometry.Orientation;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** Where thumb, track and axis of sliders lie: with and without marks and numbers, at other values, widths, heights and fonts. */
public class SliderGeometryLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String box(Node node) {
        if (node == null || !node.isVisible()) return "-";
        Region r = (Region) node;
        return n(r.getLayoutX()) + "," + n(r.getLayoutY()) + " " + n(r.getWidth()) + "x" + n(r.getHeight());
    }
    public void start(Stage stage) {
        Map<String, Slider> all = new LinkedHashMap<>();
        for (String font : new String[] {"9", "13", "20"})
            for (String kind : new String[] {"plain", "marks", "labels", "both"}) {
                for (boolean vertical : new boolean[] {false, true}) {
                    Slider s = new Slider(0, 100, 40);
                    s.setShowTickMarks(kind.equals("marks") || kind.equals("both"));
                    s.setShowTickLabels(kind.equals("labels") || kind.equals("both"));
                    if (vertical) s.setOrientation(Orientation.VERTICAL);
                    s.setStyle("-fx-font-size: " + font + "px;");
                    all.put("font " + font + " " + kind + (vertical ? " down" : " across"), s);
                }
            }
        Slider wide = new Slider(0, 100, 40);
        wide.setShowTickMarks(true);
        wide.setShowTickLabels(true);
        wide.setPrefWidth(201);
        all.put("both across 201 wide", wide);
        Slider tall = new Slider(0, 100, 40);
        tall.setShowTickMarks(true);
        tall.setShowTickLabels(true);
        tall.setPrefHeight(60);
        tall.setMaxHeight(60);
        all.put("both across 60 high", tall);
        Slider ranged = new Slider(-3, 7, 2.5);
        ranged.setShowTickMarks(true);
        ranged.setShowTickLabels(true);
        ranged.setMajorTickUnit(2);
        ranged.setMinorTickCount(1);
        all.put("both -3..7 unit 2 minor 1", ranged);
        VBox root = new VBox();
        root.setFillWidth(false);
        root.setStyle("-fx-font-family: 'DejaVu Sans';");
        root.getChildren().addAll(all.values());
        stage.setScene(new Scene(new ScrollPane(root), 500, 2000));
        stage.show();
        root.applyCss();
        root.layout();
        for (var e : all.entrySet()) {
            Slider s = e.getValue();
            System.out.println(e.getKey() + ": size " + n(s.getWidth()) + "x" + n(s.getHeight()) + " pref " + n(s.prefWidth(-1)) + "x" + n(s.prefHeight(-1))
                + " min " + n(s.minWidth(-1)) + "x" + n(s.minHeight(-1)) + " | thumb " + box(s.lookup(".thumb")) + " | track " + box(s.lookup(".track")) + " | axis " + box(s.lookup(".axis")));
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
