import java.io.File;
import java.util.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.image.WritableImage;
import javafx.scene.input.*;
import javafx.stage.Stage;

/** The formats of data, what a content tells, and what the clipboard of the system gives back. */
public class ClipboardLab extends Application {
    static void p(String name, Object value) { System.out.println(name + ": " + value); }
    static String attempt(java.util.concurrent.Callable<Object> c) { try { return String.valueOf(c.call()); } catch (Exception e) { return "!" + e.getClass().getSimpleName(); } }
    static String types(Set<DataFormat> all) { TreeSet<String> names = new TreeSet<>(); for (DataFormat f : all) names.add(f.toString()); return names.toString(); }
    static String tell(Clipboard c) {
        return "string " + c.hasString() + " " + c.getString() + " url " + c.hasUrl() + " " + c.getUrl() + " html " + c.hasHtml() + " " + c.getHtml() + " rtf " + c.hasRtf() + " " + c.getRtf()
            + " image " + c.hasImage() + " files " + c.hasFiles() + " " + c.getFiles() + " types " + types(c.getContentTypes());
    }
    @Override public void start(Stage stage) {
        System.out.println("# formats");
        for (DataFormat f : new DataFormat[] {DataFormat.PLAIN_TEXT, DataFormat.HTML, DataFormat.RTF, DataFormat.URL, DataFormat.IMAGE, DataFormat.FILES})
            p("format", f + " identifiers " + new TreeSet<>(f.getIdentifiers()));
        DataFormat own = new DataFormat("application/x-own", "own-kind");
        p("own", own + " identifiers " + new TreeSet<>(own.getIdentifiers()) + " equal to itself " + own.equals(own) + " found " + (DataFormat.lookupMimeType("own-kind") == own) + " " + (DataFormat.lookupMimeType("application/x-own") == own));
        p("the same again", attempt(() -> new DataFormat("application/x-own")));
        p("one of two taken", attempt(() -> new DataFormat("application/x-new", "own-kind")));
        p("plain text again", attempt(() -> new DataFormat("text/plain")));
        p("no identifier", attempt(() -> new DataFormat()));
        p("null identifier", attempt(() -> new DataFormat((String) null)));
        p("lookup", DataFormat.lookupMimeType("text/plain") + " " + DataFormat.lookupMimeType("text/html") + " " + DataFormat.lookupMimeType("nothing/such") + " " + attempt(() -> DataFormat.lookupMimeType(null)));
        p("hash and equals", DataFormat.PLAIN_TEXT.equals(DataFormat.lookupMimeType("text/plain")) + " " + DataFormat.PLAIN_TEXT.equals(DataFormat.HTML) + " " + DataFormat.PLAIN_TEXT.equals("text/plain"));

        System.out.println("# content");
        ClipboardContent c = new ClipboardContent();
        p("empty", "size " + c.size() + " string " + c.hasString() + " " + c.getString() + " url " + c.hasUrl() + " " + c.getUrl() + " html " + c.hasHtml() + " rtf " + c.hasRtf() + " image " + c.hasImage() + " " + c.getImage() + " files " + c.hasFiles() + " " + c.getFiles());
        p("put", c.putString("text") + " " + c.putUrl("http://example.org/") + " " + c.putHtml("<b>x</b>") + " " + c.putRtf("{\\rtf1 x}") + " " + c.putFiles(List.of(new File("/tmp/a.txt"))) + " " + c.putFilesByPath(List.of("/tmp/b.txt", "/tmp/c.txt")) + " " + c.putImage(new WritableImage(2, 2)));
        p("filled", "size " + c.size() + " string " + c.getString() + " url " + c.getUrl() + " html " + c.getHtml() + " rtf " + c.getRtf() + " files " + c.getFiles() + " image " + (c.getImage() != null) + " types " + types(c.keySet()));
        p("put null", attempt(() -> c.putString(null)) + " " + c.hasString() + " " + c.getString() + " size " + c.size());
        p("put empty", c.putString("") + " " + c.hasString() + " '" + c.getString() + "'");
        p("own data", c.put(own, "mine") + " " + c.get(own) + " " + c.containsKey(own));
        p("wrong kind of value", attempt(() -> { ClipboardContent w = new ClipboardContent(); w.put(DataFormat.PLAIN_TEXT, 42); return w.hasString() + " " + attempt(() -> w.getString()); }));
        p("files of a wrong kind", attempt(() -> { ClipboardContent w = new ClipboardContent(); w.put(DataFormat.FILES, "not a list"); return w.hasFiles() + " " + attempt(() -> w.getFiles()); }));

        System.out.println("# clipboard");
        Clipboard board = Clipboard.getSystemClipboard();
        p("same", Clipboard.getSystemClipboard() == board);
        ClipboardContent one = new ClipboardContent(); one.putString("first"); one.putHtml("<i>first</i>");
        p("set", board.setContent(one) + " | " + tell(board));
        p("content", "string " + board.getContent(DataFormat.PLAIN_TEXT) + " html " + board.getContent(DataFormat.HTML) + " url " + board.getContent(DataFormat.URL) + " has url " + board.hasContent(DataFormat.URL) + " null format " + attempt(() -> board.getContent(null)));
        ClipboardContent two = new ClipboardContent(); two.putUrl("http://example.org/a"); two.put(own, "mine");
        p("set another", board.setContent(two) + " | " + tell(board) + " own " + board.getContent(own));
        one.putString("changed later");
        p("the content was copied", board.setContent(one) + " " + board.getString() + " then " + one.putString("after") + " " + board.getString());
        p("set an empty content", board.setContent(new ClipboardContent()) + " | " + tell(board));
        p("set null", attempt(() -> board.setContent(null)));
        ClipboardContent files = new ClipboardContent(); files.putFiles(List.of(new File("/tmp/a.txt"), new File("/tmp/b b.txt")));
        p("files", board.setContent(files) + " | " + tell(board));
        board.setContent(one);
        p("clear", attempt(() -> { board.clear(); return tell(board); }));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
