import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.*;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.layout.*;
import javafx.stage.Stage;

public class LayoutLab extends Application {
    static Region r(double w, double h) {
        Region region = new Region();
        region.setPrefSize(w, h);
        return region;
    }
    static Region r(double w, double h, double minW, double minH, double maxW, double maxH) {
        Region region = r(w, h);
        region.setMinSize(minW, minH);
        region.setMaxSize(maxW, maxH);
        return region;
    }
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
    @Override
    public void start(Stage stage) {
        Pane root = new Pane();
        stage.setScene(new Scene(root, 400, 300));
        stage.show();
        Platform.runLater(() -> {
            { HBox p = new HBox(10, r(50, 30), r(60, 40), r(40, 20)); p.setPadding(new Insets(5)); HBox.setHgrow(p.getChildren().get(1), Priority.ALWAYS); root.getChildren().add(p); show("1 hbox grow", p, 300, 100); }
            { HBox p = new HBox(10, r(50, 30, 0, 0, 50, 30), r(60, 40, 0, 0, 60, 40), r(40, 20, 0, 0, 40, 20)); p.setAlignment(Pos.CENTER); p.setFillHeight(false); root.getChildren().add(p); show("2 hbox center", p, 300, 100); }
            { HBox p = new HBox(r(50, 30), r(60, 40), r(40, 20)); HBox.setHgrow(p.getChildren().get(0), Priority.ALWAYS); HBox.setHgrow(p.getChildren().get(1), Priority.SOMETIMES); HBox.setMargin(p.getChildren().get(2), new Insets(3, 7, 11, 13)); root.getChildren().add(p); show("3 hbox two grow", p, 300, 100); }
            { VBox p = new VBox(5, r(50, 30, 0, 0, 50, 300), r(60, 40, 0, 0, 60, 40), r(40, 20, 0, 0, 40, 20)); p.setAlignment(Pos.BOTTOM_RIGHT); p.setFillWidth(false); VBox.setVgrow(p.getChildren().get(0), Priority.ALWAYS); root.getChildren().add(p); show("4 vbox", p, 200, 200); }
            { HBox p = new HBox(r(50, 30, 20, 0, 500, 500), r(60, 40, 20, 0, 500, 500), r(40, 20, 20, 0, 500, 500)); root.getChildren().add(p); show("5 hbox too narrow", p, 100, 50); }
            { BorderPane p = new BorderPane(r(100, 100), r(10, 30), r(30, 10), r(10, 20), r(40, 10)); BorderPane.setMargin(p.getCenter(), new Insets(4)); root.getChildren().add(p); show("6 border", p, 300, 200); }
            { BorderPane p = new BorderPane(r(100, 100, 0, 0, 100, 100), r(80, 30, 0, 0, 80, 30), null, r(80, 20, 0, 0, 80, 20), null); BorderPane.setAlignment(p.getCenter(), Pos.BOTTOM_RIGHT); BorderPane.setAlignment(p.getTop(), Pos.CENTER); root.getChildren().add(p); show("7 border aligned", p, 300, 200); }
            { GridPane p = new GridPane(); p.setHgap(5); p.setVgap(5);
              ColumnConstraints c0 = new ColumnConstraints(50), c1 = new ColumnConstraints(), c2 = new ColumnConstraints(); c1.setPercentWidth(30); c2.setHgrow(Priority.ALWAYS);
              p.getColumnConstraints().addAll(c0, c1, c2);
              RowConstraints r0 = new RowConstraints(), r1 = new RowConstraints(); r1.setVgrow(Priority.ALWAYS); p.getRowConstraints().addAll(r0, r1);
              Region a = r(40, 20, 0, 0, 40, 20), b = r(30, 25), c = r(20, 30), d = r(100, 40, 0, 0, 100, 40), e = r(10, 10);
              p.add(a, 0, 0); p.add(b, 1, 0); p.add(c, 2, 0); p.add(d, 0, 1, 2, 1); p.add(e, 2, 1);
              GridPane.setHalignment(a, HPos.CENTER); GridPane.setValignment(a, VPos.BOTTOM); GridPane.setHalignment(d, HPos.RIGHT); GridPane.setValignment(d, VPos.CENTER);
              root.getChildren().add(p); show("8 grid", p, 300, 200); }
            { GridPane p = new GridPane(); p.setPadding(new Insets(10)); p.setHgap(8);
              Region a = r(40, 20), b = r(60, 25), c = r(20, 30), d = r(30, 40);
              p.add(a, 0, 0); p.add(b, 1, 0); p.add(c, 0, 1); p.add(d, 1, 1);
              GridPane.setHgrow(b, Priority.ALWAYS); GridPane.setVgrow(c, Priority.ALWAYS); GridPane.setFillWidth(c, false); GridPane.setMargin(d, new Insets(2));
              root.getChildren().add(p); show("9 grid without constraints", p, 300, 200); }
            { FlowPane p = new FlowPane(4, 6); for (int i = 0; i < 7; ++i) p.getChildren().add(r(60 + 10 * (i % 3), 20 + 5 * (i % 2))); p.setAlignment(Pos.CENTER); p.setRowValignment(VPos.BOTTOM); root.getChildren().add(p); show("10 flow", p, 300, 200); }
            { TilePane p = new TilePane(3, 5); for (int i = 0; i < 5; ++i) p.getChildren().add(r(40 + 10 * i, 20 + 4 * i, 0, 0, 40 + 10 * i, 20 + 4 * i)); p.setPrefColumns(3); p.setTileAlignment(Pos.BOTTOM_LEFT); root.getChildren().add(p); show("11 tile", p, 300, 200); }
            { AnchorPane p = new AnchorPane(r(50, 30), r(60, 40), r(40, 20), r(30, 30));
              AnchorPane.setTopAnchor(p.getChildren().get(0), 10.0); AnchorPane.setLeftAnchor(p.getChildren().get(0), 15.0);
              AnchorPane.setRightAnchor(p.getChildren().get(1), 5.0); AnchorPane.setBottomAnchor(p.getChildren().get(1), 8.0);
              AnchorPane.setLeftAnchor(p.getChildren().get(2), 20.0); AnchorPane.setRightAnchor(p.getChildren().get(2), 30.0); AnchorPane.setTopAnchor(p.getChildren().get(2), 50.0); AnchorPane.setBottomAnchor(p.getChildren().get(2), 60.0);
              root.getChildren().add(p); show("12 anchor", p, 300, 200); }
            { StackPane p = new StackPane(r(50, 30, 0, 0, 50, 30), r(60, 40, 0, 0, 60, 40), r(40, 20)); p.setAlignment(Pos.BOTTOM_RIGHT); StackPane.setAlignment(p.getChildren().get(1), Pos.TOP_CENTER); StackPane.setMargin(p.getChildren().get(0), new Insets(5, 10, 15, 20)); p.setPadding(new Insets(2)); root.getChildren().add(p); show("13 stack", p, 300, 200); }
            { HBox p = new HBox(4, r(50, 30, 0, 0, 80, 500), r(60, 40, 70, 0, 500, 500), r(40, 20)); HBox.setHgrow(p.getChildren().get(0), Priority.ALWAYS); HBox.setHgrow(p.getChildren().get(2), Priority.ALWAYS); root.getChildren().add(p); show("14 hbox max", p, 300, 60); show("14 hbox max, narrow", p, 120, 60); }
            { VBox p = new VBox(r(50, 30), r(60, 40), r(40, 20)); p.setSpacing(3); VBox.setMargin(p.getChildren().get(1), new Insets(4, 6, 8, 10)); root.getChildren().add(p); show("15 vbox margins", p, 100, 80); }
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
