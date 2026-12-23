import javafx.application.*;
import javafx.geometry.Point2D;
import javafx.scene.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** How a node in a TextFlow counts in character indices: hit tests and carets around a rectangle between two texts. */
public class TextFlowIndexLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        Font font = Font.font("DejaVu Sans", 13);
        Text a = new Text("ab"); a.setFont(font);
        Rectangle rect = new Rectangle(20, 10, Color.RED);
        Text c = new Text("cd"); c.setFont(font);
        TextFlow flow = new TextFlow(a, rect, c);
        Pane root = new Pane(flow);
        stage.setScene(new Scene(root, 300, 100));
        stage.show();
        root.applyCss();
        root.layout();
        StringBuilder s = new StringBuilder("rect at " + n(rect.getLayoutX()) + "," + n(rect.getLayoutY()) + " c at " + n(c.getLayoutX()) + "\n");
        for (double x : new double[] {2, 10, 18, 22, 30, 38, 42, 46, 50, 70})
            s.append("hit ").append(n(x)).append(" -> ").append(flow.hitTest(new Point2D(x, 8))).append("\n");
        for (int i = 0; i <= 5; i++) {
            PathElement[] caret = flow.caretShape(i, true);
            MoveTo m = (MoveTo) caret[0];
            s.append("caret ").append(i).append(" at ").append(n(m.getX())).append("\n");
        }
        PathElement[] range = flow.rangeShape(1, 4);
        s.append("range 1..4:");
        for (PathElement e : range)
            if (e instanceof MoveTo m) s.append(" ").append(n(m.getX())).append(",").append(n(m.getY()));
        System.out.println(s);
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
