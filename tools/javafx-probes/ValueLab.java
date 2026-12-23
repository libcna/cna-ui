import javafx.geometry.*;
import javafx.scene.input.*;
import javafx.scene.paint.*;
import javafx.scene.transform.*;
import javafx.util.Duration;
import javafx.util.converter.*;
import java.util.Locale;

public class ValueLab {
    static void p(String name, Object value) { System.out.println((name + ": " + value).replace("\u202f", "~").replace("\u00a0", "_")); }
    static String c(Color x) { return String.format(Locale.ROOT, "%.4f %.4f %.4f %.4f", x.getRed(), x.getGreen(), x.getBlue(), x.getOpacity()); }
    interface Thrower { Object get() throws Exception; }
    static String tryIt(Thrower s) { try { return String.valueOf(s.get()); } catch (Exception e) { return e.getClass().getSimpleName(); } }

    public static void main(String[] args) {
        Locale.setDefault(Locale.US);
        System.out.println("# geometry");
        p("Point2D", new Point2D(1, 2.5));
        p("Point2D ops", new Point2D(3, 4).magnitude() + " " + new Point2D(3, 4).normalize() + " " + new Point2D(1, 0).angle(new Point2D(0, 1)) + " " + new Point2D(1, 2).midpoint(new Point2D(3, 6)) + " " + new Point2D(1, 2).dotProduct(3, 4) + " " + new Point2D(0, 0).distance(3, 4));
        p("Point2D angle 3", new Point2D(0, 0).angle(new Point2D(1, 0), new Point2D(1, 1)));
        p("Point2D interpolate", new Point2D(0, 0).interpolate(new Point2D(10, 20), 0.25));
        p("Insets", new Insets(1, 2, 3, 4));
        p("Insets one", new Insets(5));
        p("Insets EMPTY", Insets.EMPTY);
        p("BoundingBox", new BoundingBox(1, 2, 30, 40));
        p("BoundingBox ops", new BoundingBox(1, 2, 30, 40).getMaxX() + " " + new BoundingBox(1, 2, 30, 40).getCenterY() + " " + new BoundingBox(1, 2, 30, 40).contains(31, 42) + " " + new BoundingBox(1, 2, 30, 40).contains(31.1, 42) + " " + new BoundingBox(1, 2, 30, 40).intersects(31, 42, 5, 5) + " " + new BoundingBox(1, 2, 30, 40).intersects(31.5, 42, 5, 5) + " " + new BoundingBox(0, 0, -1, -1).isEmpty() + " " + new BoundingBox(0, 0, 0, 0).isEmpty() + " " + new BoundingBox(0, 0, 0, 0).contains(0, 0));
        p("Rectangle2D", new Rectangle2D(1, 2, 30, 40));
        p("Rectangle2D ops", new Rectangle2D(1, 2, 30, 40).contains(31, 42) + " " + new Rectangle2D(1, 2, 30, 40).intersects(31, 42, 5, 5) + " " + new Rectangle2D(1, 2, 30, 40).contains(new Rectangle2D(1, 2, 30, 40)) + " " + Rectangle2D.EMPTY);
        p("Rectangle2D negative", tryIt(() -> new Rectangle2D(0, 0, -1, 5)));
        p("Dimension2D", new Dimension2D(3, 4.5));
        p("Pos", Pos.BOTTOM_RIGHT + " " + Pos.BOTTOM_RIGHT.getHpos() + " " + Pos.BASELINE_CENTER.getVpos());
        p("Side", Side.TOP.isHorizontal() + " " + Side.LEFT.isVertical());

        System.out.println("# Color");
        p("toString", Color.RED + " " + Color.color(0.2, 0.4, 0.6, 0.5) + " " + Color.TRANSPARENT + " " + Color.web("#abc") + " " + Color.rgb(1, 2, 3));
        for (String s : new String[] {"red", "RED", "#f00", "#ff0000", "#ff000080", "0xff0000", "0xff000080", "ff0000", "rgb(255,0,0)", "rgb(100%,0%,0%)", "rgba(255,0,0,0.5)", "hsl(120,100%,50%)", "hsla(120,100%,50%,0.3)", "transparent", "#12", "nothing", "", " red ", "rgb(300,0,0)", "hsl(480, 50%, 25%)", "lightgoldenrodyellow", "grey", "#FFF8"})
            p("web " + s, tryIt(() -> c(Color.web(s))));
        p("web with opacity", c(Color.web("#336699", 0.25)) + " | " + c(Color.web("rgba(255,0,0,0.5)", 0.5)));
        p("valueOf null", tryIt(() -> Color.valueOf(null)));
        p("hsb", c(Color.hsb(210, 0.5, 0.8)) + " | " + c(Color.hsb(-30, 1, 1)) + " | " + c(Color.hsb(390, 1, 0.5, 0.5)));
        Color base = Color.web("#336699");
        p("components", String.format(Locale.ROOT, "%.4f %.4f %.4f", base.getHue(), base.getSaturation(), base.getBrightness()));
        p("grey components", String.format(Locale.ROOT, "%.4f %.4f %.4f", Color.GRAY.getHue(), Color.GRAY.getSaturation(), Color.GRAY.getBrightness()));
        p("brighter", c(base.brighter()) + " | " + c(Color.BLACK.brighter()) + " | " + c(Color.WHITE.brighter()));
        p("darker", c(base.darker()) + " | " + c(Color.WHITE.darker()));
        p("saturate", c(base.saturate()) + " | " + c(Color.GRAY.saturate()));
        p("desaturate", c(base.desaturate()));
        p("grayscale", c(base.grayscale()));
        p("invert", c(base.invert()));
        p("deriveColor", c(base.deriveColor(30, 0.5, 1.2, 0.5)) + " | " + c(Color.BLACK.deriveColor(0, 1, 2, 1)));
        p("interpolate", c(Color.RED.interpolate(Color.BLUE, 0.25)) + " | " + c(Color.RED.interpolate(Color.BLUE, -1)) + " | " + c(Color.RED.interpolate(Color.BLUE, 2)));
        p("gray", c(Color.gray(0.3)) + " | " + c(Color.grayRgb(128, 0.5)));
        p("isOpaque", Color.RED.isOpaque() + " " + Color.color(1, 0, 0, 0.99).isOpaque());
        p("out of range", tryIt(() -> Color.color(1.5, 0, 0)) + " " + tryIt(() -> Color.rgb(256, 0, 0)) + " " + tryIt(() -> Color.color(0, 0, 0, -0.1)));
        p("equals", Color.RED.equals(Color.web("#ff0000")) + " " + Color.RED.equals(Color.color(1, 0, 0, 0.5)));

        System.out.println("# Paint");
        p("Stop", new Stop(0.5, Color.RED));
        p("LinearGradient", new LinearGradient(0, 0, 1, 0, true, CycleMethod.NO_CYCLE, new Stop(0, Color.RED), new Stop(1, Color.BLUE)));
        p("LinearGradient reflect", new LinearGradient(0, 0, 10, 20, false, CycleMethod.REFLECT, new Stop(0.2, Color.RED), new Stop(0.8, Color.BLUE)));
        p("RadialGradient", new RadialGradient(45, 0.3, 0.5, 0.5, 0.7, true, CycleMethod.REPEAT, new Stop(0, Color.RED), new Stop(1, Color.BLUE)));
        for (String s : new String[] {"linear-gradient(to right, red, blue)", "linear-gradient(to bottom right, red 20%, blue 80%)", "linear-gradient(from 0px 0px to 10px 20px, reflect, red, green 30%, blue)", "radial-gradient(radius 50%, red, blue)", "radial-gradient(focus-angle 45deg, focus-distance 30%, center 50% 50%, radius 70%, repeat, red, blue)", "linear-gradient(red, blue)", "red", "#00ff0080"})
            p("valueOf " + s, tryIt(() -> Paint.valueOf(s)));
        p("gradient stops normalised", new LinearGradient(0, 0, 1, 0, true, CycleMethod.NO_CYCLE, new Stop(0.3, Color.RED), new Stop(0.6, Color.BLUE)).getStops());
        p("gradient no stops", new LinearGradient(0, 0, 1, 0, true, CycleMethod.NO_CYCLE).getStops());
        p("gradient unordered", new LinearGradient(0, 0, 1, 0, true, CycleMethod.NO_CYCLE, new Stop(0.8, Color.RED), new Stop(0.2, Color.BLUE), new Stop(0.2, Color.GREEN)).getStops());

        System.out.println("# Duration");
        p("toString", Duration.millis(1500) + " | " + Duration.seconds(2) + " | " + Duration.ZERO + " | " + Duration.INDEFINITE + " | " + Duration.UNKNOWN + " | " + Duration.minutes(1.5) + " | " + Duration.hours(1));
        for (String s : new String[] {"1.5s", "250ms", "2m", "1h", "10", "s", "1.5 s", "-3s", "1e3ms", "0.5h", "indefinite", ""})
            p("valueOf " + s, tryIt(() -> Duration.valueOf(s)));
        Duration d = Duration.seconds(90);
        p("conversions", d.toMillis() + " " + d.toSeconds() + " " + d.toMinutes() + " " + d.toHours());
        p("arithmetic", d.add(Duration.millis(500)) + " | " + d.subtract(Duration.minutes(2)) + " | " + d.multiply(2) + " | " + d.divide(4) + " | " + d.negate() + " | " + d.divide(Duration.seconds(30)));
        p("compare", d.lessThan(Duration.minutes(2)) + " " + d.greaterThanOrEqualTo(Duration.seconds(90)) + " " + d.compareTo(Duration.ONE) + " " + Duration.INDEFINITE.isIndefinite() + " " + Duration.UNKNOWN.isUnknown() + " " + Duration.INDEFINITE.greaterThan(d) + " " + Duration.UNKNOWN.equals(Duration.UNKNOWN) + " " + Duration.UNKNOWN.lessThan(d) + " " + Duration.UNKNOWN.greaterThan(d));
        p("indefinite arithmetic", Duration.INDEFINITE.add(d) + " | " + Duration.INDEFINITE.subtract(Duration.INDEFINITE) + " | " + Duration.INDEFINITE.multiply(0) + " | " + Duration.UNKNOWN.add(d) + " | " + Duration.INDEFINITE.negate() + " | " + Duration.ZERO.divide(0));

        System.out.println("# KeyCombination");
        for (String s : new String[] {"Ctrl+S", "ctrl+s", "Shortcut+Shift+Z", "Alt+F4", "Ctrl+Alt+Delete", "Shift+Ctrl+A", "Meta+Q", "F5", "Ctrl+'+'", "Ctrl+Plus", "Ctrl+Add", "Shift+Tab", "Ctrl+Page Up", "Ctrl+PAGE_UP", "Ctrl+Digit1", "Ctrl+1", "Ctrl+Space", "Ignore Shift+Ctrl+A", "Ctrl+Ctrl+A", "Ctrl+", "Ctrl+NoSuchKey", "Ctrl+A+B", "", "Ctrl+Enter", "Alt+Left", "Ctrl+Comma", "Ctrl+,", "Ctrl+Numpad 5", "Ctrl+ß"})
            p("valueOf " + s, tryIt(() -> { KeyCombination k = KeyCombination.valueOf(s); return k.getClass().getSimpleName() + " name '" + k.getName() + "' display '" + k.getDisplayText() + "' toString '" + k + "'"; }));
        KeyCodeCombination save = new KeyCodeCombination(KeyCode.S, KeyCombination.CONTROL_DOWN, KeyCombination.SHIFT_ANY);
        p("code combination", save.getName() + " | " + save.getDisplayText() + " | " + save.getShift() + " " + save.getControl() + " " + save.getAlt() + " " + save.getMeta() + " " + save.getShortcut());
        p("match", save.match(new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.S, true, true, false, false)) + " " + save.match(new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.S, false, true, false, false)) + " " + save.match(new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.S, false, true, true, false)) + " " + save.match(new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.S, false, false, false, false)));
        KeyCharacterCombination plus = new KeyCharacterCombination("+", KeyCombination.CONTROL_DOWN);
        p("character combination", plus.getName() + " | " + plus.getDisplayText() + " | " + plus.getCharacter());
        p("equals", KeyCombination.valueOf("Ctrl+S").equals(KeyCombination.keyCombination("Ctrl+S")) + " " + KeyCombination.valueOf("Ctrl+Shift+S").equals(KeyCombination.valueOf("Shift+Ctrl+S")) + " " + new KeyCodeCombination(KeyCode.S, KeyCombination.CONTROL_DOWN).equals(KeyCombination.valueOf("Ctrl+S")));
        p("no key", KeyCombination.NO_MATCH.getName() + "|" + KeyCombination.NO_MATCH.getDisplayText() + "|");
        p("modifier", KeyCombination.CONTROL_DOWN + " | " + KeyCombination.SHIFT_ANY + " | " + KeyCombination.SHORTCUT_DOWN + " | " + KeyCombination.CONTROL_DOWN.getKey() + " " + KeyCombination.CONTROL_DOWN.getValue());
        p("duplicate modifier", tryIt(() -> new KeyCodeCombination(KeyCode.S, KeyCombination.CONTROL_DOWN, KeyCombination.CONTROL_ANY)));
        p("modifier key as main", tryIt(() -> new KeyCodeCombination(KeyCode.SHIFT)) + " " + tryIt(() -> new KeyCodeCombination(KeyCode.UNDEFINED)));
        StringBuilder names = new StringBuilder();
        for (KeyCode k : new KeyCode[] {KeyCode.A, KeyCode.DIGIT1, KeyCode.NUMPAD5, KeyCode.ENTER, KeyCode.ESCAPE, KeyCode.SPACE, KeyCode.PAGE_UP, KeyCode.BACK_SPACE, KeyCode.DELETE, KeyCode.F12, KeyCode.LEFT, KeyCode.KP_LEFT, KeyCode.COMMA, KeyCode.PLUS, KeyCode.ADD, KeyCode.SUBTRACT, KeyCode.MINUS, KeyCode.EQUALS, KeyCode.SLASH, KeyCode.BACK_SLASH, KeyCode.OPEN_BRACKET, KeyCode.QUOTE, KeyCode.BACK_QUOTE, KeyCode.SEMICOLON, KeyCode.PERIOD, KeyCode.CAPS, KeyCode.SHIFT, KeyCode.CONTROL, KeyCode.ALT, KeyCode.META, KeyCode.WINDOWS, KeyCode.CONTEXT_MENU, KeyCode.TAB, KeyCode.HOME, KeyCode.INSERT, KeyCode.PRINTSCREEN, KeyCode.NUM_LOCK, KeyCode.UNDEFINED, KeyCode.MULTIPLY, KeyCode.DECIMAL, KeyCode.ALT_GRAPH, KeyCode.PAUSE})
            names.append(k).append("='").append(k.getName()).append("'/").append(k.getChar().isEmpty() ? "" : String.valueOf((int) k.getChar().charAt(0))).append(k.isLetterKey() ? "L" : "").append(k.isDigitKey() ? "D" : "").append(k.isArrowKey() ? "A" : "").append(k.isNavigationKey() ? "N" : "").append(k.isModifierKey() ? "M" : "").append(k.isFunctionKey() ? "F" : "").append(k.isKeypadKey() ? "K" : "").append(k.isWhitespaceKey() ? "W" : "").append(k.isMediaKey() ? "E" : "").append(' ');
        p("KeyCode", names);
        p("getKeyCode", KeyCode.getKeyCode("Enter") + " " + KeyCode.getKeyCode("Page Up") + " " + KeyCode.getKeyCode("enter") + " " + KeyCode.getKeyCode("A") + " " + KeyCode.getKeyCode("Nothing"));

        System.out.println("# converters");
        p("Integer", new IntegerStringConverter().toString(42) + " | " + new IntegerStringConverter().fromString(" 17 ") + " | " + new IntegerStringConverter().fromString("") + " | " + tryIt(() -> new IntegerStringConverter().fromString("x")) + " | " + tryIt(() -> new IntegerStringConverter().fromString("1.5")) + " | " + new IntegerStringConverter().toString(null) + "|");
        p("Double", new DoubleStringConverter().toString(1.5) + " | " + new DoubleStringConverter().toString(100.0) + " | " + new DoubleStringConverter().toString(1e10) + " | " + new DoubleStringConverter().toString(1.0 / 3) + " | " + new DoubleStringConverter().fromString(" 2.50 ") + " | " + new DoubleStringConverter().fromString("1e3") + " | " + tryIt(() -> new DoubleStringConverter().fromString("1,5")) + " | " + new DoubleStringConverter().toString(1e-5) + " | " + new DoubleStringConverter().toString(Double.NaN) + " | " + new DoubleStringConverter().toString(1234567.125));
        p("Float", new FloatStringConverter().toString(1.5f) + " | " + new FloatStringConverter().toString(0.1f) + " | " + new FloatStringConverter().fromString("2.25"));
        p("Long", new LongStringConverter().toString(123456789012L) + " | " + new LongStringConverter().fromString("-5"));
        p("Short Byte", new ShortStringConverter().toString((short) 7) + " | " + new ByteStringConverter().fromString("12") + " | " + tryIt(() -> new ByteStringConverter().fromString("300")));
        p("Boolean", new BooleanStringConverter().toString(true) + " | " + new BooleanStringConverter().fromString("TRUE") + " | " + new BooleanStringConverter().fromString("yes") + " | " + new BooleanStringConverter().fromString(" true ") + " | " + new BooleanStringConverter().fromString("") + " | " + new BooleanStringConverter().toString(null) + "|");
        p("Character", new CharacterStringConverter().toString('x') + " | " + new CharacterStringConverter().fromString(" ab ") + " | " + new CharacterStringConverter().fromString("") + "|");
        p("Default", new DefaultStringConverter().toString("a b") + " | " + new DefaultStringConverter().fromString(" a ") + "|" + new DefaultStringConverter().toString(null) + "|");
        NumberStringConverter n = new NumberStringConverter(Locale.US);
        p("Number", n.toString(1234567.891) + " | " + n.toString(0.5) + " | " + n.toString(42) + " | " + n.toString(-1234.5678) + " | " + n.fromString("1,234.5") + " | " + n.fromString(" 12 ") + " | " + n.fromString("") + " | " + tryIt(() -> n.fromString("abc")) + " | " + n.toString(1e-4) + " | " + n.toString(123456789012345.0) + " | " + n.toString(null) + "|");
        NumberStringConverter pattern = new NumberStringConverter(Locale.US, "#,##0.00");
        p("Number pattern", pattern.toString(1234.5) + " | " + pattern.toString(0.126) + " | " + pattern.toString(-3) + " | " + pattern.fromString("1,234.50") + " | " + new NumberStringConverter(Locale.US, "0.###").toString(1.23456) + " | " + new NumberStringConverter(Locale.US, "000").toString(7) + " | " + new NumberStringConverter(Locale.US, "#.#").toString(2.0) + " | " + new NumberStringConverter(Locale.US, "0.0%").toString(0.256) + " | " + new NumberStringConverter(Locale.US, "0.00E0").toString(12345));
        p("Number German", new NumberStringConverter(Locale.GERMANY).toString(1234567.891) + " | " + new NumberStringConverter(Locale.GERMANY).fromString("1.234,5"));
        PercentageStringConverter pc = new PercentageStringConverter(Locale.US);
        p("Percentage", pc.toString(0.256) + " | " + pc.toString(1) + " | " + pc.toString(0.005) + " | " + pc.fromString("25%") + " | " + tryIt(() -> pc.fromString("25")) + " | " + pc.toString(12.5));
        CurrencyStringConverter cc = new CurrencyStringConverter(Locale.US);
        p("Currency", cc.toString(1234.5) + " | " + cc.toString(-3) + " | " + cc.toString(0.126) + " | " + cc.fromString("$1,234.50") + " | " + tryIt(() -> cc.fromString("12")));
        p("LocalDate", new LocalDateStringConverter().toString(java.time.LocalDate.of(2024, 3, 9)) + " | " + new LocalDateStringConverter().fromString("3/9/2024") + " | " + tryIt(() -> new LocalDateStringConverter().fromString("2024-03-09")) + " | " + new LocalDateStringConverter().fromString("") + " | " + new LocalDateStringConverter(java.time.format.FormatStyle.MEDIUM).toString(java.time.LocalDate.of(2024, 3, 9)) + " | " + new LocalDateStringConverter(java.time.format.FormatStyle.LONG).toString(java.time.LocalDate.of(2024, 3, 9)) + " | " + new LocalDateStringConverter(java.time.format.FormatStyle.FULL).toString(java.time.LocalDate.of(2024, 3, 9)) + " | " + new LocalDateStringConverter().fromString("12/31/99") + " | " + new LocalDateStringConverter().fromString("1/2/05"));
        p("LocalTime", new LocalTimeStringConverter().toString(java.time.LocalTime.of(14, 5, 9)) + " | " + tryIt(() -> new LocalTimeStringConverter().fromString("2:05:09 PM")) + " | " + tryIt(() -> new LocalTimeStringConverter().fromString("2:05:09\u202fPM")) + " | " + new LocalTimeStringConverter(java.time.format.FormatStyle.SHORT).toString(java.time.LocalTime.of(14, 5, 9)) + " | " + new LocalTimeStringConverter(java.time.format.FormatStyle.SHORT).toString(java.time.LocalTime.of(0, 0)) + " | " + new LocalTimeStringConverter().toString(java.time.LocalTime.of(0, 30, 0)));
        p("LocalDateTime", new LocalDateTimeStringConverter().toString(java.time.LocalDateTime.of(2024, 3, 9, 14, 5, 9)) + " | " + tryIt(() -> new LocalDateTimeStringConverter().fromString("3/9/2024, 2:05:09\u202fPM")) + " | " + new LocalDateTimeStringConverter(java.time.format.FormatStyle.MEDIUM, java.time.format.FormatStyle.SHORT).toString(java.time.LocalDateTime.of(2024, 3, 9, 14, 5, 9)));

        System.out.println("# transforms");
        p("Translate", new Translate(1, 2));
        p("Scale", new Scale(2, 3, 10, 20));
        p("Rotate", new Rotate(30, 5, 6));
        p("Shear", new Shear(0.5, 0.25));
        Affine a = new Affine();
        a.appendRotation(90, 10, 0);
        a.appendTranslation(5, 0);
        p("Affine", a);
        p("Affine elements", String.format(Locale.ROOT, "%.3f %.3f %.3f %.3f %.3f %.3f", a.getMxx(), a.getMxy(), a.getTx(), a.getMyx(), a.getMyy(), a.getTy()));
        p("transform point", new Rotate(90, 10, 0).transform(20, 0) + " | " + new Scale(2, 3, 10, 20).transform(11, 22) + " | " + tryIt(() -> new Scale(2, 4).inverseTransform(10, 20)) + " | " + tryIt(() -> new Scale(0, 1).inverseTransform(1, 1)) + " | " + new Rotate(90).deltaTransform(1, 0) + " | " + new Translate(5, 6).deltaTransform(1, 2));
        p("concatenation", new Translate(10, 0).createConcatenation(new Scale(2, 2)).transform(1, 1) + " | " + new Scale(2, 2).createConcatenation(new Translate(10, 0)).transform(1, 1) + " | " + tryIt(() -> new Rotate(45).createInverse()) + " | " + new Translate(1, 2).isIdentity() + " " + new Translate(0, 0).isIdentity() + " " + new Rotate(30).isType2D() + " " + new Rotate(30).determinant() + " " + new Scale(2, 3).determinant());
        p("bounds", new Rotate(90).transform(new BoundingBox(0, 0, 10, 20)) + " | " + new Scale(2, 2, 5, 5).transform(new BoundingBox(0, 0, 10, 20)));
        p("similarTo", new Translate(1, 2).similarTo(new Translate(1.05, 2), new BoundingBox(0, 0, 10, 10), 0.1) + " " + new Translate(1, 2).similarTo(new Translate(1.5, 2), new BoundingBox(0, 0, 10, 10), 0.1));
    }
}
