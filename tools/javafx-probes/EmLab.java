import java.nio.file.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

/** How lengths of style sheets become pixels: units and rounding. */
public class EmLab extends Application {
    @Override public void start(Stage stage) throws Exception {
        String[] lengths = {"0.333333em", "0.333em", "0.666667em", "0.25em", "0.05em", "0.04em", "1.167em", "2em", "1ex", "0.5ex", "3.26px", "3.25px", "3.24", "10pt", "0.1in", "1cm", "5mm", "1pc", "33.33%", "1.05em", "0.3846em", "0.38em", "-0.25em"};
        StringBuilder css = new StringBuilder();
        for (int i = 0; i < lengths.length; ++i) css.append(".r").append(i).append(" { -fx-padding: ").append(lengths[i]).append("; -fx-min-width: ").append(lengths[i]).append("; }\n");
        css.append(".big { -fx-font-size: 20px; } .f1 { -fx-font-size: 1.167em; } .f2 { -fx-font-size: 0.917em; } .f3 { -fx-font-size: 10pt; } .f4 { -fx-font-size: 133.3%; } .arc { -fx-arc-width: 0.333333em; -fx-stroke-width: 0.333333em; }\n");
        Path f = Files.createTempFile("em", ".css"); Files.writeString(f, css.toString());
        VBox root = new VBox(), big = new VBox();
        big.getStyleClass().add("big");
        Scene scene = new Scene(new VBox(root, big), 400, 400);
        scene.getStylesheets().add(f.toUri().toString());
        stage.setScene(scene); stage.show();
        for (int i = 0; i < lengths.length; ++i) {
            Region a = new Region(), b = new Region();
            a.getStyleClass().add("r" + i); b.getStyleClass().add("r" + i);
            root.getChildren().add(a); big.getChildren().add(b);
            scene.getRoot().applyCss();
            System.out.println(lengths[i] + ": at 13px padding " + a.getPadding().getTop() + " min " + a.getMinWidth() + " | at 20px padding " + b.getPadding().getTop() + " min " + b.getMinWidth());
        }
        for (String name : new String[] {"f1", "f2", "f3", "f4"}) {
            Label l = new Label("x"), m = new Label("x");
            l.getStyleClass().add(name); m.getStyleClass().add(name);
            root.getChildren().add(l); big.getChildren().add(m);
            scene.getRoot().applyCss();
            System.out.println("font " + name + ": " + l.getFont().getSize() + " | in 20px " + m.getFont().getSize());
        }
        Rectangle r = new Rectangle(30, 30); r.getStyleClass().add("arc"); root.getChildren().add(r); scene.getRoot().applyCss();
        System.out.println("shape: arc " + r.getArcWidth() + " stroke " + r.getStrokeWidth());
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
