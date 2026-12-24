// SPDX-License-Identifier: MIT
// When the field of a DatePicker gets the padding of its style: at show(), after the next pulses, and whether the
// window keeps the size it took at show(). The same for a ComboBox that is editable, and a Spinner.
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;
import javafx.util.Duration;
import java.util.Locale;

public class DatePickerFirstPulseLab extends Application {
    DatePicker picker;
    ComboBox<String> combo;
    Spinner<Integer> spinner;
    Stage stage;

    static String n(double v) { return String.format(Locale.US, "%.2f", v); }

    void report(String when) {
        System.out.println(when + ": picker pref " + n(picker.prefWidth(-1)) + " width " + n(picker.getWidth()) + " editor padding " + picker.getEditor().getPadding()
            + " | combo pref " + n(combo.prefWidth(-1)) + " editor padding " + combo.getEditor().getPadding()
            + " | spinner pref " + n(spinner.prefWidth(-1)) + " editor padding " + spinner.getEditor().getPadding()
            + " | scene " + stage.getScene().getWidth() + " window " + stage.getWidth());
    }

    @Override
    public void start(Stage stage) {
        this.stage = stage;
        picker = new DatePicker();
        combo = new ComboBox<>();
        combo.setEditable(true);
        spinner = new Spinner<>(0, 10, 5);
        spinner.setEditable(true);
        stage.setScene(new Scene(new HBox(picker, combo, spinner)));
        stage.show();
        report("after show");
        System.out.println("  at show: picker pref height " + n(picker.prefHeight(-1)) + " editor pref " + n(picker.getEditor().prefWidth(-1)) + " x " + n(picker.getEditor().prefHeight(-1))
            + " arrow-button pref " + n(((javafx.scene.layout.Region) picker.lookup(".arrow-button")).prefWidth(-1)) + " x " + n(((javafx.scene.layout.Region) picker.lookup(".arrow-button")).prefHeight(-1))
            + " padding " + ((javafx.scene.layout.Region) picker.lookup(".arrow-button")).getPadding() + " picker height " + n(picker.getHeight()) + " editor height " + n(picker.getEditor().getHeight()));
        Platform.runLater(() -> {
            report("run later");
            PauseTransition wait = new PauseTransition(Duration.millis(300));
            wait.setOnFinished(e -> {
                report("after 300 ms");
                stage.sizeToScene();
                report("after sizeToScene");
                // one added to the scene that shows
                DatePicker later = new DatePicker();
                ((HBox) stage.getScene().getRoot()).getChildren().add(later);
                Platform.runLater(() -> {
                    System.out.println("added: pref " + n(later.prefWidth(-1)) + " x " + n(later.prefHeight(-1)) + " editor padding " + later.getEditor().getPadding()
                        + " editor pref " + n(later.getEditor().prefWidth(-1)) + " x " + n(later.getEditor().prefHeight(-1)) + " arrow-button pref height "
                        + n(((javafx.scene.layout.Region) later.lookup(".arrow-button")).prefHeight(-1)) + " padding " + ((javafx.scene.layout.Region) later.lookup(".arrow-button")).getPadding());
                    PauseTransition again = new PauseTransition(Duration.millis(300));
                    again.setOnFinished(f -> {
                        System.out.println("added, 300 ms later: pref " + n(later.prefWidth(-1)) + " x " + n(later.prefHeight(-1)) + " editor padding " + later.getEditor().getPadding());
                        Platform.exit();
                    });
                    again.play();
                });
            });
            wait.play();
        });
    }
}
