import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.Stage;

public class ProbeTitledContent extends Application {
    static void show(String name, TitledPane pane) {
        Region content = (Region) pane.lookup(".content");
        Node inner = pane.getContent();
        System.out.println(name + ": pane " + pane.getWidth() + "x" + pane.getHeight() + " pref " + pane.prefWidth(-1) + "x" + pane.prefHeight(-1) + ", .content insets " + content.getInsets() + " padding " + content.getPadding()
            + ", content node at " + inner.getBoundsInParent().getMinX() + "," + inner.getBoundsInParent().getMinY() + " size " + inner.getBoundsInParent().getWidth() + "x" + inner.getBoundsInParent().getHeight()
            + (inner instanceof Region r ? " its padding " + r.getPadding() : "") + " .content at y " + content.getBoundsInParent().getMinY());
    }
    @Override
    public void start(Stage stage) {
        TitledPane box = new TitledPane("VBox", new VBox(8, new Label("Proxy"), new TextField()));
        TitledPane label = new TitledPane("Label", new Label("x"));
        TitledPane pane = new TitledPane("Pane", new Pane());
        TitledPane button = new TitledPane("Button", new Button("b"));
        TitledPane grid = new TitledPane("Grid", new GridPane());
        TitledPane list = new TitledPane("List", new ListView<String>());
        TitledPane scroll = new TitledPane("Scroll", new ScrollPane(new Label("s")));
        TitledPane inAccordion = new TitledPane("In accordion", new VBox(8, new Label("Proxy")));
        Accordion accordion = new Accordion(inAccordion);
        accordion.setExpandedPane(inAccordion);
        stage.setScene(new Scene(new VBox(box, label, pane, button, grid, list, scroll, accordion), 300, 900));
        stage.show();
        Platform.runLater(() -> {
            show("VBox", box);
            show("Label", label);
            show("Pane", pane);
            show("Button", button);
            show("Grid", grid);
            show("List", list);
            show("Scroll", scroll);
            show("In accordion", inAccordion);
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
