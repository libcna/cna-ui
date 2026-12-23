import javafx.animation.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.*;
import javafx.scene.Scene;
import javafx.scene.layout.Pane;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import javafx.util.Duration;

public class AnimLab extends Application {
    static StringBuilder log = new StringBuilder();
    static void say(String text) { log.append(text).append("; "); }
    static void flush(String name) { System.out.println(name + ": " + log.toString().trim()); log.setLength(0); }
    static String f(double v) { return String.valueOf(Math.round(v * 100) / 100.0).replaceAll("\\.0$", ""); }
    java.util.List<Runnable> steps = new java.util.ArrayList<>();
    int at = 0;
    void next() { if (at < steps.size()) steps.get(at++).run(); else Platform.exit(); }

    @Override
    public void start(Stage stage) {
        Rectangle rect = new Rectangle(10, 10);
        stage.setScene(new Scene(new Pane(rect), 200, 100));
        stage.show();
        steps.add(() -> {
            DoubleProperty p = new SimpleDoubleProperty(0);
            Timeline t = new Timeline(new KeyFrame(Duration.ZERO, e -> say("frame0 p=" + f(p.get())), new KeyValue(p, 0)),
                new KeyFrame(Duration.millis(60), e -> say("frame60 p=" + f(p.get())), new KeyValue(p, 10)),
                new KeyFrame(Duration.millis(120), e -> say("frame120 p=" + f(p.get())), new KeyValue(p, 4)));
            t.statusProperty().addListener((o, a, b) -> say("status " + b));
            t.setOnFinished(e -> { say("finished p=" + f(p.get()) + " time=" + f(t.getCurrentTime().toMillis())); flush("timeline"); next(); });
            say("before play status " + t.getStatus() + " total " + f(t.getTotalDuration().toMillis()) + " cycle " + f(t.getCycleDuration().toMillis()));
            t.play();
            say("after play status " + t.getStatus());
        });
        steps.add(() -> {
            DoubleProperty p = new SimpleDoubleProperty(0);
            Timeline t = new Timeline(new KeyFrame(Duration.millis(50), e -> say("frame50 p=" + f(p.get())), new KeyValue(p, 10)));
            t.setCycleCount(3);
            t.setAutoReverse(true);
            t.setOnFinished(e -> { say("finished p=" + f(p.get()) + " time=" + f(t.getCurrentTime().toMillis()) + " total " + f(t.getTotalDuration().toMillis())); flush("three cycles with auto reverse"); next(); });
            t.play();
        });
        steps.add(() -> {
            DoubleProperty p = new SimpleDoubleProperty(0);
            Timeline t = new Timeline(new KeyFrame(Duration.millis(100), new KeyValue(p, 10)));
            t.statusProperty().addListener((o, a, b) -> say("status " + b));
            t.play();
            t.jumpTo(Duration.millis(50)); say("jumpTo 50 p=" + f(p.get()) + " time=" + f(t.getCurrentTime().toMillis()));
            t.pause(); say("paused p=" + f(p.get()));
            t.jumpTo("end"); say("jumpTo end p=" + f(p.get()) + " time=" + f(t.getCurrentTime().toMillis()) + " status " + t.getStatus());
            t.stop(); say("stopped p=" + f(p.get()) + " time=" + f(t.getCurrentTime().toMillis()));
            t.playFromStart(); t.stop(); say("playFromStart then stop p=" + f(p.get()));
            t.setRate(-1); t.play(); say("rate -1 play: time=" + f(t.getCurrentTime().toMillis()) + " status " + t.getStatus());
            t.setOnFinished(e -> { say("finished backwards p=" + f(p.get()) + " time=" + f(t.getCurrentTime().toMillis())); flush("jumps"); next(); });
            t.jumpTo(Duration.millis(40));
        });
        steps.add(() -> {
            PauseTransition a = new PauseTransition(Duration.millis(40)), b = new PauseTransition(Duration.millis(40));
            TranslateTransition move = new TranslateTransition(Duration.millis(60), rect);
            move.setToX(30);
            a.setOnFinished(e -> say("a finished"));
            b.setOnFinished(e -> say("b finished x=" + f(rect.getTranslateX())));
            move.setOnFinished(e -> say("move finished x=" + f(rect.getTranslateX())));
            SequentialTransition seq = new SequentialTransition(a, move, b);
            seq.setOnFinished(e -> { say("sequence finished total " + f(seq.getTotalDuration().toMillis()) + " child status " + a.getStatus()); flush("sequential"); next(); });
            say("child parent set " + (a.getStatus()));
            seq.play();
            try { a.play(); say("child played alone"); } catch (RuntimeException ex) { say(ex.getClass().getSimpleName() + ": " + ex.getMessage()); }
        });
        steps.add(() -> {
            rect.setTranslateX(0);
            FadeTransition fade = new FadeTransition(Duration.millis(40), rect);
            fade.setFromValue(1); fade.setToValue(0.2);
            ScaleTransition scale = new ScaleTransition(Duration.millis(80), rect);
            scale.setByX(1);
            RotateTransition rotate = new RotateTransition(Duration.millis(60), rect);
            rotate.setByAngle(90);
            fade.setOnFinished(e -> say("fade finished opacity=" + f(rect.getOpacity())));
            scale.setOnFinished(e -> say("scale finished x=" + f(rect.getScaleX())));
            rotate.setOnFinished(e -> say("rotate finished angle=" + f(rect.getRotate())));
            ParallelTransition par = new ParallelTransition(fade, scale, rotate);
            par.setCycleCount(2);
            par.setAutoReverse(true);
            par.setOnFinished(e -> { say("parallel finished opacity=" + f(rect.getOpacity()) + " scale=" + f(rect.getScaleX()) + " angle=" + f(rect.getRotate()) + " total " + f(par.getTotalDuration().toMillis())); flush("parallel, two cycles, auto reverse"); next(); });
            par.play();
        });
        steps.add(() -> {
            DoubleProperty p = new SimpleDoubleProperty(0);
            Timeline t = new Timeline(new KeyFrame(Duration.millis(30), "half", e -> say("half"), new KeyValue(p, 5)), new KeyFrame(Duration.millis(60), new KeyValue(p, 10, Interpolator.DISCRETE)));
            t.getCuePoints().put("mine", Duration.millis(45));
            t.setCycleCount(Animation.INDEFINITE);
            say("indefinite total " + t.getTotalDuration() + " cycle " + f(t.getCycleDuration().toMillis()));
            t.playFrom("half"); say("playFrom half time=" + f(t.getCurrentTime().toMillis()) + " p=" + f(p.get()));
            t.pause();
            t.jumpTo("mine"); say("jumpTo mine time=" + f(t.getCurrentTime().toMillis()) + " p=" + f(p.get()));
            t.jumpTo("end"); say("jumpTo end time=" + f(t.getCurrentTime().toMillis()) + " p=" + f(p.get()));
            t.jumpTo("start"); say("jumpTo start time=" + f(t.getCurrentTime().toMillis()) + " p=" + f(p.get()));
            t.stop();
            try { t.setCycleCount(0); } catch (RuntimeException ex) { say(ex.getClass().getSimpleName()); }
            t.setDelay(Duration.millis(20));
            say("with delay total " + t.getTotalDuration());
            flush("cue points"); next();
        });
        Platform.runLater(this::next);
    }
    public static void main(String[] args) { launch(args); }
}
