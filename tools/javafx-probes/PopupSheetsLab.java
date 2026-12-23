import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.nio.file.Path;

/** Which style sheets a context menu and a dialog have when the owner scene's sheets change between showings. */
public class PopupSheetsLab extends Application {
    public void start(Stage stage) {
        String dark = Path.of("popupsheets/dark.css").toUri().toString(), light = Path.of("popupsheets/light.css").toUri().toString();
        Button button = new Button("menu");
        ContextMenu menu = new ContextMenu(new MenuItem("item"));
        Scene scene = new Scene(new StackPane(button), 300, 200);
        stage.setScene(scene);
        stage.show();
        Dialog<String> dialog = new Dialog<>();
        dialog.initOwner(stage);
        dialog.getDialogPane().getButtonTypes().add(ButtonType.OK);
        dialog.getDialogPane().getStylesheets().add(dark); // a sheet of the dialog's own
        for (String[] sheets : new String[][] {{dark}, {light}, {}}) {
            scene.getStylesheets().setAll(sheets);
            menu.show(button, 10, 10);
            System.out.println("owner " + names(scene.getStylesheets()) + ": menu scene " + names(menu.getScene().getStylesheets()) + ", menu root "
                + names(menu.getScene().getRoot().getStylesheets()) + ", menu skin node " + names(menu.getSkin().getNode().getStyleClass()));
            menu.hide();
            dialog.show();
            System.out.println("    dialog scene " + names(dialog.getDialogPane().getScene().getStylesheets()) + ", dialog pane " + names(dialog.getDialogPane().getStylesheets()));
            dialog.hide();
        }
        // A sheet the application puts on the popup's scene itself.
        scene.getStylesheets().setAll(dark);
        menu.show(button, 10, 10);
        menu.hide();
        menu.getScene().getStylesheets().add(light);
        scene.getStylesheets().setAll(dark);
        menu.show(button, 10, 10);
        System.out.println("own sheet on the menu scene, owner [dark.css]: menu scene " + names(menu.getScene().getStylesheets()));
        menu.hide();
        System.out.println("hidden dialog has a scene: " + (dialog.getDialogPane().getScene() != null));
        Platform.exit();
    }
    static String names(java.util.List<String> list) {
        StringBuilder s = new StringBuilder("[");
        for (String item : list) s.append(s.length() > 1 ? ", " : "").append(item.substring(item.lastIndexOf('/') + 1));
        return s.append("]").toString();
    }
    public static void main(String[] args) { launch(args); }
}
