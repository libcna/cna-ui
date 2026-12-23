import javafx.application.Application;
import javafx.application.Platform;
import javafx.event.Event;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.layout.StackPane;
import javafx.stage.*;

/** The events of windows, in their order, and what the windows tell meanwhile. */
public class StageLab extends Application {
    static StringBuilder log = new StringBuilder();
    static void step(String name, Runnable action) {
        log.setLength(0);
        try { action.run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
        System.out.println(name + ": " + (log.length() == 0 ? "nothing" : log.toString().trim()));
    }
    static String kind(Event e) { return e.getEventType().getName().replace("WINDOW_", ""); }
    static void watch(String tag, Window w) {
        w.showingProperty().addListener((o, a, b) -> log.append(tag).append(".showing=").append(b).append(' '));
        w.addEventHandler(WindowEvent.ANY, e -> log.append(tag).append(':').append(kind(e)).append("(showing ").append(w.isShowing()).append(") "));
        w.addEventFilter(WindowEvent.ANY, e -> log.append(tag).append(":filter-").append(kind(e)).append(' '));
        w.setOnShowing(e -> log.append(tag).append(".onShowing "));
        w.setOnShown(e -> log.append(tag).append(".onShown "));
        w.setOnHiding(e -> log.append(tag).append(".onHiding "));
        w.setOnHidden(e -> log.append(tag).append(".onHidden "));
        w.sceneProperty().addListener((o, a, b) -> log.append(tag).append(".scene ").append(a == null ? "null" : "set").append("->").append(b == null ? "null" : "set").append(' '));
    }
    @Override public void start(Stage primary) {
        Platform.setImplicitExit(false);
        watch("primary", primary);
        Scene scene = new Scene(new StackPane(new Button("x")), 200, 100);
        scene.windowProperty().addListener((o, a, b) -> log.append("scene.window ").append(a == null ? "null" : "set").append("->").append(b == null ? "null" : "set").append(' '));
        step("setScene", () -> primary.setScene(scene));
        step("show", () -> primary.show());
        step("show again", () -> primary.show());
        step("windows", () -> log.append(Window.getWindows().size()).append(" showing ").append(primary.isShowing()).append(" owner ").append(primary.getOwner()).append(" modality ").append(primary.getModality()).append(" style ").append(primary.getStyle()).append(" title ").append(primary.getTitle()).append(" resizable ").append(primary.isResizable()).append(" iconified ").append(primary.isIconified()).append(" maximized ").append(primary.isMaximized()).append(" fullscreen ").append(primary.isFullScreen()).append(" top ").append(primary.isAlwaysOnTop()).append(" opacity ").append(primary.getOpacity()));
        step("close request, not consumed", () -> primary.fireEvent(new WindowEvent(primary, WindowEvent.WINDOW_CLOSE_REQUEST)));
        step("still showing", () -> log.append(primary.isShowing()));
        step("close request, consumed", () -> { primary.setOnCloseRequest(e -> { log.append("primary.onCloseRequest "); e.consume(); }); primary.fireEvent(new WindowEvent(primary, WindowEvent.WINDOW_CLOSE_REQUEST)); });
        step("hide", () -> primary.hide());
        step("hide again", () -> primary.hide());
        step("windows", () -> log.append(Window.getWindows().size()));
        step("show after hide", () -> primary.show());
        step("close", () -> primary.close());
        step("scene to null while hidden", () -> primary.setScene(null));
        step("show without a scene", () -> primary.show());
        step("scene while showing", () -> primary.setScene(scene));
        step("another scene", () -> primary.setScene(new Scene(new StackPane(), 50, 50)));
        step("the first scene to another stage", () -> { Stage other = new Stage(); watch("other", other); other.setScene(scene); log.append("| "); other.show(); log.append("| "); primary.setScene(scene); log.append("| other has ").append(other.getScene() == null ? "null" : "a scene").append(' '); other.hide(); });

        Stage child = new Stage();
        watch("child", child);
        step("child with an owner", () -> { child.initOwner(primary); child.setScene(new Scene(new StackPane(), 80, 40)); child.show(); log.append("| windows ").append(Window.getWindows().size()).append(" owner ").append(child.getOwner() == primary); });
        step("hide the owner", () -> primary.hide());
        step("child showing", () -> log.append(child.isShowing()).append(" windows ").append(Window.getWindows().size()));
        step("show the owner again", () -> primary.show());
        step("child showing", () -> log.append(child.isShowing()));
        step("initOwner after show", () -> { child.show(); child.initOwner(null); });
        step("initModality after show", () -> child.initModality(Modality.WINDOW_MODAL));
        step("initStyle after show", () -> child.initStyle(StageStyle.UTILITY));
        step("hide child, init", () -> { child.hide(); child.initModality(Modality.APPLICATION_MODAL); child.initStyle(StageStyle.UNDECORATED); log.append("| ").append(child.getModality()).append(' ').append(child.getStyle()); });
        step("showAndWait from start()", () -> { Stage w = new Stage(); w.setScene(new Scene(new StackPane(), 30, 30)); Platform.runLater(w::hide); w.showAndWait(); log.append("returned showing ").append(w.isShowing()); });
        step("showAndWait of a showing stage", () -> primary.showAndWait());
        step("showAndWait of the primary", () -> { primary.hide(); log.setLength(0); primary.showAndWait(); });
        Popup popup = new Popup();
        watch("popup", popup);
        step("popup", () -> { primary.show(); log.setLength(0); popup.getContent().add(new Button("p")); popup.show(primary); log.append("| windows ").append(Window.getWindows().size()).append(" owner ").append(popup.getOwnerWindow() == primary).append(" autoHide ").append(popup.isAutoHide()).append(" hideOnEscape ").append(popup.isHideOnEscape()).append(" autoFix ").append(popup.isAutoFix()).append(" consume ").append(popup.getConsumeAutoHidingEvents()); });
        step("popup show again", () -> popup.show(primary));
        step("hide the owner of a popup", () -> primary.hide());
        step("popup showing", () -> log.append(popup.isShowing()));
        step("popup without a showing owner", () -> popup.show(primary));
        step("implicit exit", () -> log.append(Platform.isImplicitExit()));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
