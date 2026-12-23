import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.text.*;
import javafx.stage.Stage;
public class FontStyleLab extends Application {
    static void p(Font f) { System.out.println(f.getFamily() + " | " + f.getName() + " | " + f.getStyle() + " | " + f.getSize()); }
    @Override public void start(Stage s) {
        p(Font.getDefault());
        p(Font.font("System", FontWeight.BOLD, 13));
        p(Font.font("System", FontPosture.ITALIC, 13));
        p(Font.font("System", FontWeight.BOLD, FontPosture.ITALIC, 13));
        p(Font.font("DejaVu Sans", 13));
        p(Font.font("DejaVu Sans", FontWeight.BOLD, 13));
        p(Font.font("DejaVu Sans", FontPosture.ITALIC, 13));
        p(Font.font("DejaVu Sans", FontWeight.BOLD, FontPosture.ITALIC, 13));
        p(Font.font("DejaVu Sans", FontWeight.LIGHT, 13));
        p(Font.font("Monospaced", 13));
        p(Font.font("Serif", FontWeight.BOLD, 13));
        p(Font.font("SansSerif", 13));
        p(Font.font("No Such Family", 13));
        p(new Font("DejaVu Sans Bold", 13));
        p(new Font("Nothing", 13));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
