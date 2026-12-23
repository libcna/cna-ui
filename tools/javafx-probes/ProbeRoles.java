import java.util.*;
import java.util.jar.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.stage.Stage;

public class ProbeRoles extends Application {
    @Override
    public void start(Stage stage) throws Exception {
        Map<String, List<String>> byRole = new TreeMap<>();
        for (String jar : new String[] {"javafx-controls-21.0.5-linux.jar", "javafx-graphics-21.0.5-linux.jar"}) {
            try (JarFile file = new JarFile(System.getProperty("user.home") + "/deps/openjfx-21.0.5/" + jar)) {
                for (JarEntry entry : Collections.list(file.entries())) {
                    String name = entry.getName();
                    if (!name.startsWith("javafx/scene/") || !name.endsWith(".class") || name.contains("$") || name.contains("/skin/"))
                        continue;
                    try {
                        Class<?> type = Class.forName(name.substring(0, name.length() - 6).replace('/', '.'));
                        if (!Node.class.isAssignableFrom(type) || java.lang.reflect.Modifier.isAbstract(type.getModifiers()))
                            continue;
                        Node node = (Node) type.getConstructor().newInstance();
                        byRole.computeIfAbsent(String.valueOf(node.getAccessibleRole()), k -> new ArrayList<>()).add(type.getSimpleName());
                    } catch (Throwable ignored) {
                    }
                }
            }
        }
        byRole.forEach((role, names) -> System.out.println(role + ": " + String.join(" ", names)));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
