import javafx.animation.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.DoubleProperty;
import javafx.beans.property.SimpleDoubleProperty;
import javafx.scene.Scene;
import javafx.scene.layout.Pane;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import javafx.util.Duration;
import java.util.Locale;

/** What animations tell of themselves without time passing: durations, states, places, interpolators. */
public class AnimStateLab extends Application {
    static StringBuilder log = new StringBuilder();
    static void step(String name, Runnable action, java.util.function.Supplier<String> state) {
        log.setLength(0);
        try { action.run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
        System.out.println(name + ": " + state.get() + (log.length() == 0 ? "" : " | " + log.toString().trim()));
    }
    static String n(double v) { return String.format(Locale.ROOT, "%.4f", v); }
    @Override public void start(Stage stage) {
        Rectangle node = new Rectangle(10, 10);
        stage.setScene(new Scene(new Pane(node), 100, 100));
        stage.show();
        DoubleProperty x = new SimpleDoubleProperty(0);
        Timeline tl = new Timeline(new KeyFrame(Duration.ZERO, "begin", new KeyValue(x, 0)), new KeyFrame(Duration.seconds(1), "half", new KeyValue(x, 50)), new KeyFrame(Duration.seconds(2), new KeyValue(x, 100)));
        tl.statusProperty().addListener((o, a, b) -> log.append("status ").append(a).append("->").append(b).append(' '));
        tl.setOnFinished(e -> log.append("finished "));
        java.util.function.Supplier<String> ts = () -> "status " + tl.getStatus() + " time " + tl.getCurrentTime() + " rate " + tl.getRate() + " current rate " + tl.getCurrentRate() + " x " + x.get();
        System.out.println("# timeline");
        step("initial", () -> log.append("cycle ").append(tl.getCycleDuration()).append(" total ").append(tl.getTotalDuration()).append(" count ").append(tl.getCycleCount()).append(" delay ").append(tl.getDelay()).append(" auto ").append(tl.isAutoReverse()).append(" frames ").append(tl.getKeyFrames().size()).append(" cues ").append(new java.util.TreeMap<>(tl.getCuePoints())).append(" target rate ").append(tl.getTargetFramerate()), ts);
        step("jumpTo(500ms) stopped", () -> tl.jumpTo(Duration.millis(500)), ts);
        step("play", () -> tl.play(), ts);
        step("play again", () -> tl.play(), ts);
        step("pause", () -> tl.pause(), ts);
        step("jumpTo(1s) paused", () -> tl.jumpTo(Duration.seconds(1)), ts);
        step("jumpTo(half)", () -> tl.jumpTo("half"), ts);
        step("jumpTo(end)", () -> tl.jumpTo("end"), ts);
        step("jumpTo(start)", () -> tl.jumpTo("start"), ts);
        step("jumpTo(no such cue)", () -> tl.jumpTo("nothing"), ts);
        step("jumpTo(9s)", () -> tl.jumpTo(Duration.seconds(9)), ts);
        step("jumpTo(-1s)", () -> tl.jumpTo(Duration.seconds(-1)), ts);
        step("stop", () -> tl.stop(), ts);
        step("stop again", () -> tl.stop(), ts);
        step("playFrom(1.5s)", () -> tl.playFrom(Duration.millis(1500)), ts);
        step("setRate(-2) running", () -> tl.setRate(-2), ts);
        step("pause", () -> tl.pause(), ts);
        step("setRate(3) paused", () -> tl.setRate(3), ts);
        step("playFromStart", () -> tl.playFromStart(), ts);
        step("setCycleCount(3) running", () -> tl.setCycleCount(3), ts);
        step("stop", () -> tl.stop(), ts);
        step("setCycleCount(3)", () -> { tl.setCycleCount(3); log.append("total ").append(tl.getTotalDuration()); }, ts);
        step("auto reverse, delay", () -> { tl.setAutoReverse(true); tl.setDelay(Duration.millis(300)); log.append("cycle ").append(tl.getCycleDuration()).append(" total ").append(tl.getTotalDuration()); }, ts);
        step("jumpTo(3s) of 6", () -> tl.jumpTo(Duration.seconds(3)), ts);
        step("jumpTo(end) of 6", () -> tl.jumpTo("end"), ts);
        step("indefinite", () -> { tl.setCycleCount(Animation.INDEFINITE); log.append("total ").append(tl.getTotalDuration()).append(' ').append(Animation.INDEFINITE); }, ts);
        step("jumpTo(end) indefinite", () -> tl.jumpTo("end"), ts);
        step("setCycleCount(0)", () -> tl.setCycleCount(0), ts);
        step("setCycleCount(-5)", () -> tl.setCycleCount(-5), ts);
        step("setRate(0)", () -> { tl.setRate(0); tl.play(); }, ts);
        step("stop, add a key frame", () -> { tl.stop(); tl.setRate(1); tl.setCycleCount(1); tl.setDelay(Duration.ZERO); tl.getKeyFrames().add(new KeyFrame(Duration.seconds(5), "far")); log.append("cycle ").append(tl.getCycleDuration()).append(" cues ").append(new java.util.TreeMap<>(tl.getCuePoints())); }, ts);
        step("key frame while running", () -> { tl.play(); tl.getKeyFrames().remove(3); log.append("cycle ").append(tl.getCycleDuration()); tl.stop(); log.append(" then ").append(tl.getCycleDuration()); }, ts);
        step("empty timeline", () -> { Timeline e = new Timeline(); log.append(e.getCycleDuration()).append(' ').append(e.getTotalDuration()).append(' '); e.play(); log.append(e.getStatus()); }, ts);
        step("key frame details", () -> { KeyFrame k = tl.getKeyFrames().get(1); log.append(k.getTime()).append(' ').append(k.getName()).append(' ').append(k.getValues().size()).append(' ').append(k.getOnFinished()).append(' ').append(k.getValues().iterator().next().getEndValue()).append(' ').append(k.getValues().iterator().next().getInterpolator() == Interpolator.LINEAR).append(' ').append(new KeyFrame(Duration.ONE).getName()); try { new KeyFrame(Duration.seconds(-1)); log.append(" negative ok"); } catch (Exception e) { log.append(" ").append(e.getClass().getSimpleName()); } try { new KeyFrame(Duration.INDEFINITE); log.append(" indefinite ok"); } catch (Exception e) { log.append(" ").append(e.getClass().getSimpleName()); } try { new KeyFrame(null); log.append(" null ok"); } catch (Exception e) { log.append(" ").append(e.getClass().getSimpleName()); } }, ts);

        System.out.println("# transitions");
        FadeTransition fade = new FadeTransition();
        TranslateTransition move = new TranslateTransition(Duration.seconds(2), node);
        PauseTransition pause = new PauseTransition(Duration.millis(500));
        SequentialTransition seq = new SequentialTransition(move, pause);
        ParallelTransition par = new ParallelTransition(new ScaleTransition(Duration.seconds(1), node), new RotateTransition(Duration.seconds(3), node));
        step("defaults", () -> log.append("fade ").append(fade.getDuration()).append(' ').append(fade.getCycleDuration()).append(' ').append(fade.getNode()).append(' ').append(fade.getFromValue()).append(' ').append(fade.getToValue()).append(' ').append(fade.getByValue()).append(' ').append(fade.getInterpolator() == Interpolator.EASE_BOTH)
            .append(" | move ").append(move.getFromX()).append(' ').append(move.getToX()).append(' ').append(move.getByX()).append(' ').append(move.getCycleDuration())
            .append(" | seq ").append(seq.getCycleDuration()).append(' ').append(seq.getTotalDuration()).append(' ').append(seq.getChildren().size()).append(' ').append(seq.getNode()).append(' ').append(seq.getInterpolator() == Interpolator.LINEAR)
            .append(" | par ").append(par.getCycleDuration()).append(' ').append(par.getChildren().size())
            .append(" | pause ").append(pause.getDuration()).append(' ').append(new PauseTransition().getDuration())
            .append(" | scale ").append(new ScaleTransition().getDuration()).append(" rotate ").append(new RotateTransition().getDuration()).append(" fill ").append(new FillTransition().getDuration()).append(" stroke ").append(new StrokeTransition().getDuration()).append(" path ").append(new PathTransition().getDuration()), () -> "");
        step("child with cycles", () -> { move.setCycleCount(2); move.setDelay(Duration.millis(100)); log.append(seq.getCycleDuration()).append(' ').append(seq.getTotalDuration()); }, () -> "");
        step("child indefinite", () -> { pause.setCycleCount(Animation.INDEFINITE); log.append(seq.getCycleDuration()).append(' ').append(seq.getTotalDuration()); pause.setCycleCount(1); }, () -> "");
        step("play a child of a sequence", () -> { seq.play(); move.play(); }, () -> "seq " + seq.getStatus() + " move " + move.getStatus());
        step("stop a child of a sequence", () -> { move.stop(); }, () -> "seq " + seq.getStatus() + " move " + move.getStatus());
        step("change a running sequence", () -> { seq.getChildren().add(new PauseTransition(Duration.seconds(1))); log.append(seq.getCycleDuration()); seq.stop(); log.append(' ').append(seq.getCycleDuration()); }, () -> "seq " + seq.getStatus());
        step("the same child twice", () -> { new ParallelTransition(pause, pause); log.append("made"); }, () -> "");
        step("a child of two parents", () -> { new ParallelTransition(move); log.append("made"); }, () -> "");
        step("fade without a node", () -> { fade.play(); log.append(fade.getStatus()); fade.stop(); }, () -> "");
        step("fade values", () -> { node.setOpacity(0.8); FadeTransition f = new FadeTransition(Duration.seconds(1), node); f.setByValue(-0.5); f.jumpTo(Duration.millis(500)); log.append(n(node.getOpacity())).append(' '); f.playFromStart(); f.jumpTo(Duration.seconds(1)); log.append(n(node.getOpacity())).append(' ').append(f.getStatus()); f.stop(); log.append(' ').append(n(node.getOpacity())); }, () -> "");

        System.out.println("# interpolators");
        StringBuilder s = new StringBuilder();
        Interpolator[] all = {Interpolator.LINEAR, Interpolator.EASE_IN, Interpolator.EASE_OUT, Interpolator.EASE_BOTH, Interpolator.DISCRETE, Interpolator.SPLINE(0.25, 0.1, 0.25, 1), Interpolator.SPLINE(0, 0, 1, 1), Interpolator.SPLINE(0.42, 0, 0.58, 1)};
        String[] names = {"LINEAR", "EASE_IN", "EASE_OUT", "EASE_BOTH", "DISCRETE", "SPLINE(.25,.1,.25,1)", "SPLINE(0,0,1,1)", "SPLINE(.42,0,.58,1)"};
        for (int i = 0; i < all.length; ++i) {
            s.setLength(0);
            for (double t : new double[] {0, 0.1, 0.2, 0.25, 0.4, 0.5, 0.6, 0.75, 0.8, 0.9, 0.99, 1})
                s.append(' ').append(n(all[i].interpolate(0.0, 100.0, t)));
            System.out.println(names[i] + ":" + s);
        }
        System.out.println("other values: " + Interpolator.LINEAR.interpolate(10, 20, 0.55) + " " + Interpolator.LINEAR.interpolate(10L, 20L, 0.55) + " " + Interpolator.LINEAR.interpolate(true, false, 0.5) + " " + Interpolator.LINEAR.interpolate(true, false, 1.0) + " " + Interpolator.LINEAR.interpolate("a", "b", 0.99) + " " + Interpolator.LINEAR.interpolate("a", "b", 1.0) + " " + Interpolator.DISCRETE.interpolate(10, 20, 0.999) + " " + Interpolator.EASE_BOTH.interpolate(0.0, 1.0, -0.5) + " " + Interpolator.EASE_BOTH.interpolate(0.0, 1.0, 1.5) + " " + Interpolator.LINEAR.interpolate(0.0, 10.0, 2.0) + " " + Interpolator.LINEAR.interpolate(javafx.scene.paint.Color.RED, javafx.scene.paint.Color.BLUE, 0.5) + " " + Interpolator.LINEAR.interpolate(3, 4, 0.5) + " " + Interpolator.LINEAR.interpolate(3, 4, 0.49));
        System.out.println("spline errors: " + tryIt(() -> Interpolator.SPLINE(-0.1, 0, 1, 1)) + " " + tryIt(() -> Interpolator.SPLINE(0, 2, 1, 1)) + " " + " " + tryIt(() -> Interpolator.TANGENT(Duration.millis(100), 5).interpolate(0.0, 10.0, 0.5)));
        Platform.exit();
    }
    interface Thrower { Object get() throws Exception; }
    static String tryIt(Thrower s) { try { Object o = s.get(); return o instanceof Interpolator ? "ok" : String.valueOf(o); } catch (Exception e) { return e.getClass().getSimpleName(); } }
    public static void main(String[] a) { launch(a); }
}
