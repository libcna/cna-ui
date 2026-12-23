import javafx.application.*;
import javafx.scene.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Paint;
import javafx.stage.*;

/** How the stops of a CSS linear-gradient (in a style and in Paint.valueOf) with lengths, bare numbers and percentages are read: the paint a region gets. */
public class GradientStopLab extends Application {
    public void start(Stage stage) {
        String[] styles = {
            "linear-gradient(to bottom, black 60, #141414 60.1%, black 100%)",
            "linear-gradient(to bottom, red 60, blue 100%)",
            "linear-gradient(to bottom, red 60px, blue 100%)",
            "linear-gradient(to bottom, red 0.5, blue)",
            "linear-gradient(to bottom, red, blue 50, lime)",
            "linear-gradient(to bottom, red 1em, blue)",
            "linear-gradient(from 0px 0px to 0px 100px, red 30, blue 100%)",
            "linear-gradient(to bottom, red 20%, blue 10%)",
            "radial-gradient(radius 50%, red 30, blue)",
            "linear-gradient(to bottom, red 1, blue)",
            "linear-gradient(to bottom, red 0, blue 1)",
            "linear-gradient(to bottom, red 1.5, blue)",
            "linear-gradient(to bottom, red -0.2, blue)",
            "linear-gradient(to bottom, red 150%, blue)",
            "linear-gradient(to bottom, red -20%, blue)",
            "linear-gradient(to bottom, red, blue, lime)",
            "linear-gradient(to bottom, red 60)",
            "linear-gradient(to bottom, red 60, blue 70)",
            "linear-gradient(to bottom, red, blue 30%, lime, yellow 90%)",
            "linear-gradient(to bottom, red 2, blue 3, lime 100%)",
            "linear-gradient(to bottom, red 2, blue 0.5)",
            "linear-gradient(to bottom, red 0.2, blue 2, lime 0.8)",
            "linear-gradient(to bottom, red 0.2, blue 2)",
            "linear-gradient(to bottom, red 0.2, blue 2, lime 3)",
            "linear-gradient(to bottom, red 2, blue)",
            "linear-gradient(to bottom, red, blue 2)",
            "linear-gradient(to bottom, red 0.5, blue 0.3)",
            "linear-gradient(to bottom, red 50%, blue 0.3)",
            "linear-gradient(to bottom, red 0.5, blue 1.2, lime 1.1)",
            "linear-gradient(to bottom, red 0.3, blue 0.3, lime 0.3, yellow)",
            "linear-gradient(to bottom, red 1, blue 1, lime 1)",
            "linear-gradient(to bottom, red 0, blue 0, lime)",
            "linear-gradient(to bottom, red, green, blue, white)",
            "linear-gradient(to bottom, red 10%, green, blue, white 70%)",
            "linear-gradient(to bottom, red 0.1, green, blue, white 0.7)",
            "linear-gradient(to bottom, red 15%, green, blue, yellow, white 85%)",
        };
        VBox box = new VBox();
        for (String style : styles) {
            Region region = new Region();
            region.setPrefSize(100, 200);
            region.setStyle("-fx-background-color: " + style + ";");
            box.getChildren().add(region);
        }
        stage.setScene(new Scene(box, 200, 600));
        stage.show();
        box.applyCss();
        for (int i = 0; i < styles.length; i++) {
            Region region = (Region) box.getChildren().get(i);
            String parsed;
            try {
                parsed = String.valueOf(Paint.valueOf(styles[i]));
            } catch (Exception e) {
                parsed = e.getClass().getSimpleName();
            }
            System.out.println(styles[i] + "\n    -> " + (region.getBackground() == null ? "no background" : region.getBackground().getFills().get(0).getFill())
                + "\n    valueOf " + parsed);
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
