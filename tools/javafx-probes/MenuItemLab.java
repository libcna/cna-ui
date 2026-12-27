// SPDX-License-Identifier: MIT
// JavaFX 21: selection, actions and parents of menu items: radio items in a toggle group, check items, disabled items and menus,
// and items moved between menus.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class MenuItemLab extends Application {
    static StringBuilder log = new StringBuilder();
    static RadioMenuItem r1, r2, r3;
    static CheckMenuItem chk;
    static MenuItem plain;
    static Menu m1, m2;
    static ToggleGroup g;

    static void s(String what, Runnable r) {
        log.setLength(0);
        try {
            r.run();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        Toggle sel = g.getSelectedToggle();
        System.out.println(what + " -> r1 " + r1.isSelected() + " r2 " + r2.isSelected() + " r3 " + r3.isSelected() + ", group " + (sel == null ? "null" : ((MenuItem) sel).getText())
                + ", check " + chk.isSelected() + ", plain in " + (plain.getParentMenu() == null ? "null" : plain.getParentMenu().getText()) + ", actions" + log);
    }

    @Override
    public void start(Stage stage) {
        g = new ToggleGroup();
        r1 = new RadioMenuItem("r1");
        r2 = new RadioMenuItem("r2");
        r3 = new RadioMenuItem("r3");
        r1.setToggleGroup(g);
        r2.setToggleGroup(g);
        chk = new CheckMenuItem("check");
        plain = new MenuItem("plain");
        for (MenuItem i : new MenuItem[]{r1, r2, r3, chk, plain}) i.setOnAction(e -> log.append(" ").append(((MenuItem) e.getSource()).getText()));
        m1 = new Menu("m1", null, r1, r2, r3, chk, plain);
        m2 = new Menu("m2");
        MenuBar bar = new MenuBar(m1, m2);
        stage.setScene(new Scene(new VBox(bar), 300, 200));
        stage.show();
        Platform.runLater(() -> {
            s("made", () -> {});
            s("r1.fire()", () -> r1.fire());
            s("r2.fire()", () -> r2.fire());
            s("r2.fire() again", () -> r2.fire());
            s("r3.fire(), no group", () -> r3.fire());
            s("r3.fire() again", () -> r3.fire());
            s("r1.setSelected(true)", () -> r1.setSelected(true));
            s("g.selectToggle(null)", () -> g.selectToggle(null));
            s("chk.fire() twice", () -> { chk.fire(); chk.fire(); });
            s("chk.fire()", () -> chk.fire());
            s("plain disabled, fire()", () -> { plain.setDisable(true); plain.fire(); });
            s("r2 disabled, fire()", () -> { r2.setDisable(true); r2.fire(); });
            s("m1 disabled, r1.fire(), chk.fire()", () -> { m1.setDisable(true); r1.fire(); chk.fire(); });
            s("m1 enabled, plain moved to m2", () -> { m1.setDisable(false); m2.getItems().add(plain); });
            s("m1 items has plain?", () -> log.append(" ").append(m1.getItems().contains(plain)));
            s("r2 to another group, r2.fire()", () -> { r2.setDisable(false); r2.setToggleGroup(new ToggleGroup()); r2.fire(); });
            Platform.exit();
        });
    }
}
