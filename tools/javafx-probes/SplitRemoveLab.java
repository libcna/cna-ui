import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** Items removed from a SplitPane that is showing: the dividers and the sizes of what stays. */
public class SplitRemoveLab extends Application {
    static Region box(String name) { Region r = new Region(); r.setId(name); return r; }
    static String state(SplitPane split) {
        StringBuilder s = new StringBuilder("dividers " + split.getDividers().size() + " " + Arrays.toString(split.getDividerPositions()) + ", widths");
        for (Node item : split.getItems()) s.append(" ").append(item.getId()).append("=").append(String.format(Locale.US, "%.1f", ((Region) item).getWidth()));
        return s.toString();
    }
    public void start(Stage stage) {
        Region a = box("a"), b = box("b"), c = box("c");
        SplitPane split = new SplitPane(a, b, c);
        stage.setScene(new Scene(split, 400, 100));
        stage.show();
        split.setDividerPositions(0.3, 0.6);
        split.applyCss();
        split.layout();
        System.out.println("three: " + state(split));
        split.getItems().remove(b);
        split.applyCss();
        split.applyCss();
        split.layout();
        System.out.println("b removed: " + state(split));
        split.getItems().remove(c);
        split.applyCss();
        split.layout();
        System.out.println("c removed: " + state(split));
        split.getItems().remove(a);
        split.applyCss();
        split.layout();
        System.out.println("a removed: " + state(split));
        split.getItems().addAll(a, b);
        split.applyCss();
        split.layout();
        System.out.println("a and b added: " + state(split));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
