// SPDX-License-Identifier: MIT
// The size of an ImageView without an image in JavaFX 21, with and without fit sizes and preserveRatio (the book's
// ImageDragAndDrop), and of one with an image that is not loaded.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.image.ImageView;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class EmptyImageViewLab extends Application {
    static ImageView view(double fw, double fh, boolean ratio) {
        ImageView v = new ImageView();
        v.setFitWidth(fw);
        v.setFitHeight(fh);
        v.setPreserveRatio(ratio);
        return v;
    }

    @Override
    public void start(Stage stage) {
        ImageView[] views = {new ImageView(), view(300, 300, true), view(300, 300, false), view(300, 0, true), view(0, 200, true), view(300, 0, false), view(120, 80, true)};
        VBox root = new VBox(views);
        stage.setScene(new Scene(root));
        stage.show();
        String[] names = {"no fit", "fit 300x300 ratio", "fit 300x300", "fit width 300 ratio", "fit height 200 ratio", "fit width 300", "fit 120x80 ratio"};
        for (int i = 0; i < views.length; ++i)
            System.out.println(names[i] + ": layoutBounds " + views[i].getLayoutBounds().getWidth() + "x" + views[i].getLayoutBounds().getHeight() + " pref " + views[i].prefWidth(-1) + "x"
                + views[i].prefHeight(-1) + " at " + views[i].getLayoutX() + "," + views[i].getLayoutY());
        Platform.exit();
    }
}
