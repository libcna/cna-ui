// SPDX-License-Identifier: MIT
// The grid lines of a GridPane in JavaFX 21 (setGridLinesVisible(true)): which nodes they are, where they lie, and their
// stroke, width, dashes and other properties; for a 2 by 2 grid of 50 by 30 cells with a gap of 5 and padding 10; whether
// getChildren() holds them, after a child is added, and when they are hidden again.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.layout.GridPane;
import javafx.scene.shape.Line;
import javafx.scene.shape.Rectangle;
import javafx.scene.shape.Shape;
import javafx.stage.Stage;

public class GridLinesLab extends Application {
    static void dump(Node node, String indent) {
        StringBuilder s = new StringBuilder(indent + node.getClass().getSimpleName() + " " + node.getStyleClass() + " managed " + node.isManaged() + " " + node.getBoundsInParent());
        if (node instanceof Line l)
            s.append(String.format(" line %.2f,%.2f -> %.2f,%.2f", l.getStartX(), l.getStartY(), l.getEndX(), l.getEndY()));
        if (node instanceof Shape sh)
            s.append(" stroke ").append(sh.getStroke()).append(" width ").append(sh.getStrokeWidth()).append(" dashes ").append(sh.getStrokeDashArray()).append(" offset ")
                    .append(sh.getStrokeDashOffset()).append(" type ").append(sh.getStrokeType()).append(" cap ").append(sh.getStrokeLineCap()).append(" fill ").append(sh.getFill())
                    .append(" smooth ").append(sh.isSmooth());
        if (node.getOpacity() != 1)
            s.append(" opacity ").append(node.getOpacity());
        System.out.println(s);
        if (node instanceof Parent p)
            for (Node child : p.getChildrenUnmodifiable())
                dump(child, indent + "  ");
    }

    @Override
    public void start(Stage stage) {
        GridPane grid = new GridPane();
        grid.setHgap(5);
        grid.setVgap(5);
        grid.setStyle("-fx-padding: 10;");
        for (int c = 0; c < 2; c++)
            for (int r = 0; r < 2; r++)
                grid.add(new Rectangle(50, 30), c, r);
        grid.setGridLinesVisible(true);
        stage.setScene(new Scene(new Group(grid), 300, 200));
        stage.show();
        Platform.runLater(() -> {
            dump(grid, "");
            System.out.println("getChildren " + grid.getChildren().size() + " last " + grid.getChildren().get(grid.getChildren().size() - 1).getClass().getSimpleName());
            grid.add(new Rectangle(10, 10), 2, 2);
            grid.layout();
            System.out.println("after add: getChildren " + grid.getChildren().size() + " last " + grid.getChildren().get(grid.getChildren().size() - 1).getClass().getSimpleName()
                    + " unmodifiable last " + grid.getChildrenUnmodifiable().get(grid.getChildrenUnmodifiable().size() - 1).getClass().getSimpleName());
            grid.setGridLinesVisible(false);
            System.out.println("hidden: getChildren " + grid.getChildren().size() + " unmodifiable " + grid.getChildrenUnmodifiable().size());
            Platform.exit();
        });
    }
}
