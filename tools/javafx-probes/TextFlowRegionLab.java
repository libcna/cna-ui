import javafx.application.*;
import javafx.geometry.Orientation;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** The height a TextFlow gives a resizable node: regions of several preferred heights beside a text, a tall rectangle, a button. */
public class TextFlowRegionLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static Text text() { Text t = new Text("x"); t.setFont(Font.font("DejaVu Sans", 13)); return t; }
    static Region region(double w, double h) { Region r = new Region(); r.setPrefSize(w, h); r.setMaxSize(Region.USE_PREF_SIZE, Region.USE_PREF_SIZE); return r; }
    public void start(Stage stage) {
        Map<String, TextFlow> flows = new LinkedHashMap<>();
        flows.put("text, region 20.3x10.4", new TextFlow(text(), region(20.3, 10.4)));
        flows.put("text, region 20x30", new TextFlow(text(), region(20, 30)));
        flows.put("region 20x10.4 alone", new TextFlow(region(20, 10.4)));
        flows.put("text, rect 10x40, region 20x10", new TextFlow(text(), new Rectangle(10, 40), region(20, 10)));
        flows.put("text, region 20x10, rect 10x40", new TextFlow(text(), region(20, 10), new Rectangle(10, 40)));
        Region growing = new Region(); growing.setPrefSize(20, 10);
        flows.put("text, region 20x10 unbounded max", new TextFlow(text(), growing));
        flows.put("text, button, text", new TextFlow(text(), new Button("b"), text()));
        Separator separator = new Separator(Orientation.VERTICAL);
        flows.put("text, vertical separator", new TextFlow(text(), separator));
        VBox box = new VBox();
        box.getChildren().addAll(flows.values());
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        box.setFillWidth(false);
        stage.setScene(new Scene(box, 400, 600));
        stage.show();
        box.applyCss();
        box.layout();
        for (var e : flows.entrySet()) {
            TextFlow f = e.getValue();
            StringBuilder s = new StringBuilder(e.getKey() + ": flow " + n(f.getWidth()) + "x" + n(f.getHeight()) + " pref " + n(f.prefWidth(-1)) + "x" + n(f.prefHeight(-1)) + " baseline " + n(f.getBaselineOffset()) + ";");
            for (Node child : f.getChildren())
                if (!(child instanceof Text))
                    s.append(" ").append(child.getClass().getSimpleName()).append(" ").append(n(child.getLayoutBounds().getWidth())).append("x").append(n(child.getLayoutBounds().getHeight()))
                        .append(" at ").append(n(child.getLayoutX())).append(",").append(n(child.getLayoutY())).append(" pref ").append(n(child.prefWidth(-1))).append("x").append(n(child.prefHeight(-1)))
                        .append(" baseline ").append(n(child.getBaselineOffset()));
            System.out.println(s);
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
