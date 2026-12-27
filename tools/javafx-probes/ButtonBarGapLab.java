// SPDX-License-Identifier: MIT
// JavaFX 21: the gaps of a ButtonBar with the Linux order L_HE+UNYACBXIO_R for several sets of buttons: its children, their places
// and widths in a bar 700 wide, and the preferred width of the bar.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.ButtonBar;
import javafx.scene.control.ButtonBar.ButtonData;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import java.util.ArrayList;
import java.util.List;

public class ButtonBarGapLab extends Application {
    @Override
    public void start(Stage stage) {
        Object[][] sets = {
                {ButtonData.OK_DONE}, {ButtonData.OK_DONE, ButtonData.CANCEL_CLOSE}, {ButtonData.LEFT, ButtonData.OK_DONE}, {ButtonData.HELP, ButtonData.OK_DONE},
                {ButtonData.OK_DONE, ButtonData.RIGHT}, {ButtonData.LEFT, ButtonData.RIGHT}, {ButtonData.LEFT, ButtonData.HELP}, {ButtonData.BIG_GAP, ButtonData.OK_DONE},
                {ButtonData.OTHER}, {ButtonData.HELP}, {ButtonData.LEFT}, {ButtonData.SMALL_GAP, ButtonData.OK_DONE}, {ButtonData.HELP, ButtonData.OTHER, ButtonData.OK_DONE}};
        VBox root = new VBox();
        List<ButtonBar> bars = new ArrayList<>();
        for (Object[] set : sets) {
            ButtonBar bar = new ButtonBar();
            bar.setMinWidth(700);
            bar.setMaxWidth(700);
            for (Object d : set) {
                Button b = new Button(d.toString());
                ButtonBar.setButtonData(b, (ButtonData) d);
                bar.getButtons().add(b);
            }
            bars.add(bar);
            root.getChildren().add(bar);
        }
        stage.setScene(new Scene(root, 720, 700));
        stage.show();
        Platform.runLater(() -> {
            for (ButtonBar bar : bars) {
                StringBuilder line = new StringBuilder();
                for (Node b : bar.getButtons()) line.append(ButtonBar.getButtonData(b)).append(" ");
                line.append("-> pref ").append(bar.prefWidth(-1)).append(":");
                Parent container = (Parent) bar.lookup(".container");
                for (Node n : container.getChildrenUnmodifiable())
                    line.append(String.format(" %s@%.0f+%.0f", n instanceof Button b ? b.getText() : "_", n.getLayoutX(), n.getLayoutBounds().getWidth()));
                System.out.println(line);
            }
            Platform.exit();
        });
    }
}
