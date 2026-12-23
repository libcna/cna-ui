import java.lang.reflect.*;
import java.util.*;
import java.util.jar.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.css.CssMetaData;
import javafx.css.Styleable;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.stage.Stage;

/** The properties that a style sheet may set on every node, with their sub-properties, once the node has its skin. */
public class CssNamesLab extends Application {
    static void collect(List<? extends CssMetaData<? extends Styleable, ?>> all, TreeMap<String, String> into) {
        if (all == null) return;
        for (CssMetaData<? extends Styleable, ?> m : all) {
            Object initial = null;
            try { initial = m.getInitialValue(null); } catch (Throwable t) { initial = "?"; }
            into.put(m.getProperty(), (m.isInherits() ? "inherits" : "own") + " " + String.valueOf(initial).replace("\n", " "));
            collect(m.getSubProperties(), into);
        }
    }
    @Override public void start(Stage stage) throws Exception {
        List<String> names = new ArrayList<>();
        for (String jar : System.getProperty("jdk.module.path").split(":")) {
            if (!jar.endsWith(".jar")) continue;
            try (JarFile file = new JarFile(jar)) {
                for (Enumeration<JarEntry> e = file.entries(); e.hasMoreElements();) {
                    String n = e.nextElement().getName();
                    if (n.startsWith("javafx/scene/") && n.endsWith(".class") && !n.contains("$")) names.add(n.substring(0, n.length() - 6).replace('/', '.'));
                }
            }
        }
        Collections.sort(names);
        Group root = new Group();
        stage.setScene(new Scene(root, 300, 300));
        stage.show();
        for (String name : names) {
            if (name.contains(".web.") || name.contains(".media.") || name.contains(".skin.")) continue;
            Object o;
            try {
                Class<?> c = Class.forName(name);
                if (!Node.class.isAssignableFrom(c) || !Modifier.isPublic(c.getModifiers()) || Modifier.isAbstract(c.getModifiers())) continue;
                o = c.getConstructor().newInstance();
            } catch (Throwable t) { continue; }
            Node node = (Node) o;
            try { root.getChildren().setAll(node); node.applyCss(); } catch (Throwable t) { }
            TreeMap<String, String> found = new TreeMap<>();
            collect(node.getCssMetaData(), found);
            for (Map.Entry<String, String> e : found.entrySet()) System.out.println(name + " " + e.getKey() + " " + e.getValue());
            root.getChildren().clear();
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
