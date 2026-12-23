import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;
import javafx.util.Duration;

public class ProbeTreeFocus2 extends Application {
    static TreeItem<String> root(boolean expanded, boolean childExpanded) {
        TreeItem<String> root = new TreeItem<>("root");
        TreeItem<String> a = new TreeItem<>("a");
        a.getChildren().add(new TreeItem<>("a1"));
        a.setExpanded(childExpanded);
        root.getChildren().add(a);
        root.getChildren().add(new TreeItem<>("b"));
        root.setExpanded(expanded);
        return root;
    }
    static TreeTableView<String> table(TreeItem<String> root, boolean show) {
        TreeTableView<String> view = new TreeTableView<>(root);
        view.getColumns().add(new TreeTableColumn<String, String>("x"));
        view.setShowRoot(show);
        return view;
    }
    @Override
    public void start(Stage stage) {
        TreeTableView<String> v1 = table(root(false, true), false), v2 = table(root(true, true), false), v3 = table(root(false, false), false), v4 = table(root(true, true), true), v5 = table(root(false, true), true);
        TreeView<String> t1 = new TreeView<>(root(false, true)), t2 = new TreeView<>(root(true, true)), t4 = new TreeView<>(root(true, true));
        t1.setShowRoot(false);
        t2.setShowRoot(false);
        Button first = new Button("first");
        stage.setScene(new Scene(new HBox(first, v1, v2, v3, v4, v5, t1, t2, t4), 1200, 200));
        stage.show();
        PauseTransition pause = new PauseTransition(Duration.millis(400));
        pause.setOnFinished(e -> {
            System.out.println("tree table, hidden root that was collapsed, expanded child: " + v1.getFocusModel().getFocusedIndex());
            System.out.println("tree table, hidden root that was expanded: " + v2.getFocusModel().getFocusedIndex());
            System.out.println("tree table, hidden root that was collapsed, collapsed child: " + v3.getFocusModel().getFocusedIndex());
            System.out.println("tree table, shown expanded root: " + v4.getFocusModel().getFocusedIndex());
            System.out.println("tree table, shown collapsed root: " + v5.getFocusModel().getFocusedIndex());
            System.out.println("tree, hidden root that was collapsed: " + t1.getFocusModel().getFocusedIndex());
            System.out.println("tree, hidden root that was expanded: " + t2.getFocusModel().getFocusedIndex());
            System.out.println("tree, shown expanded root: " + t4.getFocusModel().getFocusedIndex());
            Platform.exit();
        });
        pause.play();
    }
    public static void main(String[] args) { launch(args); }
}
