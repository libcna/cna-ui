import javafx.application.*;
import javafx.scene.paint.*;
import javafx.stage.*;
import java.util.*;

/** What the constructor of a gradient makes of its stops: order, offsets outside 0..1, equal offsets, missing ends. */
public class StopNormLab extends Application {
    static Stop s(double offset, Color color) { return new Stop(offset, color); }
    public void start(Stage stage) {
        Color R = Color.RED, B = Color.BLUE, L = Color.LIME, Y = Color.YELLOW;
        Object[][] cases = {
            {"0.2 red, 0.1 blue", new Stop[] {s(0.2, R), s(0.1, B)}},
            {"0.5 red, 0.3 blue, 0.8 lime", new Stop[] {s(0.5, R), s(0.3, B), s(0.8, L)}},
            {"1.5 red, 1 blue", new Stop[] {s(1.5, R), s(1, B)}},
            {"-0.5 red, 0.5 blue", new Stop[] {s(-0.5, R), s(0.5, B)}},
            {"0 red, 0 blue, 1 lime", new Stop[] {s(0, R), s(0, B), s(1, L)}},
            {"0.3 red, 0.3 blue, 0.3 lime, 1 yellow", new Stop[] {s(0.3, R), s(0.3, B), s(0.3, L), s(1, Y)}},
            {"1 red, 1 blue, 1 lime", new Stop[] {s(1, R), s(1, B), s(1, L)}},
            {"0.5 red", new Stop[] {s(0.5, R)}},
            {"none", new Stop[] {}},
            {"2 red, 0.5 blue", new Stop[] {s(2, R), s(0.5, B)}},
            {"0.2 red, 2 blue, 0.8 lime", new Stop[] {s(0.2, R), s(2, B), s(0.8, L)}},
            {"0.3 red, 0.3 blue, 0.6 lime", new Stop[] {s(0.3, R), s(0.3, B), s(0.6, L)}},
        };
        for (Object[] c : cases) {
            Stop[] stops = (Stop[]) c[1];
            LinearGradient g = new LinearGradient(0, 0, 0, 1, true, CycleMethod.NO_CYCLE, stops);
            StringBuilder out = new StringBuilder();
            for (Stop stop : g.getStops())
                out.append(" ").append(stop.getColor()).append(" ").append(stop.getOffset());
            RadialGradient r = new RadialGradient(0, 0, 0.5, 0.5, 0.5, true, CycleMethod.NO_CYCLE, stops);
            System.out.println(c[0] + " ->" + out + (r.getStops().equals(g.getStops()) ? "" : " (radial differs)"));
        }
        System.out.println("Stop(1.5).getOffset() = " + new Stop(1.5, R).getOffset() + ", Stop(-0.5) = " + new Stop(-0.5, R).getOffset());
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
