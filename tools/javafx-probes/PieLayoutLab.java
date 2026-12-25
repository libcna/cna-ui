// SPDX-License-Identifier: MIT
// The geometry of a PieChart in JavaFX 21: the arcs of the slices (centre, radius, angles), the places of the labels
// and the lines to them, with the legend at the bottom and at the left (the book's PieChartTest), and without labels.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.PieChart;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.scene.shape.Arc;
import javafx.scene.shape.Path;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class PieLayoutLab extends Application {
    static PieChart pie(Side legend, boolean labels, double w, double h) {
        PieChart c = new PieChart();
        c.setTitle("Population in 2000");
        c.setLegendSide(legend);
        c.setLabelsVisible(labels);
        c.setAnimated(false);
        c.setPrefSize(w, h);
        c.getData().addAll(new PieChart.Data("China", 1275), new PieChart.Data("India", 1017), new PieChart.Data("Brazil", 172), new PieChart.Data("UK", 59), new PieChart.Data("USA", 285));
        return c;
    }

    static void print(String name, PieChart c) {
        Region content = (Region) c.lookup(".chart-content");
        System.out.println(name + ": content " + content.getLayoutX() + "," + content.getLayoutY() + " " + content.getWidth() + "x" + content.getHeight() + " labelLineLength " + c.getLabelLineLength()
            + " clockwise " + c.isClockwise() + " startAngle " + c.getStartAngle());
        for (Node n : content.getChildrenUnmodifiable()) {
            if (n instanceof Region r && r.getShape() instanceof Arc a)
                System.out.println("  slice " + r.getStyleClass() + " at " + r.getLayoutX() + "," + r.getLayoutY() + " arc centre " + a.getCenterX() + "," + a.getCenterY() + " radius " + a.getRadiusX() + "," + a.getRadiusY()
                    + " start " + a.getStartAngle() + " length " + a.getLength() + " translate " + r.getTranslateX() + "," + r.getTranslateY());
            else if (n instanceof Text t)
                System.out.println("  label '" + t.getText() + "' at " + t.getLayoutX() + "," + t.getLayoutY() + " origin " + t.getTextOrigin() + " bounds " + t.getLayoutBounds().getWidth() + "x" + t.getLayoutBounds().getHeight());
            else if (n instanceof Path p) {
                StringBuilder e = new StringBuilder();
                for (var el : p.getElements())
                    e.append(" ").append(el);
                System.out.println("  path " + p.getStyleClass() + e);
            } else
                System.out.println("  other " + n.getClass().getSimpleName() + " " + n.getStyleClass());
        }
    }

    @Override
    public void start(Stage stage) {
        PieChart bottom = pie(Side.BOTTOM, true, 500, 400), left = pie(Side.LEFT, true, 500, 400), bare = pie(Side.BOTTOM, false, 500, 400), wide = pie(Side.BOTTOM, true, 700, 300);
        PieChart line10 = pie(Side.BOTTOM, true, 500, 400), line40 = pie(Side.BOTTOM, true, 500, 400), font20 = pie(Side.BOTTOM, true, 500, 400), one = pie(Side.BOTTOM, true, 500, 400);
        line10.setLabelLineLength(10);
        line40.setLabelLineLength(40);
        font20.setStyle("-fx-font-size: 20px");
        one.getData().setAll(new PieChart.Data("Only", 1));
        PieChart[] all = {bottom, left, bare, wide, line10, line40, font20, one};
        for (int i = 0; i < all.length; ++i) {
            Stage s = i == 0 ? stage : new Stage();
            s.setScene(new Scene(new StackPane(all[i])));
            s.show();
        }
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(2));
        wait.setOnFinished(e -> {
            print("legend bottom", bottom);
            print("legend left", left);
            print("no labels", bare);
            print("700x300", wide);
            print("line 10", line10);
            print("line 40", line40);
            print("font 20px", font20);
            print("one slice", one);
            Region title = (Region) left.lookup(".chart-title");
            System.out.println("title alignment " + ((javafx.scene.control.Label) title).getAlignment() + " textAlignment " + ((javafx.scene.control.Label) title).getTextAlignment());
            Platform.exit();
        });
        wait.play();
    }
}
