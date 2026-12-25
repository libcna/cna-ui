// SPDX-License-Identifier: MIT
// Where JavaFX 21 puts the parts of a chart of 500 by 400: the title, the legend and its items, the content, the plot
// background, the axes and their labels, for a line chart with numbers, a bar chart with categories and a pie chart,
// with the data of the book's XYChartDataUtil and PieChartUtil.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.chart.*;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.stage.Stage;

public class ChartLayoutLab extends Application {
    static void tree(Node n, String indent, int depth) {
        Bounds b = n.getBoundsInParent();
        String extra = "";
        if (n instanceof Region r)
            extra = " size " + r.getWidth() + "x" + r.getHeight() + " pad " + r.getPadding().getTop() + "," + r.getPadding().getRight() + "," + r.getPadding().getBottom() + "," + r.getPadding().getLeft();
        if (n instanceof javafx.scene.control.Labeled l)
            extra += " text '" + l.getText() + "' font " + l.getFont().getSize();
        if (n instanceof javafx.scene.text.Text t)
            extra += " text '" + t.getText() + "' visible " + t.isVisible();
        System.out.println(indent + n.getClass().getSimpleName() + " " + n.getStyleClass() + " at " + n.getLayoutX() + "," + n.getLayoutY() + extra);
        if (depth > 0 && n instanceof Parent p && !(n instanceof Axis<?>) && !(n instanceof javafx.scene.control.Labeled))
            for (Node c : p.getChildrenUnmodifiable())
                if (!(c instanceof javafx.scene.shape.Path) && !(c instanceof javafx.scene.Group g && g.getChildren().size() > 6))
                    tree(c, indent + "  ", depth - 1);
    }

    static XYChart.Series<Number, Number> series(String name, double[][] points) {
        XYChart.Series<Number, Number> s = new XYChart.Series<>();
        s.setName(name);
        for (double[] p : points)
            s.getData().add(new XYChart.Data<>(p[0], p[1]));
        return s;
    }

    static XYChart.Series<String, Number> years(String name, Object[][] points) {
        XYChart.Series<String, Number> s = new XYChart.Series<>();
        s.setName(name);
        for (Object[] p : points)
            s.getData().add(new XYChart.Data<>((String) p[0], (Number) p[1]));
        return s;
    }

    @Override
    public void start(Stage stage) {
        NumberAxis x = new NumberAxis(), y = new NumberAxis();
        x.setLabel("Year");
        y.setLabel("Population (in millions)");
        LineChart<Number, Number> line = new LineChart<>(x, y);
        line.setTitle("Population by Year and Country");
        line.getData().addAll(series("China", new double[][] {{1950, 555}, {2000, 1275}, {2050, 1395}, {2100, 1182}, {2150, 1149}}),
            series("India", new double[][] {{1950, 358}, {2000, 1017}, {2050, 1531}, {2100, 1458}, {2150, 1308}}),
            series("USA", new double[][] {{1950, 158}, {2000, 285}, {2050, 409}, {2100, 437}, {2150, 453}}));
        CategoryAxis cx = new CategoryAxis();
        cx.setLabel("Country");
        NumberAxis cy = new NumberAxis();
        cy.setLabel("Population (in millions)");
        BarChart<String, Number> bar = new BarChart<>(cx, cy);
        bar.setTitle("Population by Country and Year");
        bar.getData().addAll(years("1950", new Object[][] {{"China", 555}, {"India", 358}, {"Brazil", 54}, {"UK", 50}, {"USA", 158}}),
            years("2000", new Object[][] {{"China", 1275}, {"India", 1017}, {"Brazil", 172}, {"UK", 59}, {"USA", 285}}),
            years("2050", new Object[][] {{"China", 1395}, {"India", 1531}, {"Brazil", 233}, {"UK", 66}, {"USA", 409}}));
        PieChart pie = new PieChart();
        pie.setTitle("Population in 2000");
        pie.getData().addAll(new PieChart.Data("China", 1275), new PieChart.Data("India", 1017), new PieChart.Data("Brazil", 172), new PieChart.Data("UK", 59),
            new PieChart.Data("USA", 285));
        Chart[] charts = {line, bar, pie};
        int[] index = {0};
        Stage[] stages = new Stage[3];
        for (int i = 0; i < 3; ++i) {
            stages[i] = i == 0 ? stage : new Stage();
            stages[i].setScene(new Scene(new StackPane(charts[i])));
            stages[i].show();
        }
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(2));
        wait.setOnFinished(e -> {
            for (Chart c : charts) {
                System.out.println("== " + c.getClass().getSimpleName() + " pref " + c.prefWidth(-1) + "x" + c.prefHeight(-1));
                tree(c, "", 4);
                if (c instanceof XYChart<?, ?> xy)
                    for (Axis<?> a : new Axis<?>[] {xy.getXAxis(), xy.getYAxis()}) {
                        StringBuilder labels = new StringBuilder();
                        for (Node t : a.getChildrenUnmodifiable())
                            if (t instanceof javafx.scene.text.Text text)
                                labels.append(" ").append(text.isVisible() ? "" : "-").append(text.getText()).append("@").append(String.format("%.2f,%.2f", text.getLayoutX(), text.getLayoutY()));
                            else if (t instanceof javafx.scene.control.Label l)
                                labels.append(" label@").append(l.getLayoutX()).append(",").append(l.getLayoutY()).append(" ").append(l.getWidth()).append("x").append(l.getHeight()).append(" rotate ").append(l.getRotate());
                        System.out.println("  axis " + a.getSide() + " at " + a.getLayoutX() + "," + a.getLayoutY() + " size " + a.getWidth() + "x" + a.getHeight() + " range " + (a instanceof NumberAxis n ? n.getLowerBound() + ".." + n.getUpperBound() + " by " + n.getTickUnit() : "") + labels);
                    }
            }
            Platform.exit();
        });
        wait.play();
    }
}
