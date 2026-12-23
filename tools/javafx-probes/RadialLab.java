import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.stage.Stage;
public class RadialLab extends Application {
    @Override public void start(Stage stage) {
        Region a = new Region(), b = new Region(), c = new Region();
        a.setStyle("-fx-background-color: radial-gradient(radius 50%, red, blue);");
        b.setStyle("-fx-background-color: radial-gradient(center 50% 50%, radius 50%, red, blue);");
        c.setStyle("-fx-background-color: linear-gradient(red, blue), radial-gradient(focus-angle 45deg, radius 10px, reflect, red, blue);");
        StackPane root = new StackPane(a, b, c);
        stage.setScene(new Scene(root, 100, 100));
        stage.show();
        root.applyCss();
        System.out.println(a.getBackground().getFills().get(0).getFill());
        System.out.println(b.getBackground().getFills().get(0).getFill());
        System.out.println(c.getBackground().getFills().get(0).getFill() + " ; " + c.getBackground().getFills().get(1).getFill());
        Platform.exit();
    }
    public static void main(String[] x) { launch(x); }
}
