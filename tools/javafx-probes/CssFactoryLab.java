import javafx.application.Application;
import javafx.application.Platform;
import javafx.css.*;
import javafx.css.converter.*;
import javafx.geometry.Insets;
import javafx.geometry.Pos;
import javafx.scene.Scene;
import javafx.scene.effect.Effect;
import javafx.scene.layout.Region;
import javafx.scene.layout.StackPane;
import javafx.scene.paint.Color;
import javafx.scene.paint.Paint;
import javafx.scene.text.Font;
import javafx.stage.Stage;
import javafx.util.Duration;
import java.util.List;

public class CssFactoryLab extends Application {
    public static class Gauge extends Region {
        static final StyleablePropertyFactory<Gauge> FACTORY = new StyleablePropertyFactory<>(Region.getClassCssMetaData());
        final StyleableProperty<Boolean> flag = FACTORY.createStyleableBooleanProperty(this, "flag", "-g-flag", s -> s.flag);
        final StyleableProperty<Color> color = FACTORY.createStyleableColorProperty(this, "color", "-g-color", s -> s.color);
        final StyleableProperty<Duration> time = FACTORY.createStyleableDurationProperty(this, "time", "-g-time", s -> s.time);
        final StyleableProperty<Effect> effect = FACTORY.createStyleableEffectProperty(this, "glow", "-g-effect", s -> s.effect);
        final StyleableProperty<Pos> pos = FACTORY.createStyleableEnumProperty(this, "pos", "-g-pos", s -> s.pos, Pos.class);
        final StyleableProperty<Font> font = FACTORY.createStyleableFontProperty(this, "labelFont", "-g-font", s -> s.font);
        final StyleableProperty<Insets> insets = FACTORY.createStyleableInsetsProperty(this, "insets", "-g-insets", s -> s.insets);
        final StyleableProperty<Paint> paint = FACTORY.createStyleablePaintProperty(this, "paint", "-g-paint", s -> s.paint);
        final StyleableProperty<Number> size = FACTORY.createStyleableNumberProperty(this, "size", "-g-size", s -> s.size);
        final StyleableProperty<String> text = FACTORY.createStyleableStringProperty(this, "text", "-g-text", s -> s.text);
        final StyleableProperty<String> url = FACTORY.createStyleableUrlProperty(this, "url", "-g-url", s -> s.url);
        final StyleableProperty<Number> width = FACTORY.createStyleableNumberProperty(this, "barWidth", "-g-width", s -> s.width, 7.5, true);

        static final CssMetaData<Gauge, Number> GAP = new CssMetaData<>("-g-gap", SizeConverter.getInstance(), 3.0) {
            @Override public boolean isSettable(Gauge g) { return g.gapSettable; }
            @Override public StyleableProperty<Number> getStyleableProperty(Gauge g) { return g.gap; }
        };
        boolean gapSettable = true;
        int invalidations = 0;
        final SimpleStyleableDoubleProperty gap = new SimpleStyleableDoubleProperty(GAP, this, "gap", 3.0) {
            @Override protected void invalidated() { ++invalidations; get(); }
        };
        @Override public List<CssMetaData<? extends Styleable, ?>> getCssMetaData() {
            var all = new java.util.ArrayList<>(FACTORY.getCssMetaData());
            all.add(GAP);
            return all;
        }
    }

    static String show(Object o) {
        if (o instanceof Color c) return String.format("#%02x%02x%02x/%.2f", Math.round(c.getRed() * 255), Math.round(c.getGreen() * 255), Math.round(c.getBlue() * 255), c.getOpacity());
        if (o instanceof Font f) return f.getFamily() + " " + f.getStyle() + " " + f.getSize();
        if (o instanceof Insets i) return i.getTop() + "," + i.getRight() + "," + i.getBottom() + "," + i.getLeft();
        if (o instanceof Effect e) return e.getClass().getSimpleName();
        if (o instanceof javafx.scene.paint.LinearGradient l) return "LinearGradient " + l.getStops().size() + " stops";
        return String.valueOf(o);
    }
    static void state(String title, Gauge g) {
        System.out.println(title + ":");
        String[] names = {"flag", "color", "time", "effect", "pos", "font", "insets", "paint", "size", "text", "url", "width", "gap"};
        StyleableProperty<?>[] all = {g.flag, g.color, g.time, g.effect, g.pos, g.font, g.insets, g.paint, g.size, g.text, g.url, g.width, g.gap};
        for (int i = 0; i < all.length; ++i)
            System.out.println("  " + names[i] + " = " + show(all[i].getValue()) + " origin " + all[i].getStyleOrigin());
    }

    @Override public void start(Stage stage) {
        Gauge first = new Gauge();
        System.out.println("defaults of the factory:");
        for (CssMetaData<? extends Styleable, ?> m : Gauge.FACTORY.getCssMetaData())
            if (m.getProperty().startsWith("-g-"))
                System.out.println("  " + m.getProperty() + " initial " + show(((CssMetaData<Gauge, Object>) m).getInitialValue(null)) + " inherits " + m.isInherits() + " converter " + m.getConverter().getClass().getSimpleName());
        System.out.println("  count without the region's: " + Gauge.FACTORY.getCssMetaData().stream().filter(m -> m.getProperty().startsWith("-g-")).count()
            + ", with: " + (Gauge.FACTORY.getCssMetaData().size() > 12));
        try { Gauge.FACTORY.createColorCssMetaData("-g-flag", s -> null); System.out.println("  same name, other type: no exception"); } catch (Exception e) { System.out.println("  same name, other type: " + e.getClass().getSimpleName()); }
        try { var again = Gauge.FACTORY.createBooleanCssMetaData("-g-flag", s -> s.flag, true); System.out.println("  same name, same type: the same object " + ((Object) again == first.flag.getCssMetaData()) + " initial " + again.getInitialValue(null)); } catch (Exception e) { System.out.println("  same name, same type: " + e.getClass().getSimpleName()); }
        try { Gauge.FACTORY.createStyleableBooleanProperty(null, "x", "-g-never-made"); System.out.println("  property without meta data: no exception"); } catch (Exception e) { System.out.println("  property without meta data: " + e.getClass().getSimpleName()); }
        try { Gauge.FACTORY.createBooleanCssMetaData("", s -> s.flag); System.out.println("  empty name: no exception"); } catch (Exception e) { System.out.println("  empty name: " + e.getClass().getSimpleName()); }

        Gauge g = new Gauge();
        Gauge child = new Gauge();
        StackPane inner = new StackPane(child);
        inner.setId("inner");
        StackPane root = new StackPane(g, inner);
        Scene scene = new Scene(root, 200, 100);
        stage.setScene(scene);
        stage.show();
        System.out.println("meta of gap: " + (g.gap.getCssMetaData() == Gauge.GAP) + " bean " + (g.gap.getBean() == g) + " name " + g.gap.getName()
            + "; meta of flag: " + g.flag.getCssMetaData().getProperty() + " settable " + ((CssMetaData<Gauge, Boolean>) g.flag.getCssMetaData()).isSettable(g));
        state("without a style sheet", g);
        g.getStyleClass().add("gauge");
        child.getStyleClass().add("gauge");
        String css = ".gauge { -g-flag: true; -g-color: #336699; -g-time: 250ms; -g-effect: dropshadow(gaussian, red, 4, 0, 1, 1); -g-pos: bottom-right;"
            + " -g-font: bold 20px 'DejaVu Sans'; -g-insets: 1 2 3 4; -g-paint: linear-gradient(to right, red, blue); -g-size: 2em; -g-text: 'hello';"
            + " -g-gap: 11; }\n.gauge { -g-url: url('picture.png'); }\n#inner { -g-width: 40; }";
        try { java.nio.file.Files.writeString(java.nio.file.Path.of("cssfactory.css"), css); } catch (Exception e) { throw new RuntimeException(e); }
        root.getStylesheets().add(java.nio.file.Path.of("cssfactory.css").toUri().toString());
        root.applyCss();
        state("with a style sheet", g);
        System.out.println("  the child's width (inherits) = " + child.width.getValue() + " origin " + child.width.getStyleOrigin() + "; the other's = " + g.width.getValue());
        System.out.println("  invalidations of gap: " + g.invalidations);

        ((StyleableProperty<Number>) g.size).setValue(5);
        g.gap.set(20);
        g.setStyle("-g-text: 'inline';");
        root.applyCss();
        System.out.println("after set(): size " + g.size.getValue() + " origin " + g.size.getStyleOrigin() + ", gap " + g.gap.get() + " origin " + g.gap.getStyleOrigin() + ", text " + g.text.getValue() + " origin " + g.text.getStyleOrigin());

        g.gap.applyStyle(StyleOrigin.AUTHOR, 30);
        System.out.println("applyStyle(AUTHOR, 30): gap " + g.gap.get() + " origin " + g.gap.getStyleOrigin());
        g.gap.applyStyle(null, 31);
        System.out.println("applyStyle(null, 31): gap " + g.gap.get() + " origin " + g.gap.getStyleOrigin());

        g.gapSettable = false;
        g.gap.applyStyle(null, 3);
        root.getStylesheets().clear();
        root.applyCss();
        state("without the style sheet again, gap not settable", g);
        g.gapSettable = true;
        root.getStylesheets().add("data:text/css," + ".gauge { -g-gap: 12; -g-size: 9; }".replace(" ", "%20"));
        root.applyCss();
        System.out.println("settable again: gap " + g.gap.get() + " origin " + g.gap.getStyleOrigin() + ", size " + g.size.getValue() + " origin " + g.size.getStyleOrigin());

        javafx.beans.property.SimpleDoubleProperty source = new javafx.beans.property.SimpleDoubleProperty(77);
        g.gap.bind(source);
        root.applyCss();
        System.out.println("bound: gap " + g.gap.get() + " origin " + g.gap.getStyleOrigin() + " settable " + Gauge.GAP.isSettable(g));
        g.gap.unbind();
        root.getStylesheets().clear();
        root.getStylesheets().add("data:text/css," + ".gauge { -g-gap: 13; }".replace(" ", "%20"));
        root.applyCss();
        System.out.println("unbound: gap " + g.gap.get() + " origin " + g.gap.getStyleOrigin());

        System.out.println("converters: size " + SizeConverter.getInstance().getClass().getSimpleName() + " same " + (StyleConverter.getSizeConverter() == (Object) SizeConverter.getInstance())
            + ", boolean same " + (StyleConverter.getBooleanConverter() == (Object) BooleanConverter.getInstance())
            + ", color same " + (StyleConverter.getColorConverter() == (Object) ColorConverter.getInstance())
            + ", paint same " + (StyleConverter.getPaintConverter() == (Object) PaintConverter.getInstance())
            + ", insets same " + (StyleConverter.getInsetsConverter() == (Object) InsetsConverter.getInstance())
            + ", string same " + (StyleConverter.getStringConverter() == (Object) StringConverter.getInstance())
            + ", url same " + (StyleConverter.getUrlConverter() == (Object) URLConverter.getInstance())
            + ", duration same " + (StyleConverter.getDurationConverter() == (Object) DurationConverter.getInstance())
            + ", font same " + (StyleConverter.getFontConverter() == (Object) FontConverter.getInstance())
            + ", effect same " + (StyleConverter.getEffectConverter() == (Object) EffectConverter.getInstance()));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
