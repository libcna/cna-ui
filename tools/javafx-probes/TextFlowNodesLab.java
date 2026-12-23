import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** Where a TextFlow puts nodes that are not texts: a rectangle, a button and a small rectangle between texts, at several widths. */
public class TextFlowNodesLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static TextFlow make() {
        Font font = Font.font("DejaVu Sans", 13);
        Text a = new Text("Lets have "); a.setFont(font);
        Rectangle rect = new Rectangle(80, 60); rect.setFill(null); rect.setStroke(Color.GREEN); rect.setStrokeWidth(5);
        Text b = new Text(", then a button "); b.setFont(font);
        Button button = new Button("click me");
        Text c = new Text(", and a box "); c.setFont(font);
        Rectangle small = new Rectangle(20, 8, Color.RED);
        Text d = new Text(" and the end."); d.setFont(font);
        return new TextFlow(a, rect, b, button, c, small, d);
    }
    public void start(Stage stage) {
        VBox box = new VBox();
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        Map<String, TextFlow> flows = new LinkedHashMap<>();
        for (double width : new double[] {-1, 300, 150, 60}) {
            TextFlow flow = make();
            if (width > 0) { flow.setPrefWidth(width); flow.setMaxWidth(width); }
            flows.put(width < 0 ? "unbounded" : "width " + (int) width, flow);
            box.getChildren().add(flow);
        }
        box.setFillWidth(false);
        stage.setScene(new Scene(box, 600, 900));
        stage.show();
        box.applyCss();
        box.layout();
        for (var e : flows.entrySet()) {
            TextFlow f = e.getValue();
            StringBuilder s = new StringBuilder(e.getKey() + ": size " + n(f.getWidth()) + "x" + n(f.getHeight()) + " pref " + n(f.prefWidth(-1)) + "x" + n(f.prefHeight(-1))
                + " baseline " + n(f.getBaselineOffset()));
            for (Node child : f.getChildren()) {
                String name = child instanceof Text t ? "text '" + t.getText().trim() + "'" : child.getClass().getSimpleName();
                s.append("\n    ").append(name).append(" at ").append(n(child.getLayoutX())).append(",").append(n(child.getLayoutY()));
                if (!(child instanceof Text)) s.append(" bounds ").append(n(child.getLayoutBounds().getWidth())).append("x").append(n(child.getLayoutBounds().getHeight())).append(" baseline ").append(n(child.getBaselineOffset()));
                if (child instanceof Region r) s.append(" size ").append(n(r.getWidth())).append("x").append(n(r.getHeight()));
            }
            System.out.println(s);
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
