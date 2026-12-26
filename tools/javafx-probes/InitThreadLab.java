// SPDX-License-Identifier: MIT
// On which thread JavaFX 21 calls the constructor of an Application, init(), start() and stop(); whether init() may make
// nodes and stages; and whether start() waits for init() to end.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.stage.Stage;

public class InitThreadLab extends Application {
    static String where() {
        return Thread.currentThread().getName() + " fx=" + Platform.isFxApplicationThread();
    }

    public InitThreadLab() {
        System.out.println("constructor: " + where());
    }

    @Override
    public void init() throws Exception {
        System.out.println("init: " + where());
        try {
            Label label = new Label("made in init");
            System.out.println("init made a label: " + label.getText());
        } catch (Throwable t) {
            System.out.println("init could not make a label: " + t);
        }
        try {
            new Stage();
            System.out.println("init made a stage");
        } catch (Throwable t) {
            System.out.println("init could not make a stage: " + t);
        }
        Thread.sleep(300);
        System.out.println("init ends");
    }

    @Override
    public void start(Stage stage) {
        System.out.println("start: " + where());
        stage.setScene(new Scene(new Label("x"), 100, 50));
        stage.show();
        Platform.runLater(Platform::exit);
    }

    @Override
    public void stop() {
        System.out.println("stop: " + where());
    }
}
