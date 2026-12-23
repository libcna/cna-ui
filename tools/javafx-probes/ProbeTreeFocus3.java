import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;
import javafx.util.Duration;

public class ProbeTreeFocus3 extends Application {
    static TreeItem<String> root(boolean expanded, boolean children) {
        TreeItem<String> root = new TreeItem<>("root");
        if (children) {
            root.getChildren().add(new TreeItem<>("a"));
            root.getChildren().add(new TreeItem<>("b"));
        }
        root.setExpanded(expanded);
        return root;
    }
    static void after(Runnable action) {
        PauseTransition pause = new PauseTransition(Duration.millis(300));
        pause.setOnFinished(e -> action.run());
        pause.play();
    }
    @Override
    public void start(Stage stage) {
        TreeView<String> p1 = new TreeView<>(root(false, false)), p2 = new TreeView<>(root(true, false)), p3 = new TreeView<>(root(true, true)), p4 = new TreeView<>(root(true, true));
        TreeTableView<String> q1 = new TreeTableView<>(root(false, false)), q3 = new TreeTableView<>(root(true, true));
        q1.getColumns().add(new TreeTableColumn<String, String>("x"));
        q3.getColumns().add(new TreeTableColumn<String, String>("x"));
        for (TreeView<String> each : new TreeView[] {p1, p2, p3, p4})
            each.setShowRoot(false);
        q1.setShowRoot(false);
        q3.setShowRoot(false);
        System.out.println("empty hidden roots before show: " + p1.getFocusModel().getFocusedIndex() + " " + p2.getFocusModel().getFocusedIndex() + " " + q1.getFocusModel().getFocusedIndex() + ", expanded " + p1.getRoot().isExpanded());
        stage.setScene(new Scene(new HBox(new Button("first"), p1, p2, p3, p4, q1, q3), 1200, 200));
        stage.show();
        after(() -> {
            System.out.println("shown, empty: collapsed root " + p1.getFocusModel().getFocusedIndex() + ", expanded root " + p2.getFocusModel().getFocusedIndex() + ", tree table " + q1.getFocusModel().getFocusedIndex());
            for (TreeItem<String> r : java.util.List.of(p1.getRoot(), p2.getRoot(), q1.getRoot())) {
                r.getChildren().add(new TreeItem<>("a"));
                r.getChildren().add(new TreeItem<>("b"));
            }
            System.out.println("children added: collapsed root " + p1.getFocusModel().getFocusedIndex() + ", expanded root " + p2.getFocusModel().getFocusedIndex() + ", tree table " + q1.getFocusModel().getFocusedIndex());
            p3.setRoot(root(false, true));
            p4.setRoot(root(true, true));
            q3.setRoot(root(false, true));
            System.out.println("new root: collapsed " + p3.getFocusModel().getFocusedIndex() + ", expanded " + p4.getFocusModel().getFocusedIndex() + ", tree table collapsed " + q3.getFocusModel().getFocusedIndex());
            after(() -> {
                System.out.println("a moment later, children added: collapsed root " + p1.getFocusModel().getFocusedIndex() + ", expanded root " + p2.getFocusModel().getFocusedIndex() + ", tree table " + q1.getFocusModel().getFocusedIndex());
                System.out.println("a moment later, new root: collapsed " + p3.getFocusModel().getFocusedIndex() + ", expanded " + p4.getFocusModel().getFocusedIndex() + ", tree table collapsed " + q3.getFocusModel().getFocusedIndex());
                p1.getSelectionModel().select(1);
                p1.getRoot().getChildren().add(0, new TreeItem<>("before"));
                System.out.println("row selected, one added before: selected " + p1.getSelectionModel().getSelectedIndex() + " focused " + p1.getFocusModel().getFocusedIndex());
                Platform.exit();
            });
        });
    }
    public static void main(String[] args) { launch(args); }
}
