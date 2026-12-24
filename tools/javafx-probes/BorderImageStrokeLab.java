import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.SnapshotParameters;
import javafx.scene.image.WritableImage;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Pane;
import javafx.stage.Stage;

/** Whether the strokes of a border are drawn when it has an image too: the pixels on the line of a dashed stroke. */
public class BorderImageStrokeLab extends Application {
    static Pane pane(String style) {
        Pane p = new Pane();
        p.setPrefSize(100, 70);
        p.setStyle(style);
        return p;
    }
    @Override public void start(Stage stage) {
        String url = new java.io.File(System.getProperty("user.dir") + "/borderimage/border.png").toURI().toString();
        String stroke = "-fx-border-color: black; -fx-border-width: 1; -fx-border-style: solid inside;";
        String images = "-fx-border-image-source: url('" + url + "'); -fx-border-image-slice: 9; -fx-border-image-width: 9; -fx-border-image-insets: 10;";
        Pane strokeOnly = pane(stroke), both = pane(stroke + images);
        HBox root = new HBox(10, strokeOnly, both);
        stage.setScene(new Scene(root));
        stage.show();
        Platform.runLater(() -> {
            for (Pane p : new Pane[] {strokeOnly, both}) {
                WritableImage shot = p.snapshot(new SnapshotParameters(), null);
                System.out.println((p == strokeOnly ? "stroke alone" : "stroke and image")
                    + ": border images " + p.getBorder().getImages().size() + ", strokes " + p.getBorder().getStrokes().size()
                    + ", pixel on the stroke at 50,0 " + shot.getPixelReader().getColor(50, 0) + ", at 0,35 " + shot.getPixelReader().getColor(0, 35));
            }
            Platform.exit();
        });
    }
}
