import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

public class DeriveLab extends Application {
    @Override
    public void start(Stage stage) {
        String[] colors = {"#808080", "#404040", "#c0c0c0", "#000000", "#ffffff", "#ff0000", "#336699", "#ece9d8", "#0096c9"};
        int[] percents = {50, 20, 100, -50, -20, -100, 0, 150};
        VBox root = new VBox();
        java.util.List<Pane> panes = new java.util.ArrayList<>();
        java.util.List<String> names = new java.util.ArrayList<>();
        for (String c : colors)
            for (int p : percents) {
                Pane pane = new Pane();
                pane.setStyle("-fx-background-color: derive(" + c + ", " + p + "%);");
                panes.add(pane); names.add(c + " " + p);
                root.getChildren().add(pane);
            }
        stage.setScene(new Scene(root, 100, 100));
        stage.show();
        Platform.runLater(() -> {
            StringBuilder line = new StringBuilder();
            for (int i = 0; i < panes.size(); ++i) {
                Color c = (Color) panes.get(i).getBackground().getFills().get(0).getFill();
                line.append(names.get(i) + "=" + String.format("%02x%02x%02x", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255)) + ((i + 1) % percents.length == 0 ? "\n" : "; "));
            }
            System.out.print(line);
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
