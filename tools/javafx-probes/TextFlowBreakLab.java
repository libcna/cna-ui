import javafx.application.*;
import javafx.scene.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** Where a TextFlow may break a line around a node: after a letter, before a letter, before a comma, after a space. */
public class TextFlowBreakLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        Font font = Font.font("DejaVu Sans", 13);
        String[][] cases = {{"aaaa", "bbbb"}, {"aaaa ", "bbbb"}, {"aaaa", ",bbb"}, {"aaaa", " bbbb"}, {"aaaa", "-bbb"}, {"(", "bbbb"}};
        VBox box = new VBox();
        List<TextFlow> flows = new ArrayList<>();
        for (String[] c : cases)
            for (double width : new double[] {60, 90}) {
                Text a = new Text(c[0]); a.setFont(font);
                Text b = new Text(c[1]); b.setFont(font);
                TextFlow flow = new TextFlow(a, new Rectangle(30, 10, Color.RED), b);
                flow.setPrefWidth(width); flow.setMaxWidth(width);
                box.getChildren().add(flow);
                flows.add(flow);
            }
        box.setFillWidth(false);
        stage.setScene(new Scene(box, 300, 900));
        stage.show();
        box.applyCss();
        box.layout();
        int i = 0;
        for (TextFlow flow : flows) {
            Text a = (Text) flow.getChildren().get(0), b = (Text) flow.getChildren().get(2);
            Node rect = flow.getChildren().get(1);
            int length = a.getText().length() + 1 + b.getText().length();
            StringBuilder s = new StringBuilder("'" + a.getText() + "' rect '" + b.getText() + "' width " + (int) flow.getPrefWidth() + ": rect at " + n(rect.getLayoutX()) + "," + n(rect.getLayoutY()) + " lines of positions");
            for (int p = 0; p < length; p++) {
                PathElement[] caret = flow.caretShape(p, true);
                s.append(" ").append(n(((MoveTo) caret[0]).getY()));
            }
            System.out.println(s);
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
