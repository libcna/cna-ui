import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
public class BarLab extends Application {
    @Override public void start(Stage stage) {
        ScrollBar fresh = new ScrollBar();
        System.out.println("fresh: " + fresh.getVisibleAmount() + " " + fresh.getMin() + " " + fresh.getMax() + " " + fresh.getValue() + " " + fresh.getUnitIncrement() + " " + fresh.getBlockIncrement());
        ScrollBar bar = new ScrollBar(); bar.setPrefWidth(200);
        ScrollBar wide = new ScrollBar(); wide.setPrefWidth(200); wide.setVisibleAmount(50);
        ScrollBar full = new ScrollBar(); full.setPrefWidth(200); full.setVisibleAmount(100);
        ScrollBar over = new ScrollBar(); over.setPrefWidth(200); over.setVisibleAmount(500);
        stage.setScene(new Scene(new VBox(bar, wide, full, over), 300, 200));
        stage.show();
        for (ScrollBar b : new ScrollBar[] {bar, wide, full, over}) {
            b.applyCss(); b.layout();
            var thumb = b.lookup(".thumb"); var track = b.lookup(".track");
            System.out.println("visible " + b.getVisibleAmount() + ": bar " + b.getWidth() + "x" + b.getHeight() + " thumb " + thumb.getBoundsInParent().getMinX() + " " + thumb.getBoundsInParent().getWidth() + "x" + thumb.getBoundsInParent().getHeight() + " track " + track.getBoundsInParent().getMinX() + " " + track.getBoundsInParent().getWidth() + " thumb visible " + thumb.isVisible());
            b.setValue(50); b.layout();
            System.out.println("   at 50: thumb " + thumb.getBoundsInParent().getMinX());
            b.setValue(100); b.layout();
            System.out.println("   at 100: thumb " + thumb.getBoundsInParent().getMinX());
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
