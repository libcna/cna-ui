import javafx.application.Application;
import javafx.application.HostServices;
import javafx.application.Platform;
import javafx.stage.Stage;

/** What HostServices tells of the code base and document base, and how it resolves addresses. */
public class HostLab extends Application {
    @Override public void start(Stage stage) {
        HostServices h = getHostServices();
        System.out.println("codeBase [" + h.getCodeBase() + "]");
        System.out.println("documentBase [" + h.getDocumentBase() + "]");
        String base = "http://example.com/a/b/c.html";
        for (String r : new String[] {"d.html", "../d.html?x=1", "/d/./e/", "..", "#top", "mailto:someone", "", "?q", "//other.org/x", "d e.html"})
            System.out.println("resolve [" + r + "] " + attempt(() -> h.resolveURI(base, r)));
        System.out.println("resolve [#top] against a base with a query and fragment " + attempt(() -> h.resolveURI("http://example.com/a/b/c.html?q#f", "#top")));
        System.out.println("resolve [d.html] against a base with a query and fragment " + attempt(() -> h.resolveURI("http://example.com/a/b/c.html?q#f", "d.html")));
        System.out.println("resolve [x] against a base without a path " + attempt(() -> h.resolveURI("http://example.com", "x")));
        System.out.println("resolve against documentBase " + h.resolveURI(h.getDocumentBase(), "splash.jpg"));
        System.out.println("resolve file: " + attempt(() -> h.resolveURI("file:/tmp/x/", "../y z.txt")));
        Platform.exit();
    }
    static String attempt(java.util.concurrent.Callable<String> c) { try { return c.call(); } catch (Exception e) { return "!" + e.getClass().getSimpleName() + ": " + e.getMessage(); } }
}
