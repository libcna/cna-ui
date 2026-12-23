import java.lang.reflect.*;
import java.util.*;
import java.util.jar.*;

/** What an FXML document may set on every class: its setters (W), the lists and maps that it can fill (L) and the static setters for children (S). */
public class WritableLab {
    public static void main(String[] a) throws Exception {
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
        for (String name : names) {
            if (!(name.startsWith("javafx.scene.") || name.startsWith("javafx.stage.") || name.startsWith("javafx.animation.") || name.startsWith("javafx.geometry."))) continue;
            if (name.contains(".web.") || name.contains(".media.") || name.contains(".robot.") || name.startsWith("javafx.scene.control.skin.")) continue;
            Class<?> c;
            try { c = Class.forName(name, false, WritableLab.class.getClassLoader()); } catch (Throwable t) { continue; }
            if (!Modifier.isPublic(c.getModifiers()) || c.isEnum() || c.isInterface()) continue;
            TreeSet<String> lines = new TreeSet<>();
            for (Method m : c.getDeclaredMethods()) {
                if (!Modifier.isPublic(m.getModifiers()) || m.isSynthetic() || m.isBridge()) continue;
                String n = m.getName();
                if (m.isAnnotationPresent(Deprecated.class) || m.getDeclaringClass() == Object.class) continue;
                boolean isStatic = Modifier.isStatic(m.getModifiers());
                if (n.startsWith("set") && n.length() > 3 && Character.isUpperCase(n.charAt(3))) {
                    String p = Character.toLowerCase(n.charAt(3)) + n.substring(4);
                    if (!isStatic && m.getParameterCount() == 1) lines.add("W " + p + " " + m.getParameterTypes()[0].getSimpleName());
                    if (isStatic && m.getParameterCount() == 2 && javafx.scene.Node.class.isAssignableFrom(m.getParameterTypes()[0])) lines.add("S " + p + " " + m.getParameterTypes()[1].getSimpleName());
                } else if (!isStatic && n.startsWith("get") && n.length() > 3 && m.getParameterCount() == 0
                        && (javafx.collections.ObservableList.class.isAssignableFrom(m.getReturnType()) || javafx.collections.ObservableMap.class.isAssignableFrom(m.getReturnType()))) {
                    lines.add("L " + Character.toLowerCase(n.charAt(3)) + n.substring(4) + " " + m.getReturnType().getSimpleName());
                }
            }
            for (String line : lines) System.out.println(name + " " + line);
        }
    }
}
