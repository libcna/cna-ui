import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

public class DeriveLab2 extends Application {
    @Override
    public void start(Stage stage) {
        java.util.List<Pane> panes = new java.util.ArrayList<>();
        java.util.List<String> names = new java.util.ArrayList<>();
        VBox root = new VBox();
        java.util.function.BiConsumer<String, Double> add = (c, p) -> {
            Pane pane = new Pane();
            pane.setStyle("-fx-background-color: derive(" + c + ", " + p + "%);");
            panes.add(pane); names.add(c + " " + p);
            root.getChildren().add(pane);
        };
        // greys in steps of 5 %, at +50 %, +10 % and -50 %
        for (int i = 0; i <= 20; ++i) {
            String grey = String.format("rgb(%d,%d,%d)", Math.round(i * 12.75f), Math.round(i * 12.75f), Math.round(i * 12.75f));
            add.accept(grey, 50.0); add.accept(grey, 10.0); add.accept(grey, -50.0);
        }
        // colours with the same HSB brightness and different luminance, and the other way round
        for (String c : new String[] {"#0000ff", "#00ff00", "#ffff00", "#000080", "#008000", "#800000", "#804000", "#408080", "#202060", "#e0e0ff", "#ff8080", "#102030", "#f0f8ff"}) {
            add.accept(c, 50.0); add.accept(c, 10.0); add.accept(c, -50.0);
        }
        stage.setScene(new Scene(root, 100, 100));
        stage.show();
        Platform.runLater(() -> {
            StringBuilder line = new StringBuilder();
            for (int i = 0; i < panes.size(); ++i) {
                Color c = (Color) panes.get(i).getBackground().getFills().get(0).getFill();
                line.append(names.get(i) + " = " + String.format("%.4f %.4f %.4f", c.getRed(), c.getGreen(), c.getBlue()) + ((i + 1) % 3 == 0 ? "\n" : " | "));
            }
            System.out.print(line);
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
