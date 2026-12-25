// SPDX-License-Identifier: MIT
// What Font.toString() and Font.loadFont() give in JavaFX 21.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.text.*;
import javafx.stage.Stage;

public class FontTextLab extends Application {
    @Override
    public void start(Stage stage) {
        System.out.println("default: " + Font.getDefault());
        System.out.println("new Text(): " + new Text().getFont());
        System.out.println("Arial 12: " + Font.font("Arial", 12));
        System.out.println("Arial BLACK 12: " + Font.font("Arial", FontWeight.BLACK, 12));
        System.out.println("Arial THIN ITALIC 12: " + Font.font("Arial", FontWeight.THIN, FontPosture.ITALIC, 12));
        System.out.println("DejaVu Sans BOLD 14.5: " + Font.font("DejaVu Sans", FontWeight.BOLD, 14.5));
        System.out.println("System BOLD ITALIC 13: " + Font.font("System", FontWeight.BOLD, FontPosture.ITALIC, 13));
        System.out.println("no such family 20: " + Font.font("No Such Family", 20));
        System.out.println("loadFont(no such file): " + Font.loadFont("file:/no/such/file.ttf", 16));
        System.out.println("loadFont(dejavu): " + Font.loadFont("file:" + System.getProperty("user.dir") + "/../../third_party/dejavu/DejaVuSans.ttf", 16));
        Platform.exit();
    }
}
