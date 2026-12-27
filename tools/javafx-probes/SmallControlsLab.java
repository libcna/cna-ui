// SPDX-License-Identifier: MIT
// JavaFX 21: small behaviours of a Hyperlink, a SplitMenuButton, a PasswordField and a ButtonBar.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.css.PseudoClass;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.Clipboard;
import javafx.scene.input.ClipboardContent;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SmallControlsLab extends Application {
    @Override
    public void start(Stage stage) {
        Hyperlink link = new Hyperlink("link");
        int[] actions = {0};
        link.setOnAction(e -> actions[0]++);
        SplitMenuButton split = new SplitMenuButton(new MenuItem("one"), new MenuItem("two"));
        split.setText("split");
        int[] splitActions = {0};
        split.setOnAction(e -> splitActions[0]++);
        PasswordField password = new PasswordField();
        password.setText("secret");
        ButtonBar bar = new ButtonBar();
        String[] names = {"Help", "Apply", "Cancel", "OK", "Yes", "No", "Back", "Next", "Finish", "Other", "Left", "Right", "Big gap"};
        ButtonBar.ButtonData[] data = {ButtonBar.ButtonData.HELP, ButtonBar.ButtonData.APPLY, ButtonBar.ButtonData.CANCEL_CLOSE, ButtonBar.ButtonData.OK_DONE,
                ButtonBar.ButtonData.YES, ButtonBar.ButtonData.NO, ButtonBar.ButtonData.BACK_PREVIOUS, ButtonBar.ButtonData.NEXT_FORWARD, ButtonBar.ButtonData.FINISH,
                ButtonBar.ButtonData.OTHER, ButtonBar.ButtonData.LEFT, ButtonBar.ButtonData.RIGHT, ButtonBar.ButtonData.BIG_GAP};
        for (int i = 0; i < names.length; i++) {
            Button b = new Button(names[i]);
            ButtonBar.setButtonData(b, data[i]);
            bar.getButtons().add(b);
        }
        VBox root = new VBox(link, split, password, bar);
        stage.setScene(new Scene(root, 900, 300));
        stage.show();
        Platform.runLater(() -> {
            System.out.println("hyperlink: visited " + link.isVisited() + ", :visited " + link.getPseudoClassStates().contains(PseudoClass.getPseudoClass("visited")));
            link.fire();
            System.out.println("after fire: visited " + link.isVisited() + ", :visited " + link.getPseudoClassStates().contains(PseudoClass.getPseudoClass("visited")) + ", actions " + actions[0]);
            link.setVisited(false);
            System.out.println("setVisited(false): :visited " + link.getPseudoClassStates().contains(PseudoClass.getPseudoClass("visited")));
            split.fire();
            System.out.println("split fire: actions " + splitActions[0] + ", showing " + split.isShowing());
            split.show();
            System.out.println("split show: showing " + split.isShowing() + ", actions " + splitActions[0]);
            split.hide();
            System.out.println("split hide: showing " + split.isShowing());
            Clipboard.getSystemClipboard().setContent(java.util.Map.of(javafx.scene.input.DataFormat.PLAIN_TEXT, "before"));
            password.selectAll();
            password.copy();
            System.out.println("password copy: clipboard '" + Clipboard.getSystemClipboard().getString() + "'");
            password.cut();
            System.out.println("password cut: text '" + password.getText() + "', clipboard '" + Clipboard.getSystemClipboard().getString() + "'");
            System.out.println("password text '" + password.getText() + "', characters " + password.getCharacters());
            root.applyCss();
            root.layout();
            StringBuilder order = new StringBuilder("button bar order (" + bar.getButtonOrder() + "):");
            Node container = bar.lookup(".container");
            java.util.List<Node> shown = new java.util.ArrayList<>(((javafx.scene.Parent) container).getChildrenUnmodifiable());
            shown.sort(java.util.Comparator.comparingDouble(Node::getLayoutX));
            for (Node n : shown)
                order.append(n instanceof Button b ? " " + b.getText() : " _").append(String.format("@%.1f+%.1f", n.getLayoutX(), n.getLayoutBounds().getWidth()));
            System.out.println(order);
            System.out.println("children in order: " + ((javafx.scene.Parent) container).getChildrenUnmodifiable().stream().map(n -> n instanceof Button b ? b.getText() : n.getClass().getSimpleName()).toList());
            Platform.exit();
        });
    }
}
