import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class ProbeTabText extends Application {
    @Override
    public void start(Stage stage) {
        TabPane tabs = new TabPane(new Tab("General"), new Tab("Appearance"), new Tab("i"));
        tabs.setTabClosingPolicy(TabPane.TabClosingPolicy.UNAVAILABLE);
        stage.setScene(new Scene(new VBox(tabs), 600, 200));
        stage.show();
        Platform.runLater(() -> {
            for (String s : new String[] {"General", "Appearance", "i"})
                System.out.println(s + " text width " + new Text(s).getLayoutBounds().getWidth() + " label pref " + new Label(s).prefWidth(-1));
            for (Node tab : tabs.lookupAll(".tab")) {
                Region region = (Region) tab;
                Region container = (Region) tab.lookup(".tab-container");
                Node label = tab.lookup(".tab-label");
                System.out.println("tab " + region.getWidth() + "x" + region.getHeight() + " insets " + region.getInsets() + "; container " + (container == null ? "none" : container.getWidth() + " insets " + container.getInsets())
                    + "; label " + label.getBoundsInParent().getWidth() + "x" + label.getBoundsInParent().getHeight() + " at " + label.getBoundsInParent().getMinX());
            }
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
