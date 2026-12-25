// SPDX-License-Identifier: MIT
// What JavaFX 21 does with scripts in FXML when no script engine is allowed: a language instruction, an fx:script
// element and a script as an event handler.
import java.io.ByteArrayInputStream;
import java.nio.charset.StandardCharsets;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.fxml.FXMLLoader;
import javafx.stage.Stage;

public class FxmlScriptLab extends Application {
    static void attempt(String name, String fxml) {
        try {
            Object root = new FXMLLoader().load(new ByteArrayInputStream(fxml.getBytes(StandardCharsets.UTF_8)));
            System.out.println(name + ": loaded " + root.getClass().getSimpleName());
        } catch (Throwable t) {
            System.out.println(name + ": " + t.getClass().getName() + ": " + t.getMessage().replace('\n', '|'));
        }
    }

    @Override
    public void start(Stage stage) {
        String imports = "<?import javafx.scene.control.Button?><?import javafx.scene.layout.VBox?>";
        attempt("language javascript", "<?language javascript?>" + imports + "<VBox/>");
        attempt("language groovy", "<?language groovy?>" + imports + "<VBox/>");
        attempt("fx:script without a language", imports + "<VBox xmlns:fx=\"http://javafx.com/fxml\"><fx:script>var x = 1;</fx:script></VBox>");
        attempt("script handler without a language", imports + "<VBox xmlns:fx=\"http://javafx.com/fxml\"><Button onAction=\"go()\"/></VBox>");
        attempt("handler of a missing controller", imports + "<VBox xmlns:fx=\"http://javafx.com/fxml\"><Button onAction=\"#go\"/></VBox>");
        Platform.exit();
    }
}
