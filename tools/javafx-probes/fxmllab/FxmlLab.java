import java.util.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.fxml.FXMLLoader;
import javafx.geometry.Insets;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class FxmlLab extends Application {
    static void say(String name, Object value) { System.out.println(name + ": " + value); }
    static String color(javafx.scene.paint.Paint paint) { Color c = (Color) paint; return String.format("#%02x%02x%02x/%.2f", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255), c.getOpacity()); }
    @Override
    public void start(Stage stage) throws Exception {
        FXMLLoader loader = new FXMLLoader(FxmlLab.class.getResource("lab.fxml"), ResourceBundle.getBundle("lab"));
        VBox root = loader.load();
        LabController controller = loader.getController();
        Map<String, Object> ns = loader.getNamespace();
        stage.setScene(new Scene(root));
        stage.show();
        Platform.runLater(() -> {
            say("root", root.getClass().getSimpleName() + " id " + root.getId() + " spacing " + root.getSpacing() + " classes " + root.getStyleClass() + " style '" + root.getStyle() + "' padding " + root.getPadding().getTop() + "," + root.getPadding().getRight() + "," + root.getPadding().getBottom() + "," + root.getPadding().getLeft() + " pref " + root.getPrefWidth() + " children " + root.getChildren().size());
            say("root data", root.getUserData() + " properties " + new TreeSet<>(root.getProperties().entrySet().stream().map(e -> e.getKey() + "=" + e.getValue()).toList()) + " stylesheets " + root.getStylesheets().size());
            Label title = (Label) ns.get("title");
            say("title", "'" + title.getText() + "' id " + title.getId() + " vgrow " + VBox.getVgrow(title) + " maxHeight " + title.getMaxHeight() + " fill " + color(title.getTextFill()) + " wrap " + title.isWrapText());
            say("escaped", "'" + ((Label) ns.get("escaped")).getText() + "'");
            say("from define", "'" + ((Label) ns.get("fromDefine")).getText() + "' greeting " + ns.get("greeting"));
            TextField field = (TextField) ns.get("field");
            say("field", "'" + field.getText() + "' prompt '" + field.getPromptText() + "' columns " + field.getPrefColumnCount());
            Label bound = (Label) ns.get("bound");
            say("bound", "'" + bound.getText() + "' is bound " + bound.textProperty().isBound());
            field.setText("changed");
            say("bound after a change", "'" + bound.getText() + "'");
            CheckBox check = (CheckBox) ns.get("check");
            Button button = (Button) ns.get("button");
            say("button", "'" + button.getText() + "' mnemonic parsing " + button.isMnemonicParsing() + " disabled " + button.isDisable() + " default " + button.isDefaultButton() + " margin " + VBox.getMargin(button));
            check.setSelected(false);
            say("button after the check box", "disabled " + button.isDisable() + " check mnemonic parsing " + check.isMnemonicParsing());
            check.setSelected(true);
            ToggleGroup group = (ToggleGroup) ns.get("group");
            say("group", group.getToggles().size() + " toggles, selected " + ((RadioButton) group.getSelectedToggle()).getText() + " id " + ((RadioButton) group.getSelectedToggle()).getId());
            HBox box = (HBox) ((Node) ns.get("one")).getParent();
            say("hbox", "spacing " + box.getSpacing() + " alignment " + box.getAlignment() + " id " + box.getId());
            ComboBox<?> combo = (ComboBox<?>) ns.get("combo");
            say("combo", "items " + combo.getItems() + " value " + combo.getValue() + " (" + combo.getValue().getClass().getSimpleName() + ") rows " + combo.getVisibleRowCount());
            GridPane grid = (GridPane) ns.get("grid");
            Node cell = grid.getChildren().get(0);
            say("grid", "gaps " + grid.getHgap() + "," + grid.getVgap() + " constraints " + grid.getColumnConstraints().size() + " first percent " + grid.getColumnConstraints().get(0).getPercentWidth() + " " + grid.getColumnConstraints().get(0).getHalignment() + " second " + grid.getColumnConstraints().get(1).getHgrow() + " min " + grid.getColumnConstraints().get(1).getMinWidth());
            say("cell", "column " + GridPane.getColumnIndex(cell) + " row " + GridPane.getRowIndex(cell) + " span " + GridPane.getColumnSpan(cell) + " halignment " + GridPane.getHalignment(cell));
            Rectangle rect = (Rectangle) ns.get("rect");
            say("rect", rect.getWidth() + "x" + rect.getHeight() + " arc " + rect.getArcWidth() + " fill " + color(rect.getFill()) + " stroke " + color(rect.getStroke()) + " row " + GridPane.getRowIndex(rect) + " column " + GridPane.getColumnIndex(rect));
            Slider slider = (Slider) ns.get("slider");
            say("slider", slider.getMin() + ".." + slider.getMax() + " value " + slider.getValue() + " block " + slider.getBlockIncrement() + " ticks " + slider.isShowTickMarks() + " " + slider.getOrientation());
            ListView<?> list = (ListView<?>) ns.get("list");
            say("list", "pref height " + list.getPrefHeight() + " placeholder " + ((Label) list.getPlaceholder()).getText());
            TabPane tabs = (TabPane) ns.get("tabs");
            say("tabs", tabs.getTabs().size() + " " + tabs.getTabClosingPolicy() + " " + tabs.getSide() + " first '" + tabs.getTabs().get(0).getText() + "' closable " + tabs.getTabs().get(0).isClosable() + " content " + ((Label) tabs.getTabs().get(0).getContent()).getText() + " second disabled " + tabs.getTabs().get(1).isDisable());
            say("namespace", new TreeSet<>(ns.keySet()));
            button.fire();
            field.fireEvent(new javafx.event.ActionEvent());
            say("controller", controller.log.toString().trim());
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
