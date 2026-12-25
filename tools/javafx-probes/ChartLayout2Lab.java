// SPDX-License-Identifier: MIT
// More about the layout of charts in JavaFX 21: axes on other sides and other sizes, the transforms of the names of
// axes, a legend that has to wrap, and the parts of a legend item.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.*;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.stage.Stage;

public class ChartLayout2Lab extends Application {
    static void parts(String name, XYChart<?, ?> c) {
        Region content = (Region) c.lookup(".chart-content"), plot = (Region) c.lookup(".chart-plot-background");
        System.out.println(name + ": chart " + c.getWidth() + "x" + c.getHeight() + " content " + content.getLayoutX() + "," + content.getLayoutY() + " " + content.getWidth() + "x" + content.getHeight() + " plot "
            + plot.getLayoutX() + "," + plot.getLayoutY() + " " + plot.getWidth() + "x" + plot.getHeight());
        for (Axis<?> a : new Axis<?>[] {c.getXAxis(), c.getYAxis()}) {
            StringBuilder s = new StringBuilder("  axis " + a.getSide() + " at " + a.getLayoutX() + "," + a.getLayoutY() + " " + a.getWidth() + "x" + a.getHeight() + " pref " + a.prefWidth(-1) + "x" + a.prefHeight(-1));
            for (Node n : a.getChildrenUnmodifiable())
                if (n instanceof javafx.scene.control.Label l)
                    s.append(" name '").append(l.getText()).append("' at ").append(l.getLayoutX()).append(",").append(l.getLayoutY()).append(" ").append(l.getWidth()).append("x").append(l.getHeight())
                        .append(" rotate ").append(l.getRotate()).append(" transforms ").append(l.getTransforms()).append(" boundsInParent ").append(l.getBoundsInParent());
            System.out.println(s);
        }
    }

    static LineChart<Number, Number> chart(double w, double h, boolean title, boolean legend) {
        NumberAxis x = new NumberAxis(), y = new NumberAxis();
        x.setLabel("X");
        y.setLabel("Y values");
        LineChart<Number, Number> c = new LineChart<>(x, y);
        c.setAnimated(false);
        c.setPrefSize(w, h);
        if (title)
            c.setTitle("A title");
        c.setLegendVisible(legend);
        XYChart.Series<Number, Number> s = new XYChart.Series<>();
        s.setName("A series");
        s.getData().addAll(new XYChart.Data<>(0, 0), new XYChart.Data<>(100, 100));
        c.getData().add(s);
        return c;
    }

    @Override
    public void start(Stage stage) {
        LineChart<Number, Number> small = chart(400, 300, false, false);
        LineChart<Number, Number> sides = chart(400, 300, false, false);
        sides.getXAxis().setSide(Side.TOP);
        sides.getYAxis().setSide(Side.RIGHT);
        LineChart<Number, Number> odd = chart(431, 277, true, true);
        LineChart<Number, Number> many = chart(300, 300, false, true);
        for (int i = 1; i < 9; ++i) {
            XYChart.Series<Number, Number> s = new XYChart.Series<>();
            s.setName("Series " + i);
            s.getData().add(new XYChart.Data<>(i, i));
            many.getData().add(s);
        }
        LineChart<Number, Number> right = chart(400, 300, false, true);
        right.setLegendSide(Side.RIGHT);
        right.setTitleSide(Side.LEFT);
        right.setTitle("Left");
        Chart[] all = {small, sides, odd, many, right};
        for (int i = 0; i < all.length; ++i) {
            Stage s = i == 0 ? stage : new Stage();
            s.setScene(new Scene(new StackPane(all[i])));
            s.show();
        }
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(2));
        wait.setOnFinished(e -> {
            parts("400x300", small);
            parts("400x300 top/right", sides);
            parts("431x277 title legend", odd);
            parts("300x300 nine series", many);
            parts("400x300 legend right title left", right);
            for (Chart c : new Chart[] {odd, many, right}) {
                Region legend = (Region) c.lookup(".chart-legend"), title = (Region) c.lookup(".chart-title");
                System.out.println("legend " + legend.getClass().getSimpleName() + " at " + legend.getLayoutX() + "," + legend.getLayoutY() + " " + legend.getWidth() + "x" + legend.getHeight() + " pref "
                    + legend.prefWidth(-1) + "x" + legend.prefHeight(-1) + (legend instanceof javafx.scene.layout.TilePane t ? " hgap " + t.getHgap() + " vgap " + t.getVgap() + " prefColumns " + t.getPrefColumns() + " prefRows " + t.getPrefRows() + " orientation " + t.getOrientation() + " tile " + t.getTileWidth() + "x" + t.getTileHeight() + " alignment " + t.getTileAlignment() : "")
                    + " title " + (title == null ? "none" : title.getLayoutX() + "," + title.getLayoutY() + " " + title.getWidth() + "x" + title.getHeight() + " rotate " + title.getRotate()));
                for (Node n : legend.getChildrenUnmodifiable()) {
                    javafx.scene.control.Label l = (javafx.scene.control.Label) n;
                    System.out.println("  item '" + l.getText() + "' at " + l.getLayoutX() + "," + l.getLayoutY() + " " + l.getWidth() + "x" + l.getHeight() + " pref " + l.prefWidth(-1) + " gap " + l.getGraphicTextGap()
                        + " graphic " + l.getGraphic().getStyleClass() + " " + l.getGraphic().getLayoutBounds().getWidth() + "x" + l.getGraphic().getLayoutBounds().getHeight() + " at " + l.getGraphic().getLayoutX() + "," + l.getGraphic().getLayoutY());
                }
            }
            Platform.exit();
        });
        wait.play();
    }
}
