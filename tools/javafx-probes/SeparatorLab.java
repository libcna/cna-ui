import javafx.application.*;
import javafx.geometry.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.image.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.stage.*;
import java.util.*;

/** Where the line of a Separator lies and which pixels it colours, across and along, with every alignment. */
public class SeparatorLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String pixel(Color c) { return String.format("%02x%02x%02x", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255)); }
    public void start(Stage stage) {
        VBox root = new VBox(10); root.setFillWidth(false);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px; -fx-background-color: white; -fx-padding: 10;");
        List<Separator> all = new ArrayList<>();
        List<String> names = new ArrayList<>();
        for (Orientation o : Orientation.values())
            for (int size : new int[] {-1, 12}) {
                Separator s = new Separator(o);
                if (size > 0) { if (o == Orientation.HORIZONTAL) s.setPrefHeight(size); else s.setPrefWidth(size); }
                if (o == Orientation.HORIZONTAL) s.setPrefWidth(20); else s.setPrefHeight(20);
                all.add(s); names.add(o + (size > 0 ? " " + size + " across" : ""));
            }
        Separator top = new Separator(); top.setPrefSize(20, 12); top.setValignment(VPos.TOP); all.add(top); names.add("HORIZONTAL 12 across, TOP");
        Separator bottom = new Separator(); bottom.setPrefSize(20, 12); bottom.setValignment(VPos.BOTTOM); all.add(bottom); names.add("HORIZONTAL 12 across, BOTTOM");
        Separator left = new Separator(Orientation.VERTICAL); left.setPrefSize(12, 20); left.setHalignment(HPos.LEFT); all.add(left); names.add("VERTICAL 12 across, LEFT");
        root.getChildren().addAll(all);
        stage.setScene(new Scene(root, 300, 400)); stage.show();
        root.applyCss(); root.layout();
        for (int i = 0; i < all.size(); ++i) {
            Separator s = all.get(i);
            Region line = (Region) s.lookup(".line");
            System.out.println(names.get(i) + ": padding " + s.getPadding() + ", size " + n(s.getWidth()) + " x " + n(s.getHeight())
                + ", line at " + n(line.getLayoutX()) + ", " + n(line.getLayoutY()) + " size " + n(line.getWidth()) + " x " + n(line.getHeight()) + " pref " + n(line.prefWidth(-1)) + " x " + n(line.prefHeight(-1)) + " insets " + line.getInsets() + " padding " + line.getPadding());
            WritableImage image = s.snapshot(null, null);
            PixelReader r = image.getPixelReader();
            boolean horizontal = s.getOrientation() == Orientation.HORIZONTAL;
            int across = (int) (horizontal ? image.getHeight() : image.getWidth());
            int along = (int) (horizontal ? image.getWidth() : image.getHeight());
            StringBuilder b = new StringBuilder("  across the middle:");
            for (int a = 0; a < across; ++a)
                b.append(' ').append(pixel(horizontal ? r.getColor(along / 2, a) : r.getColor(a, along / 2)));
            System.out.println(b);
            StringBuilder e = new StringBuilder("  along the darkest:");
            int darkest = 0; double least = 9;
            for (int a = 0; a < across; ++a) { Color c = horizontal ? r.getColor(along / 2, a) : r.getColor(a, along / 2); if (c.getBrightness() < least) { least = c.getBrightness(); darkest = a; } }
            for (int a = 0; a < along; ++a)
                e.append(' ').append(pixel(horizontal ? r.getColor(a, darkest) : r.getColor(darkest, a)));
            System.out.println(e);
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
