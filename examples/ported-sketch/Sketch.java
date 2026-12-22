// SPDX-License-Identifier: MIT
// The JavaFX original of main.cpp, written for this project: shapes drawn with the mouse, a list of them, tools,
// colours, an animation and keyboard shortcuts. See docs/development/porting.md.
import javafx.animation.Animation;
import javafx.animation.KeyFrame;
import javafx.animation.KeyValue;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.beans.binding.Bindings;
import javafx.beans.property.ObjectProperty;
import javafx.beans.property.SimpleObjectProperty;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.collections.ObservableList;
import javafx.geometry.Insets;
import javafx.geometry.Orientation;
import javafx.geometry.Point2D;
import javafx.scene.Cursor;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.ColorPicker;
import javafx.scene.control.ContextMenu;
import javafx.scene.control.Label;
import javafx.scene.control.ListCell;
import javafx.scene.control.ListView;
import javafx.scene.control.MenuItem;
import javafx.scene.control.Separator;
import javafx.scene.control.Slider;
import javafx.scene.control.SplitPane;
import javafx.scene.control.ToggleButton;
import javafx.scene.control.ToggleGroup;
import javafx.scene.control.ToolBar;
import javafx.scene.control.Tooltip;
import javafx.scene.input.KeyCode;
import javafx.scene.input.MouseButton;
import javafx.scene.layout.BorderPane;
import javafx.scene.layout.Pane;
import javafx.scene.paint.Color;
import javafx.scene.shape.Circle;
import javafx.scene.shape.Line;
import javafx.scene.shape.Rectangle;
import javafx.scene.shape.Shape;
import javafx.stage.Stage;
import javafx.util.Duration;

public class Sketch extends Application {
    private enum Tool { SELECT, RECTANGLE, CIRCLE, LINE }

    private final ObservableList<Shape> shapes = FXCollections.observableArrayList();
    private final ObjectProperty<Shape> selected = new SimpleObjectProperty<>();
    private final Pane canvas = new Pane();
    private final ColorPicker color = new ColorPicker(Color.CORNFLOWERBLUE);
    private final Slider width = new Slider(1, 12, 3);
    private Tool tool = Tool.RECTANGLE;
    private Point2D start;
    private Shape drawn;
    private Timeline pulse;

    @Override
    public void start(Stage stage) {
        // Tools: exactly one is on.
        ToggleGroup tools = new ToggleGroup();
        ToolBar toolBar = new ToolBar();
        for (Tool each : Tool.values()) {
            ToggleButton button = new ToggleButton(each.name().charAt(0) + each.name().substring(1).toLowerCase());
            button.setToggleGroup(tools);
            button.setUserData(each);
            button.setSelected(each == tool);
            button.setTooltip(new Tooltip("Tool: " + button.getText()));
            toolBar.getItems().add(button);
        }
        tools.selectedToggleProperty().addListener((observable, old, toggle) -> {
            if (toggle == null)
                old.setSelected(true); // one stays on
            else
                tool = (Tool) toggle.getUserData();
            canvas.setCursor(tool == Tool.SELECT ? Cursor.DEFAULT : Cursor.CROSSHAIR);
        });
        width.setShowTickMarks(true);
        width.setMajorTickUnit(1);
        width.setPrefWidth(120);
        Label widthLabel = new Label();
        widthLabel.textProperty().bind(Bindings.format("%.0f px", width.valueProperty()));
        Button clear = new Button("Clear");
        clear.disableProperty().bind(Bindings.isEmpty(shapes));
        clear.setOnAction(event -> shapes.clear());
        toolBar.getItems().addAll(new Separator(Orientation.VERTICAL), color, width, widthLabel, new Separator(Orientation.VERTICAL), clear);

        // The canvas shows the shapes of the list, in its order.
        canvas.setStyle("-fx-background-color: white;");
        canvas.setCursor(Cursor.CROSSHAIR);
        shapes.addListener((ListChangeListener<Shape>) change -> {
            canvas.getChildren().setAll(shapes);
            if (!shapes.contains(selected.get()))
                selected.set(null);
        });
        canvas.setOnMousePressed(event -> {
            if (event.getButton() != MouseButton.PRIMARY)
                return;
            start = new Point2D(event.getX(), event.getY());
            if (tool == Tool.SELECT) {
                Node hit = event.getPickResult().getIntersectedNode();
                selected.set(hit instanceof Shape ? (Shape) hit : null);
                return;
            }
            drawn = switch (tool) {
                case RECTANGLE -> new Rectangle(start.getX(), start.getY(), 0, 0);
                case CIRCLE -> new Circle(start.getX(), start.getY(), 0);
                default -> new Line(start.getX(), start.getY(), start.getX(), start.getY());
            };
            drawn.setStroke(color.getValue());
            drawn.setStrokeWidth(width.getValue());
            drawn.setFill(drawn instanceof Line ? null : color.getValue().deriveColor(0, 1, 1, 0.3));
            shapes.add(drawn);
        });
        canvas.setOnMouseDragged(event -> {
            if (start == null)
                return;
            double x = event.getX(), y = event.getY();
            if (tool == Tool.SELECT && selected.get() != null) {
                selected.get().setTranslateX(selected.get().getTranslateX() + x - start.getX());
                selected.get().setTranslateY(selected.get().getTranslateY() + y - start.getY());
                start = new Point2D(x, y);
            } else if (drawn instanceof Rectangle rectangle) {
                rectangle.setX(Math.min(x, start.getX()));
                rectangle.setY(Math.min(y, start.getY()));
                rectangle.setWidth(Math.abs(x - start.getX()));
                rectangle.setHeight(Math.abs(y - start.getY()));
            } else if (drawn instanceof Circle circle) {
                circle.setRadius(start.distance(x, y));
            } else if (drawn instanceof Line line) {
                line.setEndX(x);
                line.setEndY(y);
            }
        });
        canvas.setOnMouseReleased(event -> {
            if (drawn != null)
                selected.set(drawn);
            drawn = null;
            start = null;
        });

        // The list names the shapes; its selection and the selected shape follow each other.
        ListView<Shape> list = new ListView<>(shapes);
        list.setCellFactory(view -> new ListCell<>() {
            @Override
            protected void updateItem(Shape item, boolean empty) {
                super.updateItem(item, empty);
                if (empty || item == null) {
                    setText(null);
                    setGraphic(null);
                } else {
                    setText(item.getClass().getSimpleName() + " " + (getIndex() + 1));
                    Rectangle swatch = new Rectangle(12, 12);
                    swatch.fillProperty().bind(item.strokeProperty());
                    setGraphic(swatch);
                }
            }
        });
        list.getSelectionModel().selectedItemProperty().addListener((observable, old, item) -> selected.set(item));
        MenuItem delete = new MenuItem("Delete");
        delete.setOnAction(event -> shapes.remove(selected.get()));
        MenuItem toFront = new MenuItem("Bring to front");
        toFront.setOnAction(event -> {
            Shape shape = selected.get();
            shapes.remove(shape);
            shapes.add(shape);
            selected.set(shape);
        });
        list.setContextMenu(new ContextMenu(toFront, delete));

        // The selected shape pulses.
        selected.addListener((observable, old, shape) -> {
            if (pulse != null)
                pulse.stop();
            if (old != null)
                old.setOpacity(1);
            list.getSelectionModel().select(shape);
            if (shape == null)
                return;
            pulse = new Timeline(new KeyFrame(Duration.ZERO, new KeyValue(shape.opacityProperty(), 1.0)),
                                 new KeyFrame(Duration.millis(500), new KeyValue(shape.opacityProperty(), 0.4)));
            pulse.setAutoReverse(true);
            pulse.setCycleCount(Animation.INDEFINITE);
            pulse.play();
        });

        Label status = new Label();
        status.setPadding(new Insets(3, 8, 3, 8));
        status.textProperty().bind(Bindings.when(selected.isNull()).then("Nothing selected").otherwise("Delete removes the selected shape")
                                       .concat(Bindings.size(shapes).asString(" - %d shapes")));

        SplitPane split = new SplitPane(canvas, list);
        split.setDividerPositions(0.75);
        BorderPane root = new BorderPane(split, toolBar, null, status, null);
        Scene scene = new Scene(root, 800, 480);
        scene.setOnKeyPressed(event -> {
            if (event.getCode() == KeyCode.DELETE && selected.get() != null)
                shapes.remove(selected.get());
            else if (event.getCode() == KeyCode.ESCAPE)
                selected.set(null);
        });
        stage.setTitle("Sketch");
        stage.setScene(scene);
        stage.show();
    }

    public static void main(String[] args) {
        launch(args);
    }
}
