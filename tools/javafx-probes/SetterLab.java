import java.lang.reflect.*;
import java.util.*;
import java.util.jar.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.stage.Stage;

/** What a getter tells after its setter was given a number: which values a class keeps, limits or refuses. */
public class SetterLab extends Application {
    static String text(Object v) { return v == null ? "null" : String.valueOf(v); }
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
        double[] doubles = {-5.0, 0.0, 0.5, 2.0, 150.0, Double.NaN};
        int[] ints = {-5, 0, 3, 150};
        for (String name : names) {
            if (!(name.startsWith("javafx.scene.") || name.startsWith("javafx.stage.") || name.startsWith("javafx.animation."))) continue;
            if (name.contains(".web.") || name.contains(".media.") || name.contains(".robot.") || name.startsWith("javafx.scene.control.skin.")) continue;
            Class<?> c;
            Constructor<?> k;
            try {
                c = Class.forName(name);
                if (!Modifier.isPublic(c.getModifiers()) || Modifier.isAbstract(c.getModifiers()) || c.isEnum() || c.isInterface()) continue;
                k = c.getConstructor();
                k.newInstance();
            } catch (Throwable t) { continue; }
            TreeMap<String, Method> setters = new TreeMap<>();
            for (Method m : c.getMethods()) {
                String n = m.getName();
                if (!n.startsWith("set") || n.length() < 4 || m.getParameterCount() != 1 || Modifier.isStatic(m.getModifiers()) || m.isAnnotationPresent(Deprecated.class)) continue;
                Class<?> t = m.getParameterTypes()[0];
                if (t != double.class && t != int.class) continue;
                setters.put(n.substring(3), m);
            }
            for (Map.Entry<String, Method> e : setters.entrySet()) {
                Method getter;
                try { getter = c.getMethod("get" + e.getKey()); } catch (NoSuchMethodException x) { continue; }
                boolean whole = e.getValue().getParameterTypes()[0] == int.class;
                String member = Character.toLowerCase(e.getKey().charAt(0)) + e.getKey().substring(1);
                int count = whole ? ints.length : doubles.length;
                for (int i = 0; i < count; ++i) {
                    Object given = whole ? (Object) ints[i] : (Object) doubles[i];
                    String result;
                    try {
                        Object o = k.newInstance();
                        try { e.getValue().invoke(o, given); result = text(getter.invoke(o)); }
                        catch (InvocationTargetException x) { result = "!" + x.getCause().getClass().getSimpleName(); }
                    } catch (Throwable x) { result = "?"; }
                    System.out.println(name + " " + member + " " + given + " = " + result);
                }
            }
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
