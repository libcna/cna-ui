// SPDX-License-Identifier: MIT
// What a Slider with tick marks and labels is made of in JavaFX 21: its size, its children (class, style class,
// place and size) and the values of the axis that draws the ticks, for the sliders of the book's ArcToTest and a few
// more.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Orientation;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.Slider;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SliderTickLab extends Application {
    static void describe(String name, Slider s) {
        System.out.println(name + ": pref " + s.prefWidth(-1) + "x" + s.prefHeight(-1) + " min " + s.minWidth(-1) + "x" + s.minHeight(-1) + " size " + s.getWidth() + "x" + s.getHeight()
            + " baseline " + s.getBaselineOffset());
        for (Node n : s.getChildrenUnmodifiable()) {
            System.out.println("  " + n.getClass().getSimpleName() + " " + n.getStyleClass() + " at " + n.getLayoutX() + "," + n.getLayoutY() + " bounds " + n.getLayoutBounds().getMinX() + ","
                + n.getLayoutBounds().getMinY() + " " + n.getLayoutBounds().getWidth() + "x" + n.getLayoutBounds().getHeight());
            if (n instanceof NumberAxis a) {
                StringBuilder labels = new StringBuilder();
                for (Node t : a.getChildrenUnmodifiable())
                    if (t instanceof javafx.scene.text.Text text && text.isVisible())
                        labels.append(" ").append(text.getText()).append("@").append(text.getLayoutX()).append(",").append(text.getLayoutY());
                System.out.println("    labels:" + labels);
            }
            if (n instanceof NumberAxis a)
                System.out.println("    axis: side " + a.getSide() + " lower " + a.getLowerBound() + " upper " + a.getUpperBound() + " tickUnit " + a.getTickUnit() + " minorTickCount "
                    + a.getMinorTickCount() + " tickLength " + a.getTickLength() + " minorTickLength " + a.getMinorTickLength() + " tickLabelGap " + a.getTickLabelGap() + " tickMarkVisible "
                    + a.isTickMarkVisible() + " tickLabelsVisible " + a.isTickLabelsVisible() + " minorTickVisible " + a.isMinorTickVisible() + " font " + a.getTickLabelFont()
                    + " autoRanging " + a.isAutoRanging() + " animated " + a.getAnimated() + " pref " + a.prefWidth(-1) + "x" + a.prefHeight(-1));
        }
    }

    @Override
    public void start(Stage stage) {
        Slider rotation = new Slider(0, 360, 0);
        rotation.setPrefWidth(300);
        rotation.setBlockIncrement(30);
        rotation.setShowTickMarks(true);
        rotation.setShowTickLabels(true);
        Slider radius = new Slider(100, 300, 100);
        radius.setShowTickMarks(true);
        radius.setShowTickLabels(true);
        Slider marksOnly = new Slider(0, 100, 50);
        marksOnly.setShowTickMarks(true);
        Slider labelsOnly = new Slider(0, 100, 50);
        labelsOnly.setShowTickLabels(true);
        Slider vertical = new Slider(0, 100, 50);
        vertical.setOrientation(Orientation.VERTICAL);
        vertical.setShowTickMarks(true);
        vertical.setShowTickLabels(true);
        Slider plain = new Slider(0, 100, 50);
        Slider custom = new Slider(-5, 5, 1.5);
        custom.setShowTickMarks(true);
        custom.setShowTickLabels(true);
        custom.setMajorTickUnit(2.5);
        custom.setMinorTickCount(1);
        VBox root = new VBox(10, rotation, radius, marksOnly, labelsOnly, vertical, plain, custom);
        stage.setScene(new Scene(root));
        stage.show();
        describe("rotation 0..360 pref 300", rotation);
        describe("radius 100..300", radius);
        describe("marks only 0..100", marksOnly);
        describe("labels only 0..100", labelsOnly);
        describe("vertical 0..100", vertical);
        describe("plain", plain);
        describe("custom -5..5 by 2.5, one minor, value 1.5", custom);
        Platform.exit();
    }
}
