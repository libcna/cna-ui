// SPDX-License-Identifier: MIT
// JavaFX 21: disable and disabled of nodes as parents are disabled, nodes move under disabled parents, and the focus owner is
// disabled; the :disabled pseudo-class and the scene's focus owner after each step.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.css.PseudoClass;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.TextField;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.util.Duration;
import java.util.ArrayList;
import java.util.List;

public class DisabledLab extends Application {
    static VBox outer, inner, other;
    static Button b1, b2;
    static TextField f;
    static Scene scene;

    static String st(Node n, String name) {
        return name + "(" + (n.isDisable() ? "D" : "-") + (n.isDisabled() ? "d" : "-") + (n.getPseudoClassStates().contains(PseudoClass.getPseudoClass("disabled")) ? ":" : "-") + ")";
    }

    static List<Runnable> steps = new ArrayList<>();

    // Each step runs, and is printed 100 ms later, after pulses.
    static void s(String what, Runnable r) {
        steps.add(r);
        steps.add(() -> print(what));
    }

    static void print(String what) {
        Node fo = scene.getFocusOwner();
        String focus = fo == b1 ? "b1" : fo == b2 ? "b2" : fo == f ? "f" : fo == null ? "null" : fo.getClass().getSimpleName();
        System.out.println(what + " -> " + st(outer, "outer") + " " + st(inner, "inner") + " " + st(b1, "b1") + " " + st(b2, "b2") + " " + st(f, "f") + " " + st(other, "other")
                + ", focus " + focus + ", b1 focused " + b1.isFocused());
    }

    @Override
    public void start(Stage stage) {
        b1 = new Button("b1");
        b2 = new Button("b2");
        f = new TextField("f");
        inner = new VBox(b1, b2);
        outer = new VBox(inner, f);
        other = new VBox();
        scene = new Scene(new VBox(outer, other), 300, 300);
        stage.setScene(scene);
        stage.show();
        {
            s("made, b1 focused", () -> b1.requestFocus());
            s("inner disabled", () -> inner.setDisable(true));
            s("b1.requestFocus() while disabled", () -> b1.requestFocus());
            s("inner enabled, b1 focused, b1 disabled", () -> { inner.setDisable(false); b1.requestFocus(); b1.setDisable(true); });
            s("b1 enabled", () -> b1.setDisable(false));
            s("other disabled, b2 moved there", () -> { other.setDisable(true); other.getChildren().add(b2); });
            s("b2 moved back to inner", () -> inner.getChildren().add(b2));
            s("outer disabled, f focused before", () -> { f.requestFocus(); outer.setDisable(true); });
            s("b1 disabled too, outer enabled", () -> { b1.setDisable(true); outer.setDisable(false); });
            s("b1 enabled, b1 removed from inner", () -> { b1.setDisable(false); outer.setDisable(true); inner.getChildren().remove(b1); });
            steps.add(Platform::exit);
        }
        Timeline t = new Timeline();
        for (int i = 0; i < steps.size(); i++) {
            Runnable r = steps.get(i);
            t.getKeyFrames().add(new KeyFrame(Duration.millis(300 + 100 * i), e -> r.run()));
        }
        t.play();
    }
}
