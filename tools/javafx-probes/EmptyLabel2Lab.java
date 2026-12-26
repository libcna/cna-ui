// SPDX-License-Identifier: MIT
// The preferred size of labels whose text is empty in JavaFX 21: alone, with a graphic of 10 by 10, with a graphic of
// nothing, and with the graphic only (contentDisplay GRAPHIC_ONLY), beside the same with a text. Also a button and a
// check box with an empty text. The font is DejaVu Sans 13, as in CNAUI's comparisons.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.CheckBox;
import javafx.scene.control.ContentDisplay;
import javafx.scene.control.Label;
import javafx.scene.control.Labeled;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.text.Font;
import javafx.stage.Stage;

public class EmptyLabel2Lab extends Application {
    static Region box(double size) {
        Region r = new Region();
        r.setPrefSize(size, size);
        r.setMinSize(size, size);
        r.setMaxSize(size, size);
        return r;
    }

    @Override
    public void start(Stage stage) {
        Font font = Font.loadFont(new java.io.File(System.getProperty("cnaui.font", "../../third_party/dejavu/DejaVuSans.ttf")).toURI().toString(), 13);
        Labeled[] all = {new Label(""), new Label("A"), new Label("", box(10)), new Label("A", box(10)), new Label("", box(0)), new Label("", box(10)),
                new Button(""), new Button("A"), new CheckBox(""), new CheckBox("A")};
        all[5].setContentDisplay(ContentDisplay.GRAPHIC_ONLY);
        String[] names = {"label empty", "label A", "label empty + 10", "label A + 10", "label empty + 0", "label graphic only 10", "button empty", "button A",
                "check empty", "check A"};
        VBox root = new VBox(all);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(root));
        stage.show();
        Platform.runLater(() -> {
            System.out.println(font);
            for (int i = 0; i < all.length; i++)
                System.out.println(names[i] + ": " + all[i].prefWidth(-1) + "x" + all[i].prefHeight(-1) + " min " + all[i].minWidth(-1) + "x" + all[i].minHeight(-1));
            Platform.exit();
        });
    }
}
