import javafx.application.*;
import javafx.scene.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.nio.file.*;

/**
 * Where a relative url() of a style sheet points: a sheet in dir/sheets/ names "../img/a.png", "img2/b.png" and an
 * absolute path; an inline style names "c.png". Prints the url of each image that results, relative to dir.
 */
public class CssUrlLab extends Application {
    public void start(Stage stage) throws Exception {
        String dir = getParameters().getRaw().get(0);
        Path sheets = Paths.get(dir, "sheets");
        Files.createDirectories(sheets);
        Files.writeString(sheets.resolve("a.css"),
            ".one { -fx-background-image: url(\"../img/a.png\"); }\n"
            + ".two { -fx-border-image-source: url(img2/b.png); -fx-border-image-width: 1; -fx-border-image-slice: 1; }\n"
            + ".three { -fx-background-image: url(\"" + dir + "/img/a.png\"); }\n");
        Region one = new Region(), two = new Region(), three = new Region(), four = new Region();
        one.getStyleClass().add("one");
        two.getStyleClass().add("two");
        three.getStyleClass().add("three");
        four.setStyle("-fx-background-image: url(\"c.png\");");
        Pane root = new Pane(one, two, three, four);
        Scene scene = new Scene(root, 100, 100);
        scene.getStylesheets().add(sheets.resolve("a.css").toUri().toString());
        root.applyCss();
        String base = "file:" + Paths.get(dir).toAbsolutePath() + "/";
        System.out.println("background of .one: " + (one.getBackground() == null || one.getBackground().getImages().isEmpty() ? "none" : one.getBackground().getImages().get(0).getImage().getUrl().replace(base, "<dir>/")));
        System.out.println("border image of .two: " + (two.getBorder() == null || two.getBorder().getImages().isEmpty() ? "none" : two.getBorder().getImages().get(0).getImage().getUrl().replace(base, "<dir>/")));
        System.out.println("background of .three: " + (three.getBackground() == null || three.getBackground().getImages().isEmpty() ? "none" : three.getBackground().getImages().get(0).getImage().getUrl().replace(base, "<dir>/")));
        System.out.println("background of the inline style: " + (four.getBackground() == null || four.getBackground().getImages().isEmpty() ? "none" : four.getBackground().getImages().get(0).getImage().getUrl()));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
