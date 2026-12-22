// SPDX-License-Identifier: MIT
// The JavaFX original of main.cpp, written for this project: tabs with charts that get new data, a form that
// checks its fields, transitions and an animation on a canvas. See docs/development/porting.md.
import java.util.ArrayList;
import java.util.List;
import java.util.Random;
import javafx.animation.AnimationTimer;
import javafx.animation.FadeTransition;
import javafx.animation.Interpolator;
import javafx.animation.KeyFrame;
import javafx.animation.ParallelTransition;
import javafx.animation.RotateTransition;
import javafx.animation.Timeline;
import javafx.animation.TranslateTransition;
import javafx.application.Application;
import javafx.beans.binding.Bindings;
import javafx.beans.binding.BooleanBinding;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.css.PseudoClass;
import javafx.geometry.Insets;
import javafx.geometry.Pos;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.canvas.Canvas;
import javafx.scene.canvas.GraphicsContext;
import javafx.scene.chart.LineChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.chart.PieChart;
import javafx.scene.chart.XYChart;
import javafx.scene.control.Button;
import javafx.scene.control.Label;
import javafx.scene.control.Slider;
import javafx.scene.control.Tab;
import javafx.scene.control.TabPane;
import javafx.scene.control.TextField;
import javafx.scene.control.TextFormatter;
import javafx.scene.layout.ColumnConstraints;
import javafx.scene.layout.GridPane;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Pane;
import javafx.scene.layout.Priority;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import javafx.util.Duration;

public class Dashboard extends Application {
    private static final PseudoClass INVALID = PseudoClass.getPseudoClass("invalid");
    private static final PseudoClass PROBLEM = PseudoClass.getPseudoClass("problem");
    private final Random random = new Random(7);

    @Override
    public void start(Stage stage) {
        TabPane tabs = new TabPane(new Tab("Charts", charts()), new Tab("Form", form()), new Tab("Motion", motion()), new Tab("Canvas", canvas()));
        tabs.setTabClosingPolicy(TabPane.TabClosingPolicy.UNAVAILABLE);
        Scene scene = new Scene(tabs, 720, 460);
        scene.getStylesheets().add(getClass().getResource("dashboard.css").toExternalForm());
        stage.setTitle("Dashboard");
        stage.setScene(scene);
        stage.show();
    }

    /** A line chart that gets a new value every half second, and a pie chart that follows a slider. */
    private Node charts() {
        NumberAxis time = new NumberAxis(0, 20, 5);
        time.setLabel("Seconds");
        NumberAxis load = new NumberAxis(0, 100, 25);
        load.setLabel("Load");
        LineChart<Number, Number> line = new LineChart<>(time, load);
        line.setTitle("Load");
        line.setAnimated(false);
        line.setCreateSymbols(false);
        line.setLegendVisible(false);
        XYChart.Series<Number, Number> series = new XYChart.Series<>();
        line.getData().add(series);
        double[] seconds = {0};
        Timeline feed = new Timeline(new KeyFrame(Duration.millis(500), event -> {
            series.getData().add(new XYChart.Data<>(seconds[0], 20 + random.nextInt(60)));
            seconds[0] += 0.5;
            if (seconds[0] > 20) {
                series.getData().remove(0);
                time.setLowerBound(seconds[0] - 20);
                time.setUpperBound(seconds[0]);
            }
        }));
        feed.setCycleCount(Timeline.INDEFINITE);
        feed.play();

        PieChart.Data used = new PieChart.Data("Used", 30);
        PieChart.Data free = new PieChart.Data("Free", 70);
        PieChart pie = new PieChart(FXCollections.observableArrayList(used, free));
        pie.setTitle("Disk");
        pie.setLabelsVisible(false);
        Slider share = new Slider(0, 100, 30);
        used.pieValueProperty().bind(share.valueProperty());
        free.pieValueProperty().bind(share.valueProperty().multiply(-1).add(100));
        Label shown = new Label();
        shown.textProperty().bind(Bindings.format("%.0f %% used", share.valueProperty()));
        VBox right = new VBox(6, pie, share, shown);
        right.setAlignment(Pos.CENTER);
        right.setPrefWidth(260);
        HBox box = new HBox(10, line, right);
        HBox.setHgrow(line, Priority.ALWAYS);
        box.setPadding(new Insets(10));
        return box;
    }

    /** Fields that are checked while the user types; the button is on when all is well. */
    private Node form() {
        TextField name = new TextField();
        TextField age = new TextField();
        age.setTextFormatter(new TextFormatter<>(change -> change.getControlNewText().matches("\\d{0,3}") ? change : null));
        TextField email = new TextField();
        Label hint = new Label("All fields are needed.");
        hint.getStyleClass().add("hint");
        BooleanBinding nameBad = name.textProperty().isEmpty();
        BooleanBinding ageBad = Bindings.createBooleanBinding(() -> age.getText().isEmpty() || Integer.parseInt(age.getText()) > 120, age.textProperty());
        BooleanBinding emailBad = Bindings.createBooleanBinding(() -> !email.getText().matches("[^@ ]+@[^@ ]+\\.[a-z]+"), email.textProperty());
        name.textProperty().addListener(observable -> name.pseudoClassStateChanged(INVALID, nameBad.get()));
        age.textProperty().addListener(observable -> age.pseudoClassStateChanged(INVALID, ageBad.get()));
        email.textProperty().addListener(observable -> email.pseudoClassStateChanged(INVALID, emailBad.get()));
        Button send = new Button("Send");
        send.disableProperty().bind(nameBad.or(ageBad).or(emailBad));
        send.setOnAction(event -> {
            hint.setText("Sent: " + name.getText() + ", " + age.getText() + ", " + email.getText());
            hint.pseudoClassStateChanged(PROBLEM, false);
        });
        age.focusedProperty().addListener((observable, was, is) -> {
            if (!is && ageBad.get()) {
                hint.setText("The age is a number up to 120.");
                hint.pseudoClassStateChanged(PROBLEM, true);
            }
        });

        GridPane grid = new GridPane();
        grid.setHgap(8);
        grid.setVgap(8);
        ColumnConstraints labels = new ColumnConstraints();
        labels.setPercentWidth(25);
        ColumnConstraints fields = new ColumnConstraints();
        fields.setHgrow(Priority.ALWAYS);
        grid.getColumnConstraints().addAll(labels, fields);
        grid.addRow(0, new Label("Name"), name);
        grid.addRow(1, new Label("Age"), age);
        grid.addRow(2, new Label("E-mail"), email);
        grid.add(send, 1, 3);
        grid.add(hint, 0, 4, 2, 1);
        Label heading = new Label("Registration");
        heading.getStyleClass().add("heading");
        VBox card = new VBox(heading, grid);
        card.getStyleClass().add("card");
        card.setMaxWidth(380);
        StackPane pane = new StackPane(card);
        pane.setPadding(new Insets(20));
        StackPane.setAlignment(card, Pos.TOP_CENTER);
        return pane;
    }

    /** A square that moves, turns and fades when a button says so. */
    private Node motion() {
        Rectangle square = new Rectangle(60, 60, Color.CORNFLOWERBLUE);
        square.setArcWidth(12);
        square.setArcHeight(12);
        TranslateTransition move = new TranslateTransition(Duration.seconds(1), square);
        move.setByX(300);
        move.setInterpolator(Interpolator.EASE_BOTH);
        RotateTransition turn = new RotateTransition(Duration.seconds(1), square);
        turn.setByAngle(180);
        FadeTransition fade = new FadeTransition(Duration.millis(500), square);
        fade.setFromValue(1);
        fade.setToValue(0.3);
        fade.setAutoReverse(true);
        fade.setCycleCount(2);
        ParallelTransition all = new ParallelTransition(move, turn, fade);
        Label state = new Label("Ready");
        all.setOnFinished(event -> state.setText("Finished at x = " + Math.round(square.getTranslateX())));
        Button go = new Button("Go");
        go.getStyleClass().add("ball-button");
        go.setOnAction(event -> {
            state.setText("Running");
            all.playFromStart();
        });
        Button back = new Button("Back");
        back.setOnAction(event -> {
            all.stop();
            square.setTranslateX(0);
            square.setRotate(0);
            square.setOpacity(1);
            state.setText("Ready");
        });
        go.disableProperty().bind(all.statusProperty().isEqualTo(javafx.animation.Animation.Status.RUNNING));
        Pane track = new Pane(square);
        track.setPrefHeight(120);
        square.setLayoutX(20);
        square.setLayoutY(30);
        VBox box = new VBox(10, new HBox(8, go, back, state), track);
        box.setPadding(new Insets(20));
        return box;
    }

    /** Balls that bounce on a canvas, drawn in every frame. */
    private Node canvas() {
        Canvas canvas = new Canvas(680, 380);
        List<double[]> balls = new ArrayList<>();
        for (int i = 0; i < 12; ++i)
            balls.add(new double[] {40 + random.nextInt(600), 40 + random.nextInt(300), random.nextInt(240) - 120, random.nextInt(240) - 120, 8 + random.nextInt(14), random.nextInt(360)});
        AnimationTimer timer = new AnimationTimer() {
            private long last;

            @Override
            public void handle(long now) {
                double seconds = last == 0 ? 0 : (now - last) / 1e9;
                last = now;
                GraphicsContext g = canvas.getGraphicsContext2D();
                g.setFill(Color.web("#1d2330"));
                g.fillRect(0, 0, canvas.getWidth(), canvas.getHeight());
                for (double[] ball : balls) {
                    ball[0] += ball[2] * seconds;
                    ball[1] += ball[3] * seconds;
                    if (ball[0] < ball[4] || ball[0] > canvas.getWidth() - ball[4])
                        ball[2] = -ball[2];
                    if (ball[1] < ball[4] || ball[1] > canvas.getHeight() - ball[4])
                        ball[3] = -ball[3];
                    g.setFill(Color.hsb(ball[5], 0.6, 1));
                    g.fillOval(ball[0] - ball[4], ball[1] - ball[4], 2 * ball[4], 2 * ball[4]);
                }
                g.setFill(Color.WHITE);
                g.fillText(balls.size() + " balls", 10, 20);
            }
        };
        timer.start();
        StackPane pane = new StackPane(canvas);
        pane.setPadding(new Insets(10));
        return pane;
    }

    public static void main(String[] args) {
        launch(args);
    }
}
