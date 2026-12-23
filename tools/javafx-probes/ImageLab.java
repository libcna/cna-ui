import java.awt.image.BufferedImage;
import java.io.File;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Rectangle2D;
import javafx.scene.image.*;
import javafx.stage.Stage;

/** The sizes of images that are loaded with a wanted size, what a failed image tells, and the bounds of image views. */
public class ImageLab extends Application {
    static String n(double v) { return String.format("%.2f", v); }
    static void p(String name, String value) { System.out.println(name + ": " + value); }
    @Override public void start(Stage stage) throws Exception {
        File dir = new File("out-image"); dir.mkdirs();
        BufferedImage b = new BufferedImage(40, 20, BufferedImage.TYPE_INT_ARGB);
        for (int y = 0; y < 20; ++y) for (int x = 0; x < 40; ++x) b.setRGB(x, y, 0xff000000 | (x * 6) << 16 | (y * 12) << 8 | 0x40);
        File png = new File(dir, "forty.png");
        javax.imageio.ImageIO.write(b, "png", png);
        String url = png.toURI().toString();
        System.out.println("# loading");
        double[][] wanted = {{0, 0}, {80, 0}, {0, 10}, {80, 80}, {20, 20}, {10, 40}, {-5, 30}, {0.4, 0.4}, {100.6, 0}};
        for (double[] w : wanted) for (boolean ratio : new boolean[] {false, true}) {
            Image i = new Image(url, w[0], w[1], ratio, true);
            p("wanted " + w[0] + " x " + w[1] + (ratio ? " keeping the ratio" : " stretched"), n(i.getWidth()) + " x " + n(i.getHeight()) + " requested " + i.getRequestedWidth() + " x " + i.getRequestedHeight() + " preserve " + i.isPreserveRatio() + " smooth " + i.isSmooth() + " error " + i.isError() + " progress " + i.getProgress());
        }
        Image plain = new Image(url);
        p("plain", n(plain.getWidth()) + " x " + n(plain.getHeight()) + " url " + (plain.getUrl().equals(url)) + " background " + plain.isBackgroundLoading() + " smooth " + plain.isSmooth() + " preserve " + plain.isPreserveRatio() + " progress " + plain.getProgress() + " exception " + plain.getException());
        Image missing = new Image(new File(dir, "missing.png").toURI().toString());
        p("missing file", n(missing.getWidth()) + " x " + n(missing.getHeight()) + " error " + missing.isError() + " progress " + missing.getProgress() + " exception " + (missing.getException() == null ? "null" : missing.getException().getClass().getSimpleName()) + " reader " + (missing.getPixelReader() == null ? "null" : "set"));
        File text = new File(dir, "text.png"); java.nio.file.Files.writeString(text.toPath(), "not a picture");
        Image broken = new Image(text.toURI().toString());
        p("not a picture", n(broken.getWidth()) + " x " + n(broken.getHeight()) + " error " + broken.isError() + " progress " + broken.getProgress() + " exception " + (broken.getException() == null ? "null" : broken.getException().getClass().getSimpleName()));
        for (String bad : new String[] {"", "no scheme and no file.png", null}) {
            try { Image i = new Image(bad); p("url " + bad, "error " + i.isError()); } catch (Exception e) { p("url " + bad, "!" + e.getClass().getSimpleName()); }
        }
        PixelReader r = plain.getPixelReader();
        p("pixels", Integer.toHexString(r.getArgb(0, 0)) + " " + Integer.toHexString(r.getArgb(39, 19)) + " " + r.getColor(10, 5) + " format " + r.getPixelFormat().getType());
        for (int[] at : new int[][] {{40, 0}, {-1, 0}, {0, 20}}) {
            try { p("pixel " + at[0] + "," + at[1], Integer.toHexString(r.getArgb(at[0], at[1]))); } catch (Exception e) { p("pixel " + at[0] + "," + at[1], "!" + e.getClass().getSimpleName()); }
        }
        WritableImage w = new WritableImage(3, 2);
        p("writable", n(w.getWidth()) + " x " + n(w.getHeight()) + " first " + Integer.toHexString(w.getPixelReader().getArgb(0, 0)) + " format " + w.getPixelReader().getPixelFormat().getType() + " writer " + w.getPixelWriter().getPixelFormat().getType() + " progress " + w.getProgress() + " url " + w.getUrl());
        for (int[] size : new int[][] {{0, 5}, {5, 0}, {-1, 5}}) {
            try { new WritableImage(size[0], size[1]); p("writable " + size[0] + " x " + size[1], "made"); } catch (Exception e) { p("writable " + size[0] + " x " + size[1], "!" + e.getClass().getSimpleName()); }
        }
        WritableImage part = new WritableImage(r, 10, 5, 4, 3);
        p("writable from a part", n(part.getWidth()) + " x " + n(part.getHeight()) + " first " + Integer.toHexString(part.getPixelReader().getArgb(0, 0)));
        try { new WritableImage(r, 38, 0, 4, 3); p("part outside", "made"); } catch (Exception e) { p("part outside", "!" + e.getClass().getSimpleName()); }

        System.out.println("# views");
        Object[][] views = {
            {0.0, 0.0, false, null}, {80.0, 0.0, false, null}, {0.0, 10.0, false, null}, {80.0, 80.0, false, null}, {80.0, 0.0, true, null}, {0.0, 10.0, true, null},
            {80.0, 80.0, true, null}, {10.0, 80.0, true, null}, {-1.0, -1.0, true, null}, {0.0, 0.0, false, new Rectangle2D(10, 5, 20, 10)}, {80.0, 0.0, true, new Rectangle2D(10, 5, 20, 10)},
            {80.0, 80.0, false, new Rectangle2D(10, 5, 20, 10)}, {0.0, 0.0, false, new Rectangle2D(30, 10, 20, 20)}, {0.0, 0.0, false, new Rectangle2D(0, 0, 0, 0)}, {50.0, 50.0, true, new Rectangle2D(-10, -10, 30, 30)},
        };
        for (Object[] v : views) {
            ImageView view = new ImageView(plain);
            view.setFitWidth((Double) v[0]); view.setFitHeight((Double) v[1]); view.setPreserveRatio((Boolean) v[2]);
            if (v[3] != null) view.setViewport((Rectangle2D) v[3]);
            Rectangle2D port = (Rectangle2D) v[3];
            p("fit " + v[0] + " x " + v[1] + ((Boolean) v[2] ? " keeping the ratio" : " stretched") + (port == null ? "" : " viewport " + port.getMinX() + "," + port.getMinY() + " " + port.getWidth() + "x" + port.getHeight()),
              n(view.getLayoutBounds().getWidth()) + " x " + n(view.getLayoutBounds().getHeight()) + " pref " + n(view.prefWidth(-1)) + " x " + n(view.prefHeight(-1)) + " min " + n(view.minWidth(-1)) + " max " + n(view.maxWidth(-1)) + " resizable " + view.isResizable());
        }
        ImageView empty = new ImageView();
        p("no image", n(empty.getLayoutBounds().getWidth()) + " x " + n(empty.getLayoutBounds().getHeight()) + " smooth " + empty.isSmooth() + " preserve " + empty.isPreserveRatio() + " fit " + empty.getFitWidth() + " viewport " + empty.getViewport() + " x " + empty.getX());
        ImageView moved = new ImageView(plain); moved.setX(7); moved.setY(3);
        p("moved", moved.getLayoutBounds().getMinX() + "," + moved.getLayoutBounds().getMinY() + " " + n(moved.getBoundsInParent().getMinX()) + " contains " + moved.contains(8, 4) + " " + moved.contains(1, 1));
        ImageView failed = new ImageView(missing); failed.setFitWidth(30);
        p("view of a failed image", n(failed.getLayoutBounds().getWidth()) + " x " + n(failed.getLayoutBounds().getHeight()));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
