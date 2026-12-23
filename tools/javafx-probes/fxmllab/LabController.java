import javafx.fxml.FXML;
import javafx.scene.control.*;
import javafx.scene.layout.*;

public class LabController {
    @FXML private VBox root;
    @FXML private Label title;
    @FXML private TextField field;
    @FXML private Button button;
    @FXML private ToggleGroup group;
    @FXML private java.util.ResourceBundle resources;
    @FXML private java.net.URL location;
    public StringBuilder log = new StringBuilder();
    @FXML private void initialize() { log.append("initialize: root " + (root != null) + " title '" + title.getText() + "' group " + (group != null) + " resources " + (resources != null) + " location " + (location != null) + "; "); }
    @FXML private void onEnter() { log.append("enter '" + field.getText() + "'; "); }
    @FXML private void onGo(javafx.event.ActionEvent event) { log.append("go from " + ((Button) event.getSource()).getText() + "; "); }
}
