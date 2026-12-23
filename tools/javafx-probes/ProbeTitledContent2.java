import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.text.TextFlow;
import javafx.stage.Stage;

public class ProbeTitledContent2 extends Application {
    @Override
    public void start(Stage stage) {
        Region[] contents = {new HBox(), new BorderPane(), new StackPane(), new FlowPane(), new TilePane(), new AnchorPane(), new TextFlow(), new Region(), new VBox(), new Pane() {}, new SplitPane(), new TabPane(), new ToolBar(), new TextArea()};
        VBox root = new VBox();
        for (Region content : contents)
            root.getChildren().add(new TitledPane(content.getClass().getSimpleName(), content));
        VBox padded = new VBox();
        padded.setPadding(new javafx.geometry.Insets(3));
        root.getChildren().add(new TitledPane("own padding", padded));
        ScrollPane inScroll = new ScrollPane(new VBox());
        root.getChildren().add(new TitledPane("scroll", inScroll));
        stage.setScene(new Scene(root, 300, 900));
        stage.show();
        Platform.runLater(() -> {
            StringBuilder text = new StringBuilder();
            for (Region content : contents)
                text.append(content.getClass().getSimpleName() + (content.getClass().getSuperclass().getSimpleName().equals("Pane") && content.getClass().getSimpleName().isEmpty() ? "(subclass of Pane)" : "") + "=" + content.getPadding().getTop() + " ");
            System.out.println(text);
            System.out.println("own padding 3: " + padded.getPadding().getTop() + "; VBox inside a scroll pane inside the content: " + ((Region) inScroll.getContent()).getPadding().getTop());
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
