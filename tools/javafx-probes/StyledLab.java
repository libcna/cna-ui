import java.lang.reflect.*;
import java.util.*;
import java.util.jar.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.stage.Stage;

/** What every node tells of itself once it is in a scene and the style sheet of JavaFX has been applied to it. */
public class StyledLab extends Application {
    static boolean simple(Class<?> t) {
        return t.isPrimitive() || t == String.class || t.isEnum() || t == javafx.geometry.Insets.class || t == javafx.util.Duration.class
            || t == javafx.scene.paint.Color.class || t == javafx.scene.paint.Paint.class || t == javafx.geometry.Point3D.class;
    }
    @Override public void start(Stage stage) throws Exception {
        List<String> names = new ArrayList<>();
        for (String jar : System.getProperty("jdk.module.path").split(":")) {
            if (!jar.endsWith(".jar")) continue;
            try (JarFile file = new JarFile(jar)) {
                for (Enumeration<JarEntry> e = file.entries(); e.hasMoreElements();) {
                    String n = e.nextElement().getName();
                    if (n.startsWith("javafx/") && n.endsWith(".class") && !n.contains("$")) names.add(n.substring(0, n.length() - 6).replace('/', '.'));
                }
            }
        }
        Collections.sort(names);
        javafx.scene.layout.Pane root = new javafx.scene.layout.Pane();
        stage.setScene(new javafx.scene.Scene(root, 600, 400));
        stage.show();
        for (String name : names) {
            if (!(name.startsWith("javafx.scene.") || name.startsWith("javafx.stage.") || name.startsWith("javafx.animation."))) continue;
            if (name.contains(".web.") || name.contains(".media.") || name.contains(".robot.") || name.startsWith("javafx.scene.control.skin.")) continue;
            Class<?> c;
            Object o;
            try {
                c = Class.forName(name);
                if (!Modifier.isPublic(c.getModifiers()) || Modifier.isAbstract(c.getModifiers()) || c.isEnum() || c.isInterface()) continue;
                Constructor<?> k = c.getConstructor();
                o = k.newInstance();
            } catch (Throwable t) { continue; }
            if (!(o instanceof javafx.scene.Node)) continue;
            javafx.scene.Node node = (javafx.scene.Node) o;
            try { root.getChildren().setAll(node); root.applyCss(); root.layout(); } catch (Throwable t) { continue; }
            TreeMap<String, String> values = new TreeMap<>();
            for (Method m : c.getMethods()) {
                String n = m.getName();
                if (m.getParameterCount() != 0 || Modifier.isStatic(m.getModifiers()) || m.getDeclaringClass() == Object.class) continue;
                String p = n.startsWith("get") && n.length() > 3 ? n.substring(3) : n.startsWith("is") && n.length() > 2 ? n.substring(2) : null;
                if (p == null || !simple(m.getReturnType())) continue;
                if (m.isAnnotationPresent(Deprecated.class)) continue;
                p = Character.toLowerCase(p.charAt(0)) + p.substring(1);
                try { Object v = m.invoke(o); values.put(p, v == null ? "null" : v instanceof String ? "\"" + v + "\"" : String.valueOf(v)); } catch (Throwable t) { values.put(p, "!" + (t.getCause() == null ? t : t.getCause()).getClass().getSimpleName()); }
            }
            for (Map.Entry<String, String> e : values.entrySet()) System.out.println(name + " " + e.getKey() + " = " + e.getValue().replace("\n", "\\n"));
            root.getChildren().clear();
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
