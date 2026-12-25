// SPDX-License-Identifier: MIT
// What Stage.sizeToScene() does in JavaFX 21 with a scene made with a size, with a width only, and without one:
// the size of the scene after show(), after the window is made larger, and after sizeToScene().
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class SizeToSceneLab extends Application {
    @Override
    public void start(Stage stage) {
        double[][] sizes = {{200, 50}, {200, -1}, {-1, -1}};
        for (double[] s : sizes) {
            Stage st = new Stage();
            Scene scene = new Scene(new Group(new Rectangle(100, 40)), s[0], s[1]);
            st.setScene(scene);
            st.show();
            String shown = scene.getWidth() + "x" + scene.getHeight();
            st.setWidth(st.getWidth() + 100);
            st.setHeight(st.getHeight() + 100);
            String larger = scene.getWidth() + "x" + scene.getHeight();
            st.sizeToScene();
            System.out.println("Scene(group of 100x40, " + s[0] + ", " + s[1] + "): shown " + shown + ", made larger " + larger + ", sizeToScene " + scene.getWidth() + "x" + scene.getHeight());
            st.close();
        }
        Platform.exit();
    }
}
