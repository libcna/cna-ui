import java.io.File;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.*;
import java.util.concurrent.CountDownLatch;
import java.util.function.Supplier;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.image.Image;
import javafx.scene.image.PixelReader;
import javafx.scene.image.WritableImage;
import javafx.scene.input.*;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

/**
 * What the clipboard of the system exchanges with other programs on X11: the targets that JavaFX offers for each
 * format, what it gives them, and what it makes of what they offer (xclip stands for the other program). Run with
 * tools/javafx-probes/run.sh ClipboardExchangeLab <scratch directory>; needs xclip.
 */
public class ClipboardExchangeLab extends Application {
    static File dir;

    /** Runs a command away from the FX thread, which must stay free to answer the requests for the selection. */
    static String run(String input, String... command) {
        try {
            Process process = new ProcessBuilder(command).redirectErrorStream(true).start();
            if (input != null)
                process.getOutputStream().write(input.getBytes(StandardCharsets.UTF_8));
            process.getOutputStream().close();
            byte[] out = process.getInputStream().readAllBytes();
            process.waitFor();
            return new String(out, StandardCharsets.ISO_8859_1);
        } catch (Exception e) {
            return "!" + e;
        }
    }

    static String visible(String text) {
        if (text == null)
            return "null";
        StringBuilder s = new StringBuilder();
        for (char c : text.toCharArray())
            s.append(c == '\r' ? "\\r" : c == '\n' ? "\\n" : c < 32 || c > 126 ? String.format("\\x%02x", (int) c) : String.valueOf(c));
        return s.toString();
    }

    static String targets() {
        TreeSet<String> all = new TreeSet<>(Arrays.asList(run(null, "xclip", "-selection", "clipboard", "-o", "-t", "TARGETS").split("\n")));
        all.removeIf(String::isEmpty);
        return all.toString();
    }

    static String get(String target) { return visible(run(null, "xclip", "-selection", "clipboard", "-o", "-t", target)); }

    static <T> T fx(Supplier<T> what) throws Exception {
        Object[] result = new Object[1];
        CountDownLatch done = new CountDownLatch(1);
        Platform.runLater(() -> {
            try {
                result[0] = what.get();
            } catch (RuntimeException e) {
                result[0] = "!" + e;
            }
            done.countDown();
        });
        done.await();
        @SuppressWarnings("unchecked") T value = (T) result[0];
        return value;
    }

    static String tell(Clipboard c) {
        TreeSet<String> types = new TreeSet<>();
        for (DataFormat f : c.getContentTypes())
            types.add(f.toString());
        String image = "none";
        if (c.hasImage()) {
            Image i = c.getImage();
            PixelReader r = i == null ? null : i.getPixelReader();
            image = i == null ? "null" : (int) i.getWidth() + "x" + (int) i.getHeight() + (r == null ? "" : " " + r.getColor(0, 0) + " " + r.getColor(2, 1) + " " + String.format("%08x", r.getArgb(1, 0)));
        }
        return "string " + c.hasString() + " " + (c.hasString() ? visible(c.getString()) : "") + "; html " + c.hasHtml() + " " + (c.hasHtml() ? visible(c.getHtml()) : "")
            + "; url " + c.hasUrl() + " " + (c.hasUrl() ? c.getUrl() : "") + "; image " + image + "; files " + c.hasFiles() + " " + (c.hasFiles() ? c.getFiles() : "") + "; types " + types;
    }

    static WritableImage picture() {
        WritableImage image = new WritableImage(3, 2);
        image.getPixelWriter().setColor(0, 0, Color.RED);
        image.getPixelWriter().setColor(1, 0, Color.rgb(0, 255, 0, 0.5));
        image.getPixelWriter().setColor(2, 0, Color.BLUE);
        image.getPixelWriter().setColor(0, 1, Color.TRANSPARENT);
        image.getPixelWriter().setColor(1, 1, Color.WHITE);
        image.getPixelWriter().setColor(2, 1, Color.rgb(10, 20, 30));
        return image;
    }

    @Override public void start(Stage stage) {
        stage.show();
        new Thread(() -> {
            try {
                Clipboard c = fx(Clipboard::getSystemClipboard);
                System.out.println("# what JavaFX offers");
                fx(() -> c.setContent(Map.of(DataFormat.PLAIN_TEXT, "héllo")));
                System.out.println("string: targets " + targets() + "; UTF8_STRING " + get("UTF8_STRING") + "; text/plain " + get("text/plain"));
                fx(() -> c.setContent(Map.of(DataFormat.IMAGE, picture())));
                String png = run(null, "sh", "-c", "xclip -selection clipboard -o -t image/png > '" + dir + "/fx.png'; file -b '" + dir + "/fx.png'");
                System.out.println("image: targets " + targets() + "; image/png " + png.trim());
                File a = new File(dir, "a b.txt"), b = new File(dir, "ü.txt");
                Files.writeString(a.toPath(), "a");
                Files.writeString(b.toPath(), "b");
                fx(() -> c.setContent(Map.of(DataFormat.FILES, List.of(a, b))));
                System.out.println("files: targets " + targets() + "; text/uri-list " + get("text/uri-list") + "; UTF8_STRING " + get("UTF8_STRING"));
                fx(() -> c.setContent(Map.of(DataFormat.HTML, "<b>x</b>", DataFormat.PLAIN_TEXT, "x")));
                System.out.println("html and string: targets " + targets() + "; text/html " + get("text/html"));
                fx(() -> c.setContent(Map.of(DataFormat.URL, "https://example.org/")));
                System.out.println("url: targets " + targets() + "; text/uri-list " + get("text/uri-list") + "; UTF8_STRING " + get("UTF8_STRING"));
                DataFormat own = new DataFormat("application/x-own");
                fx(() -> c.setContent(Map.of(own, "mine", DataFormat.PLAIN_TEXT, "s")));
                System.out.println("own format and string: targets " + targets() + "; application/x-own " + get("application/x-own"));
                fx(() -> c.setContent(Map.of(DataFormat.RTF, "{\\rtf1 x}")));
                System.out.println("rtf: targets " + targets() + "; text/rtf " + get("text/rtf"));
                File odd = new File(dir, "x#%+(1) ~,;=@&$!'[a]:\\.txt");
                Files.writeString(odd.toPath(), "o");
                fx(() -> c.setContent(Map.of(DataFormat.FILES, List.of(odd, new File("/nowhere/missing.txt")))));
                System.out.println("odd and missing files: text/uri-list " + get("text/uri-list"));
                fx(() -> c.setContent(Map.of(DataFormat.FILES, List.of(a), DataFormat.URL, "https://example.org/u", DataFormat.PLAIN_TEXT, "t")));
                System.out.println("files, url and string: targets " + targets() + "; text/uri-list " + get("text/uri-list"));

                System.out.println("# what JavaFX makes of what xclip offers");
                WritableImage fxPicture = picture();
                java.awt.image.BufferedImage buffered = new java.awt.image.BufferedImage(3, 2, java.awt.image.BufferedImage.TYPE_INT_ARGB);
                for (int y = 0; y < 2; ++y)
                    for (int x = 0; x < 3; ++x)
                        buffered.setRGB(x, y, fxPicture.getPixelReader().getArgb(x, y));
                javax.imageio.ImageIO.write(buffered, "png", new File(dir, "in.png"));
                String[][] offers = {
                    {"UTF8_STRING", "plain text", "ünïcode text"},
                    {"text/html", "html", "<i>h</i>"},
                    {"text/uri-list", "uri list of two files", "file://" + a.getAbsolutePath().replace(" ", "%20") + "\r\nfile://" + b.getAbsolutePath().replace("ü", "%C3%BC") + "\r\n"},
                    {"text/uri-list", "uri list with a comment and a web address", "# comment\r\nhttps://example.org/x\r\nfile://" + a.getAbsolutePath().replace(" ", "%20") + "\r\n"},
                    {"text/uri-list", "uri list with a host", "file://localhost" + a.getAbsolutePath().replace(" ", "%20") + "\r\n"},
                    {"x-special/gnome-copied-files", "gnome copied files", "copy\nfile://" + a.getAbsolutePath().replace(" ", "%20")},
                    {"text/uri-list", "uri list of a web address", "https://example.org/x\r\n"},
                    {"text/rtf", "rtf", "{\\rtf1 r}"},
                    {"text/uri-list", "uri list of a file that is not there", "file:///nowhere/missing.txt\r\n"},
                    {"UTF8_STRING", "a file uri as text", "file://" + a.getAbsolutePath().replace(" ", "%20")},
                    {"text/uri-list", "uri list without a line end", "file://" + b.getAbsolutePath().replace("ü", "%C3%BC")},
                };
                for (String[] offer : offers) {
                    // A command put in the background by sh reads nothing from its standard input: from a file then.
                    File offered = new File(dir, "offer.txt");
                    Files.writeString(offered.toPath(), offer[2]);
                    run(null, "sh", "-c", "xclip -selection clipboard -i -t '" + offer[0] + "' '" + offered + "' > /dev/null 2>&1 &");
                    Thread.sleep(600);
                    System.out.println(offer[1] + ": " + fx(() -> tell(c)));
                }
                run(null, "sh", "-c", "xclip -selection clipboard -i -t image/png '" + dir + "/in.png' > /dev/null 2>&1 &");
                Thread.sleep(400);
                System.out.println("image/png: " + fx(() -> tell(c)));
                run(null, "sh", "-c", "convert '" + dir + "/in.png' '" + dir + "/in.bmp' && xclip -selection clipboard -i -t image/bmp '" + dir + "/in.bmp' > /dev/null 2>&1 &");
                Thread.sleep(400);
                System.out.println("image/bmp: " + fx(() -> tell(c)));
                run(null, "sh", "-c", "convert '" + dir + "/in.png' '" + dir + "/in.jpg' && xclip -selection clipboard -i -t image/jpeg '" + dir + "/in.jpg' > /dev/null 2>&1 &");
                Thread.sleep(400);
                System.out.println("image/jpeg: " + fx(() -> tell(c)).replaceAll("Color\\[[^]]*\\]", "Color[..]").replaceAll(" [0-9a-f]{8};", " ........;"));
                fx(() -> {
                    c.setContent(Map.of(DataFormat.PLAIN_TEXT, "own again"));
                    return null;
                });
                System.out.println("after own content again: " + fx(() -> tell(c)));
            } catch (Exception e) {
                e.printStackTrace();
            }
            Platform.exit();
        }).start();
    }

    public static void main(String[] args) {
        dir = new File(args[0]);
        dir.mkdirs();
        launch(args);
    }
}
