// SPDX-License-Identifier: MIT
// The label inside a MenuButton and a SplitMenuButton of JavaFX 21: its padding, its place and size, those of the arrow
// button, and the colour of its text when the button is styled with -fx-text-fill, when a style sheet styles the label,
// and what a font, a graphic and an alignment of the button make of it. DejaVu Sans 13.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.geometry.Pos;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.ButtonBase;
import javafx.scene.control.ContentDisplay;
import javafx.scene.control.Label;
import javafx.scene.control.MenuButton;
import javafx.scene.control.MenuItem;
import javafx.scene.control.SplitMenuButton;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class MenuButtonLabelLab extends Application {
    static String b(Bounds x) {
        return String.format("%.2f,%.2f %.2fx%.2f", x.getMinX(), x.getMinY(), x.getWidth(), x.getHeight());
    }

    static void show(String name, ButtonBase button) {
        Label label = (Label) button.lookup(".label");
        Node arrow = button.lookup(".arrow-button");
        Text text = (Text) label.lookup(".text");
        System.out.println(name + ": button " + b(button.getLayoutBounds()) + " padding " + button.getPadding() + " pref " + button.prefWidth(-1) + "x" + button.prefHeight(-1)
                + " | label " + b(label.getBoundsInParent()) + " padding " + label.getPadding() + " text '" + label.getText() + "' fill " + text.getFill()
                + " font " + label.getFont().getSize() + " graphic " + (label.getGraphic() != null) + " alignment " + label.getAlignment() + " classes " + label.getStyleClass()
                + " | arrow-button " + b(arrow.getBoundsInParent()) + " padding " + ((Region) arrow).getPadding());
    }

    @Override
    public void start(Stage stage) {
        MenuButton plain = new MenuButton("Menu", null, new MenuItem("a"));
        MenuButton red = new MenuButton("Red");
        red.setStyle("-fx-text-fill: red;");
        MenuButton sheet = new MenuButton("Sheet");
        sheet.getStyleClass().add("blue");
        MenuButton big = new MenuButton("Big");
        big.setStyle("-fx-font-size: 20px;");
        MenuButton graphic = new MenuButton("G", new Region());
        graphic.setContentDisplay(ContentDisplay.TOP);
        MenuButton wide = new MenuButton("Wide");
        wide.setPrefWidth(150);
        wide.setAlignment(Pos.CENTER_RIGHT);
        MenuButton code = new MenuButton("Code");
        code.setTextFill(javafx.scene.paint.Color.GREEN);
        code.setFont(javafx.scene.text.Font.font("DejaVu Sans", 16));
        code.setUnderline(true);
        code.setWrapText(true);
        code.setGraphicTextGap(10);
        code.setTextOverrun(javafx.scene.control.OverrunStyle.CLIP);
        code.setEllipsisString("~");
        code.setLineSpacing(3);
        code.setTextAlignment(javafx.scene.text.TextAlignment.RIGHT);
        code.setMnemonicParsing(false);
        SplitMenuButton split = new SplitMenuButton(new MenuItem("a"));
        split.setText("Split");
        VBox root = new VBox(plain, red, sheet, big, graphic, wide, code, split);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        Scene scene = new Scene(root, 400, 400);
        scene.getStylesheets().add("data:text/css,.blue > .label { -fx-text-fill: blue; }");
        stage.setScene(scene);
        stage.show();
        Platform.runLater(() -> {
            show("plain", plain);
            show("red", red);
            show("sheet", sheet);
            show("big", big);
            show("graphic", graphic);
            show("wide", wide);
            show("code", code);
            Label l = (Label) code.lookup(".label");
            System.out.println("code label: underline " + l.isUnderline() + " wrap " + l.isWrapText() + " gap " + l.getGraphicTextGap() + " overrun " + l.getTextOverrun()
                    + " ellipsis " + l.getEllipsisString() + " lineSpacing " + l.getLineSpacing() + " textAlignment " + l.getTextAlignment() + " mnemonic " + l.isMnemonicParsing()
                    + " textFill " + l.getTextFill() + " font " + l.getFont());
            show("split", split);
            Platform.exit();
        });
    }
}
