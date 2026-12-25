// SPDX-License-Identifier: MIT
// How much room a PieChart of JavaFX 21 keeps for its labels: the radius for several start angles, for a narrow
// chart, and for slices whose labels point in one direction only.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.PieChart;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Arc;
import javafx.stage.Stage;

public class PieRadiusLab extends Application {
    record Case(String name, double w, double h, double start, double[] values) {}

    @Override
    public void start(Stage stage) {
        double[] book = {1275, 1017, 172, 59, 285};
        Case[] cases = {new Case("start 0", 500, 400, 0, book), new Case("start 45", 500, 400, 45, book), new Case("start 90", 500, 400, 90, book), new Case("start 135", 500, 400, 135, book),
            new Case("start 180", 500, 400, 180, book), new Case("start 270", 500, 400, 270, book), new Case("narrow start 0", 300, 500, 0, book), new Case("narrow start 90", 300, 500, 90, book),
            new Case("two halves", 500, 400, 0, new double[] {1, 1}), new Case("two halves start 90", 500, 400, 90, new double[] {1, 1}), new Case("three", 500, 400, 0, new double[] {1, 1, 1}),
            new Case("small up", 500, 400, 80, new double[] {1, 30}), new Case("small down", 500, 400, 260, new double[] {1, 30}), new Case("small right", 500, 400, -10, new double[] {1, 30})};
        VBox root = new VBox();
        PieChart[] charts = new PieChart[cases.length];
        for (int i = 0; i < cases.length; ++i) {
            PieChart c = new PieChart();
            c.setAnimated(false);
            c.setLegendVisible(false);
            c.setPrefSize(cases[i].w(), cases[i].h());
            c.setMinSize(cases[i].w(), cases[i].h());
            c.setStartAngle(cases[i].start());
            for (int k = 0; k < cases[i].values().length; ++k)
                c.getData().add(new PieChart.Data("L" + k, cases[i].values()[k]));
            charts[i] = c;
            root.getChildren().add(c);
        }
        stage.setScene(new Scene(new javafx.scene.control.ScrollPane(root), 600, 800));
        stage.show();
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(2));
        wait.setOnFinished(e -> {
            for (int i = 0; i < cases.length; ++i) {
                Region content = (Region) charts[i].lookup(".chart-content");
                StringBuilder out = new StringBuilder(cases[i].name() + ": inner " + (content.getWidth() - 20) + "x" + (content.getHeight() - 20));
                for (Node n : content.getChildrenUnmodifiable())
                    if (n instanceof Region r && r.getShape() instanceof Arc a && r.getStyleClass().contains("data0"))
                        out.append(" centre ").append(r.getLayoutX()).append(",").append(r.getLayoutY()).append(" radius ").append(a.getRadiusX());
                for (Node n : content.getChildrenUnmodifiable())
                    if (n instanceof javafx.scene.text.Text t)
                        out.append(" ").append(t.getText()).append("@").append(String.format("%.2f,%.2f", t.getLayoutX(), t.getLayoutY())).append(t.isVisible() ? "" : "(hidden)");
                System.out.println(out);
            }
            Platform.exit();
        });
        wait.play();
    }
}
