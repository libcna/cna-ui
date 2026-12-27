// SPDX-License-Identifier: MIT
// JavaFX 21: the selected toggle of a ToggleGroup and the selected state of its buttons through fire(), setSelected, selectToggle
// with outsiders, buttons leaving and joining groups.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ToggleGroupLab extends Application {
    static ToggleGroup g;
    static ToggleButton t1, t2;
    static RadioButton r1, r2;
    static StringBuilder events = new StringBuilder();

    static String name(Toggle t) { return t == null ? "null" : ((Labeled) t).getText(); }

    static void s(String what, Runnable r) {
        events.setLength(0);
        try {
            r.run();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        System.out.println(what + " -> group " + name(g.getSelectedToggle()) + ", t1 " + t1.isSelected() + " t2 " + t2.isSelected() + " r1 " + r1.isSelected() + " r2 " + r2.isSelected()
                + ", toggles " + g.getToggles().stream().map(ToggleGroupLab::name).toList() + ", events" + events);
    }

    @Override
    public void start(Stage stage) {
        g = new ToggleGroup();
        g.selectedToggleProperty().addListener((o, a, b) -> events.append(" ").append(name(a)).append("->").append(name(b)));
        t1 = new ToggleButton("t1");
        t2 = new ToggleButton("t2");
        r1 = new RadioButton("r1");
        r2 = new RadioButton("r2");
        for (Toggle t : new Toggle[]{t1, t2, r1, r2}) t.setToggleGroup(g);
        stage.setScene(new Scene(new VBox(t1, t2, r1, r2), 300, 200));
        stage.show();
        Platform.runLater(() -> {
            s("made", () -> {});
            s("t1.fire()", () -> t1.fire());
            s("t1.fire() again", () -> t1.fire());
            s("r1.fire()", () -> r1.fire());
            s("r1.fire() again", () -> r1.fire());
            s("t2.setSelected(true)", () -> t2.setSelected(true));
            s("t2.setSelected(false)", () -> t2.setSelected(false));
            s("r2.setSelected(true), r1.setSelected(true)", () -> { r2.setSelected(true); r1.setSelected(true); });
            ToggleButton outsider = new ToggleButton("out");
            s("selectToggle(outsider)", () -> g.selectToggle(outsider));
            s("outsider selected?", () -> events.append(" ").append(outsider.isSelected()).append(" ").append(outsider.getToggleGroup() == g));
            s("r1.setToggleGroup(null)", () -> r1.setToggleGroup(null));
            s("r2.fire(), remove r2 from the toggles", () -> { r2.fire(); g.getToggles().remove(r2); });
            s("r2 group?", () -> events.append(" ").append(r2.getToggleGroup() == null ? "null" : "g").append(" ").append(r2.isSelected()));
            s("add r1 to the toggles, selected", () -> { r1.setSelected(true); g.getToggles().add(r1); });
            s("t1 to another group", () -> { t1.setSelected(true); t1.setToggleGroup(new ToggleGroup()); });
            s("selectToggle(null)", () -> g.selectToggle(null));
            Platform.exit();
        });
    }
}
