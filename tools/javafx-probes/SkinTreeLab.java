// SPDX-License-Identifier: MIT
// JavaFX 21: the nodes that the skins of some controls are made of, with their style classes, as CSS selectors see them.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SkinTreeLab extends Application {
    static void tree(Node node, int depth, StringBuilder out) {
        if (depth > 6) return;
        out.append("  ".repeat(depth)).append(node.getTypeSelector());
        if (!node.getStyleClass().isEmpty()) out.append(" .").append(String.join(".", node.getStyleClass()));
        if (node.getId() != null) out.append(" #").append(node.getId());
        out.append("\n");
        if (node instanceof Parent p)
            for (Node child : p.getChildrenUnmodifiable()) tree(child, depth + 1, out);
    }

    @Override
    public void start(Stage stage) {
        TextField field = new TextField("text");
        TitledPane titled = new TitledPane("Title", new Label("content"));
        MenuButton menu = new MenuButton("Menu", null, new MenuItem("one"));
        ProgressIndicator progress = new ProgressIndicator(0.4);
        ProgressIndicator spinner = new ProgressIndicator(-1);
        Spinner<Integer> spin = new Spinner<>(0, 9, 3);
        ListView<String> list = new ListView<>(javafx.collections.FXCollections.observableArrayList("a"));
        list.setPrefHeight(60);
        VBox root = new VBox(field, titled, menu, progress, spinner, spin, list);
        stage.setScene(new Scene(root, 300, 600));
        stage.show();
        Platform.runLater(() -> {
            StringBuilder out = new StringBuilder();
            for (Node n : root.getChildren()) tree(n, 0, out);
            System.out.print(out);
            Platform.exit();
        });
    }
}
