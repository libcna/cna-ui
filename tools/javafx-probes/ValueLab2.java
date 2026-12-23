import javafx.geometry.*;
import javafx.scene.input.*;
import javafx.scene.paint.*;
import javafx.scene.transform.*;
import javafx.util.Duration;
import java.util.Locale;

public class ValueLab2 {
    interface Thrower { Object get() throws Exception; }
    static String tryIt(Thrower s) { try { return String.valueOf(s.get()); } catch (Exception e) { return e.getClass().getSimpleName(); } }
    static void p(String name, Object value) { System.out.println(name + ": " + value); }
    static String d(KeyCombination k) { return "name '" + k.getName() + "' display '" + k.getDisplayText() + "' " + k.getClass().getSimpleName().replace("Combination", "") + " " + k.getShift().name().charAt(0) + k.getControl().name().charAt(0) + k.getAlt().name().charAt(0) + k.getMeta().name().charAt(0) + k.getShortcut().name().charAt(0); }

    public static void main(String[] args) {
        Locale.setDefault(Locale.US);
        System.out.println("# keys");
        for (String s : new String[] {"Ctrl+Alt+Shift+Meta+X", "Meta+Shift+Alt+Ctrl+X", "Shortcut+Alt+Shift+X", "Shortcut+Ctrl+X", "Ctrl+enter", "Ctrl+ENTER", "Ctrl+page up", "Ctrl+Esc", "Ctrl+Escape", "ctrl+SHIFT+a", "CTRL+A", "Control+A", "Ignore Ctrl+Ignore Alt+A", "Ignore Shortcut+A", "Shift+'A'", "Ctrl+'a'", "'x'", "x", "X", "Ctrl + S", " Ctrl+S ", "Ctrl+S ", "Ctrl+Shift", "Shift", "Ctrl+'", "Ctrl+''", "Ctrl+'ab'", "Alt+Shortcut+Ignore Shift+F1", "Ctrl+Undefined", "Ctrl+Windows", "Ctrl+Backspace", "Ctrl+Back Space", "Ctrl+Caps Lock", "Ctrl+Numpad Left", "Ctrl+Minus", "Ctrl+-", "Ctrl+Equals", "Ctrl+=", "Ctrl+Slash", "Ctrl+/", "Ctrl+Period", "Ctrl+.", "Ctrl+A,B", "Ctrl+Ampersand", "Ctrl+0", "Ctrl+Numpad 0"})
            p("valueOf " + s, tryIt(() -> d(KeyCombination.valueOf(s))));
        p("shortcut code", d(new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_DOWN)) + " | " + d(new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_ANY)) + " | " + tryIt(() -> d(new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_DOWN, KeyCombination.CONTROL_DOWN))) + " | " + d(new KeyCodeCombination(KeyCode.S, KeyCombination.ModifierValue.DOWN, KeyCombination.ModifierValue.UP, KeyCombination.ModifierValue.ANY, KeyCombination.ModifierValue.UP, KeyCombination.ModifierValue.UP)));
        KeyCombination sc = new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_DOWN);
        p("shortcut match", sc.match(new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.S, false, true, false, false)) + " " + sc.match(new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.S, false, false, false, true)) + " " + sc.match(new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.S, false, true, false, true)) + " " + sc.match(new KeyEvent(KeyEvent.KEY_RELEASED, "", "", KeyCode.S, false, true, false, false)) + " " + sc.match(new KeyEvent(KeyEvent.KEY_TYPED, "s", "", KeyCode.UNDEFINED, false, true, false, false)));
        KeyCombination both = tryIt(() -> new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_DOWN, KeyCombination.CONTROL_ANY)).contains("Exception") ? null : new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_DOWN, KeyCombination.CONTROL_ANY);
        p("shortcut with ctrl any", both == null ? "Exception" : d(both));
        KeyCharacterCombination ch = new KeyCharacterCombination("s", KeyCombination.CONTROL_DOWN);
        p("character errors", tryIt(() -> new KeyCharacterCombination("", KeyCombination.CONTROL_DOWN).getName()) + " " + tryIt(() -> new KeyCharacterCombination(null).getName()));
        p("equals", new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_DOWN).equals(new KeyCodeCombination(KeyCode.S, KeyCombination.CONTROL_DOWN)) + " " + KeyCombination.valueOf("Ctrl+'s'").equals(new KeyCharacterCombination("s", KeyCombination.CONTROL_DOWN)) + " " + KeyCombination.valueOf("Ctrl+S").equals(KeyCombination.valueOf("Ctrl+'S'")) + " " + new KeyCodeCombination(KeyCode.S, KeyCombination.SHIFT_ANY).equals(new KeyCodeCombination(KeyCode.S)));
        StringBuilder table = new StringBuilder();
        for (KeyCode k : KeyCode.values()) {
            String shown = tryIt(() -> new KeyCodeCombination(k).getDisplayText());
            if (!shown.equals(k.getName())) table.append(k).append("=").append(shown).append(" ");
        }
        p("display text unlike the name", table);
        StringBuilder all = new StringBuilder();
        for (KeyCode k : KeyCode.values()) all.append(k).append("=").append(k.getName()).append(";");
        p("names", all);

        System.out.println("# transforms");
        Transform[] ts = {new Translate(3, 4), new Scale(2, 4), new Scale(2, 4, 10, 20), new Rotate(30), new Rotate(30, 5, 6), new Shear(0.5, 0.25), new Shear(0.5, 0.25, 1, 2), new Affine(1, 2, 3, 4, 5, 6), new Scale(0, 1)};
        for (Transform t : ts) p("inverse of " + t, tryIt(() -> t.createInverse()));
        p("concat", new Translate(1, 2).createConcatenation(new Translate(3, 4)) + " | " + new Scale(2, 2).createConcatenation(new Scale(3, 3)) + " | " + new Rotate(10).createConcatenation(new Rotate(20)) + " | " + new Translate(1, 2).createConcatenation(new Scale(2, 2)) + " | " + new Rotate(10, 1, 1).createConcatenation(new Rotate(20, 1, 1)) + " | " + new Scale(2, 2, 1, 1).createConcatenation(new Scale(3, 3, 1, 1)) + " | " + new Scale(2, 2).createConcatenation(new Translate(1, 1)));
        p("clone", new Rotate(30, 5, 6).clone() + " | " + new Affine(1, 2, 3, 4, 5, 6).clone());
        p("rotate 90 matrix", new Rotate(90).getMxx() + " " + new Rotate(90).getMxy() + " " + new Rotate(180).getMxx() + " " + new Rotate(180).getMxy() + " " + new Rotate(270).getMyx() + " " + new Rotate(45).getMxx() + " " + new Rotate(360).getMxy() + " " + new Rotate(-90).getMxx());
        Affine a = new Affine(); a.appendRotation(90);
        Affine b = new Affine(); b.appendRotation(180); Affine c = new Affine(); c.prependRotation(90); Affine e = new Affine(); e.appendRotation(45);
        p("affine rotation", a.getMxx() + " " + a.getMxy() + " " + a.getMyx() + " " + a.getMyy() + " | " + b.getMxx() + " " + b.getMxy() + " " + b.getMyx() + " " + b.getMyy() + " | " + c.getMxx() + " " + c.getMxy() + " | " + e.getMxx());
        p("Transform factories", Transform.translate(1, 2) + " | " + Transform.rotate(30, 1, 2) + " | " + Transform.scale(2, 3) + " | " + Transform.shear(1, 2) + " | " + Transform.affine(1, 2, 3, 4, 5, 6));

        System.out.println("# other");
        p("Duration valueOf", tryIt(() -> Duration.valueOf("+3s")) + " | " + tryIt(() -> Duration.valueOf(".5s")) + " | " + tryIt(() -> Duration.valueOf("5.s")) + " | " + tryIt(() -> Duration.valueOf("1S")) + " | " + tryIt(() -> Duration.valueOf("1MS")) + " | " + tryIt(() -> Duration.valueOf(" 1s")) + " | " + tryIt(() -> Duration.valueOf("1s ")) + " | " + tryIt(() -> Duration.valueOf("1.5.2s")) + " | " + tryIt(() -> Duration.valueOf("--1s")) + " | " + tryIt(() -> Duration.valueOf("1,5s")) + " | " + tryIt(() -> Duration.valueOf("0x10ms")) + " | " + tryIt(() -> Duration.valueOf("1d")));
        p("Duration toString", Duration.millis(0.5) + " | " + Duration.millis(1e10) + " | " + Duration.millis(1.0 / 3) + " | " + Duration.seconds(-0.0) + " | " + new Duration(12.25));
        for (String s : new String[] {"hsl(0,100%,50%)", "hsl(240,100%,100%)", "hsl(60,0%,50%)", "hsla(300,50%,50%,1)", "hsb(120,100%,50%)", "hsba(120,100%,50%,0.5)", "rgb(10,20,30)", "rgb(10.5,20,30)", "rgb(10%, 20%, 30%)", "rgba(10,20,30,50%)", "rgb(-5,0,0)", "rgba(0,0,0,2)", "#FF0000", "#Ff0", "0XFF0000", "Red", "rED", "rgb(1,2)", "rgb(1,2,3,4)", "rgba(1,2,3)", "hsl(120deg,100%,50%)", "RGB(255,0,0)", "rgb( 255 , 0 , 0 )", "#ff00", "#ff000", "0x", "#", "f00", "abc", "1234", "transparent ", "rgb(255,0,0) "})
            p("web " + s, tryIt(() -> { Color x = Color.web(s); return String.format(Locale.ROOT, "%.4f %.4f %.4f %.4f", x.getRed(), x.getGreen(), x.getBlue(), x.getOpacity()); }));
        for (String s : new String[] {"radial-gradient(radius 50%, red, blue)", "radial-gradient(center 20% 30%, radius 50%, red, blue)", "radial-gradient(radius 10px, red, blue)", "radial-gradient(center 5px 6px, radius 10px, reflect, red, blue)", "linear-gradient(to left, red, blue)", "linear-gradient(to top, red, blue)", "linear-gradient(to top left, red, blue)", "linear-gradient(from 10% 20% to 30% 40%, red, blue)", "linear-gradient(to right, repeat, red 10px, blue 20px)", "linear-gradient(red 50%, blue 50%)", "linear-gradient(to right, red, green, blue, white)", "linear-gradient(to right, red)", "linear-gradient(to right)", "linear-gradient(45deg, red, blue)", "radial-gradient(red, blue)", "linear-gradient(to right, rgb(1,2,3), #0f0 30%)", " red", "RED", "linear-gradient( to right , red , blue )", "LINEAR-GRADIENT(to right, red, blue)"})
            p("paint " + s, tryIt(() -> Paint.valueOf(s)));
        p("Point2D", new Point2D(3, 4).normalize() + " | " + new Point2D(0, 0).normalize() + " | " + new Point2D(1, 1).normalize() + " | " + new Point2D(0, 0).angle(1, 0) + " | " + new Point2D(1, 1).angle(new Point2D(1, 1)) + " | " + new Point2D(1, 0).angle(-1, 0) + " | " + new Point2D(1, 0).angle(1, 1) + " | " + new Point2D(2, 3).crossProduct(4, 5) + " | " + new Point2D(1, 2).multiply(3) + " | " + new Point2D(1, 2).hashCode());
    }
}
