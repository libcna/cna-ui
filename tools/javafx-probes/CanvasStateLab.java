import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.VPos;
import javafx.scene.canvas.Canvas;
import javafx.scene.canvas.GraphicsContext;
import javafx.scene.effect.BlendMode;
import javafx.scene.paint.Color;
import javafx.scene.shape.*;
import javafx.scene.text.Font;
import javafx.scene.text.FontSmoothingType;
import javafx.scene.text.TextAlignment;
import javafx.scene.transform.Affine;
import javafx.stage.Stage;

/** What a graphics context tells of its state: the defaults, values that it refuses, and what save and restore keep. */
public class CanvasStateLab extends Application {
    static GraphicsContext g;
    static String n(double v) { return String.format("%.3f", v); }
    static String dashes() { double[] d = g.getLineDashes(); if (d == null) return "null"; StringBuilder b = new StringBuilder("["); for (double x : d) b.append(b.length() > 1 ? " " : "").append(x); return b + "]"; }
    static String matrix() { Affine a = g.getTransform(); return n(a.getMxx()) + " " + n(a.getMxy()) + " " + n(a.getTx()) + " / " + n(a.getMyx()) + " " + n(a.getMyy()) + " " + n(a.getTy()); }
    static String state() {
        return "fill " + g.getFill() + " stroke " + g.getStroke() + " width " + g.getLineWidth() + " cap " + g.getLineCap() + " join " + g.getLineJoin() + " miter " + g.getMiterLimit()
            + " dashes " + dashes() + " offset " + g.getLineDashOffset() + " alpha " + g.getGlobalAlpha() + " blend " + g.getGlobalBlendMode() + " align " + g.getTextAlign() + " baseline " + g.getTextBaseline()
            + " rule " + g.getFillRule() + " smoothing " + g.isImageSmoothing() + " font smoothing " + g.getFontSmoothingType() + " font " + g.getFont().getName() + " " + g.getFont().getSize() + " effect " + g.getEffect(null);
    }
    static void step(String name, Runnable action) {
        String note = "";
        try { action.run(); } catch (Exception e) { note = " !" + e.getClass().getSimpleName(); }
        System.out.println(name + ": " + state() + " | " + matrix() + note);
    }
    @Override public void start(Stage stage) {
        Canvas canvas = new Canvas(100, 50);
        g = canvas.getGraphicsContext2D();
        step("new", () -> {});
        System.out.println("canvas: " + canvas.getWidth() + " x " + canvas.getHeight() + " same context " + (canvas.getGraphicsContext2D() == g) + " of canvas " + (g.getCanvas() == canvas) + " resizable " + canvas.isResizable() + " pref " + canvas.prefWidth(-1) + " min " + canvas.minWidth(-1) + " max " + canvas.maxWidth(-1));
        step("set everything", () -> { g.setFill(Color.RED); g.setStroke(Color.BLUE); g.setLineWidth(3); g.setLineCap(StrokeLineCap.ROUND); g.setLineJoin(StrokeLineJoin.BEVEL); g.setMiterLimit(4);
            g.setLineDashes(5, 2); g.setLineDashOffset(1.5); g.setGlobalAlpha(0.5); g.setGlobalBlendMode(BlendMode.MULTIPLY); g.setTextAlign(TextAlignment.CENTER); g.setTextBaseline(VPos.TOP);
            g.setFillRule(FillRule.EVEN_ODD); g.setImageSmoothing(false); g.setFontSmoothingType(FontSmoothingType.LCD); g.setFont(Font.font(20)); });
        step("line width 0", () -> g.setLineWidth(0));
        step("line width -1", () -> g.setLineWidth(-1));
        step("line width NaN", () -> g.setLineWidth(Double.NaN));
        step("line width infinite", () -> g.setLineWidth(Double.POSITIVE_INFINITY));
        step("miter 0", () -> g.setMiterLimit(0));
        step("miter -1", () -> g.setMiterLimit(-1));
        step("alpha 2", () -> g.setGlobalAlpha(2));
        step("alpha -1", () -> g.setGlobalAlpha(-1));
        step("alpha NaN", () -> g.setGlobalAlpha(Double.NaN));
        step("fill null", () -> g.setFill(null));
        step("stroke null", () -> g.setStroke(null));
        step("font null", () -> g.setFont(null));
        step("cap null", () -> g.setLineCap(null));
        step("blend null", () -> g.setGlobalBlendMode(null));
        step("align null", () -> g.setTextAlign(null));
        step("baseline null", () -> g.setTextBaseline(null));
        step("rule null", () -> g.setFillRule(null));
        step("dashes with a negative", () -> g.setLineDashes(4, -1));
        step("dashes of zeros", () -> g.setLineDashes(0, 0));
        step("dashes odd", () -> g.setLineDashes(1, 2, 3));
        step("dashes none", () -> g.setLineDashes());
        step("dashes null", () -> g.setLineDashes((double[]) null));
        step("dash offset NaN", () -> g.setLineDashOffset(Double.NaN));
        step("save", () -> g.save());
        step("change after save", () -> { g.setFill(Color.GREEN); g.setLineWidth(9); g.setGlobalAlpha(1); g.translate(10, 20); g.scale(2, 3); g.setLineDashes(7); g.setFont(Font.font(8)); });
        step("save again", () -> g.save());
        step("rotate", () -> g.rotate(90));
        step("restore", () -> g.restore());
        step("restore again", () -> g.restore());
        step("restore with nothing saved", () -> g.restore());
        step("transform", () -> g.transform(1, 0, 0, 1, 5, 6));
        step("setTransform", () -> g.setTransform(2, 0, 0, 2, 1, 1));
        step("setTransform(Affine)", () -> g.setTransform(new Affine()));
        step("scale 0", () -> g.scale(0, 0));
        step("identity again", () -> g.setTransform(new Affine()));
        step("clearRect", () -> g.clearRect(0, 0, 100, 50));
        step("resize the canvas", () -> { canvas.setWidth(200); canvas.setHeight(80); });
        step("path", () -> { g.beginPath(); g.moveTo(10, 10); g.lineTo(60, 10); g.lineTo(60, 40); g.closePath(); });
        System.out.println("point in path: " + g.isPointInPath(50, 15) + " " + g.isPointInPath(15, 35) + " " + g.isPointInPath(10, 10) + " " + g.isPointInPath(200, 200));
        step("translate, same path", () -> g.translate(100, 0));
        System.out.println("point in path after translate: " + g.isPointInPath(50, 15) + " " + g.isPointInPath(150, 15));
        step("begin a new path", () -> g.beginPath());
        System.out.println("point in an empty path: " + g.isPointInPath(50, 15));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
