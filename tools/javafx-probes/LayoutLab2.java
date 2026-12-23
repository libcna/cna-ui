import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.*;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.layout.*;
import javafx.stage.Stage;

public class LayoutLab2 extends Application {
    static Region r(double w, double h) { Region region = new Region(); region.setPrefSize(w, h); return region; }
    static Region r(double w, double h, double minW, double minH, double maxW, double maxH) { Region region = r(w, h); region.setMinSize(minW, minH); region.setMaxSize(maxW, maxH); return region; }
    static String f(double v) { return String.valueOf(Math.round(v * 10) / 10.0).replaceAll("\\.0$", ""); }
    static void show(String name, Pane pane, double w, double h) {
        pane.resize(w, h);
        pane.layout();
        StringBuilder text = new StringBuilder(name + ": pref " + f(pane.prefWidth(-1)) + "x" + f(pane.prefHeight(-1)) + " min " + f(pane.minWidth(-1)) + "x" + f(pane.minHeight(-1)) + " |");
        for (Node child : pane.getChildren()) {
            Bounds b = child.getBoundsInParent();
            text.append(" " + f(b.getMinX()) + "," + f(b.getMinY()) + " " + f(b.getWidth()) + "x" + f(b.getHeight()) + ";");
        }
        System.out.println(text);
    }
    static GridPane grid(double gap, double percent, boolean span, boolean fixed) {
        GridPane p = new GridPane();
        p.setHgap(gap);
        ColumnConstraints c0 = fixed ? new ColumnConstraints(50) : new ColumnConstraints(), c1 = new ColumnConstraints(), c2 = new ColumnConstraints();
        c1.setPercentWidth(percent);
        p.getColumnConstraints().addAll(c0, c1, c2);
        p.add(r(40, 20, 15, 0, 500, 500), 0, 0);
        p.add(r(30, 25, 12, 0, 500, 500), 1, 0);
        p.add(r(20, 30, 8, 0, 500, 500), 2, 0);
        if (span) p.add(r(100, 40, 0, 0, 100, 40), 0, 1, 2, 1);
        return p;
    }
    @Override
    public void start(Stage stage) {
        Pane root = new Pane();
        stage.setScene(new Scene(root, 400, 300));
        stage.show();
        Platform.runLater(() -> {
            Pane[] grids = {grid(0, 30, false, true), grid(5, 30, false, true), grid(0, 30, true, true), grid(0, 50, false, true), grid(0, 30, false, false), grid(5, 30, true, false)};
            String[] names = {"G1 fixed 50, 30%, auto", "G2 with gap 5", "G3 with a child of 100 over two columns", "G4 50%", "G5 auto, 30%, auto", "G6 auto, 30%, auto, gap 5, span"};
            for (int i = 0; i < grids.length; ++i) { root.getChildren().add(grids[i]); show(names[i], grids[i], 300, 100); }
            { GridPane p = new GridPane(); ColumnConstraints a = new ColumnConstraints(), b = new ColumnConstraints(); a.setPercentWidth(30); b.setPercentWidth(70); p.getColumnConstraints().addAll(a, b); p.add(r(30, 20, 12, 0, 500, 500), 0, 0); p.add(r(20, 20, 8, 0, 500, 500), 1, 0); root.getChildren().add(p); show("G7 30% and 70%", p, 300, 100); }
            { GridPane p = new GridPane(); p.setVgap(4); RowConstraints a = new RowConstraints(), b = new RowConstraints(); a.setPercentHeight(25); p.getRowConstraints().addAll(a, b); p.add(r(30, 20, 0, 6, 500, 500), 0, 0); p.add(r(20, 60, 0, 9, 500, 500), 0, 1); root.getChildren().add(p); show("G8 rows 25% and auto, gap 4", p, 100, 200); }
            { GridPane p = new GridPane(); p.setHgap(6); p.add(r(40, 20, 10, 0, 500, 500), 0, 0); p.add(r(30, 20, 10, 0, 500, 500), 1, 0); p.add(r(120, 20, 50, 0, 500, 500), 0, 1, 2, 1); root.getChildren().add(p); show("G9 no constraints, span of 120", p, 300, 100); }
            { FlowPane p = new FlowPane(4, 6, r(60, 20), r(70, 25)); root.getChildren().add(p); show("F1 two children", p, 300, 200); }
            { FlowPane p = new FlowPane(4, 6, r(60, 20, 0, 0, 60, 20), r(70, 25), r(50, 30, 0, 0, 500, 22)); p.setRowValignment(VPos.BOTTOM); root.getChildren().add(p); show("F2 limited heights", p, 300, 200); }
            { FlowPane p = new FlowPane(4, 6); for (int i = 0; i < 7; ++i) p.getChildren().add(r(60 + 10 * (i % 3), 20 + 5 * (i % 2))); p.setPrefWrapLength(200); root.getChildren().add(p); show("F3 wrap length 200", p, 300, 200); }
            { FlowPane p = new FlowPane(Orientation.VERTICAL, 4, 6); for (int i = 0; i < 5; ++i) p.getChildren().add(r(60 + 10 * (i % 3), 40 + 5 * (i % 2))); root.getChildren().add(p); show("F4 vertical", p, 300, 120); }
            { FlowPane p = new FlowPane(4, 6); for (int i = 0; i < 7; ++i) p.getChildren().add(r(60 + 10 * (i % 3), 20 + 5 * (i % 2))); p.setColumnHalignment(HPos.RIGHT); root.getChildren().add(p); show("F5 default alignments", p, 300, 200); }
            { TilePane p = new TilePane(3, 5); for (int i = 0; i < 5; ++i) p.getChildren().add(r(40 + 10 * i, 20 + 4 * i)); root.getChildren().add(p); show("T1 tiles that can grow", p, 300, 200); }
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
