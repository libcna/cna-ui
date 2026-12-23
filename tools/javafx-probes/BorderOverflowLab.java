import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.Label;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** Where a BorderPane puts a center, a top and a right that do not fit: a center whose least width is larger than the room. */
public class BorderOverflowLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static Region box(double min, double pref) { Region r = new Region(); r.setMinWidth(min); r.setPrefWidth(pref); r.setPrefHeight(50); return r; }
    public void start(Stage stage) {
        Region tree = box(200, 236), sample = box(760, 760), side = box(100, 150);
        Label title = new Label("Title");
        StackPane area = new StackPane(sample);
        BorderPane right = new BorderPane(area, title, side, null, null);
        BorderPane outer = new BorderPane(right, null, null, null, tree);
        StackPane stackOnly = new StackPane(box(760, 760));
        VBox box = new VBox(outer, new Pane(stackOnly));
        stage.setScene(new Scene(box, 900, 300));
        stage.show();
        box.applyCss();
        box.layout();
        stackOnly.resize(500, 60);
        stackOnly.layout();
        for (var e : new LinkedHashMap<String, Region>() {{ put("tree", tree); put("right", right); put("title", title); put("area", area); put("sample", sample); put("side", side); }}.entrySet())
            System.out.println(e.getKey() + " at " + n(e.getValue().getLayoutX()) + " width " + n(e.getValue().getWidth()));
        Region inner = (Region) stackOnly.getChildren().get(0);
        System.out.println("stack 500 wide: child at " + n(inner.getLayoutX()) + " width " + n(inner.getWidth()));
        // The same BorderPane as the root of a scene that is narrower than its least width.
        Region tree2 = box(200, 236), sample2 = box(760, 760), side2 = box(100, 150);
        BorderPane right2 = new BorderPane(new StackPane(sample2), new Label("Title"), side2, null, null);
        BorderPane outer2 = new BorderPane(right2, null, null, null, tree2);
        Stage second = new Stage();
        second.setScene(new Scene(outer2, 900, 300));
        second.show();
        outer2.applyCss();
        outer2.layout();
        System.out.println("as root 900 wide: outer width " + n(outer2.getWidth()) + ", tree at " + n(tree2.getLayoutX()) + " width " + n(tree2.getWidth()) + ", right at "
            + n(right2.getLayoutX()) + " width " + n(right2.getWidth()));
        // And one that is too low: a center whose least height is larger than the room between top and bottom.
        Region top3 = box(10, 10), bottom3 = box(10, 10), center3 = box(10, 10), left3 = box(30, 30);
        top3.setPrefHeight(40); bottom3.setPrefHeight(30); center3.setMinHeight(400); center3.setPrefHeight(400); left3.setPrefHeight(100);
        BorderPane outer3 = new BorderPane(center3, top3, null, bottom3, left3);
        Stage third = new Stage();
        third.setScene(new Scene(outer3, 300, 200));
        third.show();
        outer3.applyCss();
        outer3.layout();
        System.out.println("as root 200 high: center at " + n(center3.getLayoutX()) + "," + n(center3.getLayoutY()) + " size " + n(center3.getWidth()) + "x" + n(center3.getHeight())
            + ", left at " + n(left3.getLayoutY()) + " height " + n(left3.getHeight()) + ", bottom at " + n(bottom3.getLayoutY()));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
