// SPDX-License-Identifier: MIT
// JavaFX 21: the expanded pane of an Accordion through expanding, collapsing, adding and removing panes; and the current page of a
// Pagination as its page count changes.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import java.util.function.Consumer;

public class AccordionPagingLab extends Application {
    static Accordion acc;
    static TitledPane a, b, c;

    static void step(String what, Runnable r) {
        try {
            r.run();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        TitledPane e = acc.getExpandedPane();
        System.out.println(what + " -> expanded " + (e == null ? "null" : e.getText()) + ", a " + a.isExpanded() + " b " + b.isExpanded() + " c " + c.isExpanded());
    }

    static Pagination pages;

    static void page(String what, Runnable r) {
        try {
            r.run();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        System.out.println(what + " -> count " + pages.getPageCount() + ", current " + pages.getCurrentPageIndex() + ", max indicators " + pages.getMaxPageIndicatorCount());
    }

    @Override
    public void start(Stage stage) {
        a = new TitledPane("a", new Label("A"));
        b = new TitledPane("b", new Label("B"));
        c = new TitledPane("c", new Label("C"));
        a.setExpanded(true);
        b.setExpanded(true);
        acc = new Accordion(a, b);
        pages = new Pagination(5, 2);
        stage.setScene(new Scene(new VBox(acc, pages), 400, 500));
        stage.show();
        Platform.runLater(() -> {
            step("made with a and b expanded", () -> {});
            step("b.setExpanded(true)", () -> b.setExpanded(true));
            step("a.setExpanded(true)", () -> a.setExpanded(true));
            step("a.setExpanded(false)", () -> a.setExpanded(false));
            step("setExpandedPane(b)", () -> acc.setExpandedPane(b));
            step("setExpandedPane(c), c not in it", () -> acc.setExpandedPane(c));
            step("add c expanded", () -> { c.setExpanded(true); acc.getPanes().add(c); });
            step("remove c", () -> acc.getPanes().remove(c));
            step("setExpandedPane(null)", () -> acc.setExpandedPane(null));
            step("b.setExpanded(true), remove b", () -> { b.setExpanded(true); acc.getPanes().remove(b); });
            step("add b back, setExpandedPane(b)", () -> { acc.getPanes().add(b); acc.setExpandedPane(b); });
            step("setExpandedPane(a)", () -> acc.setExpandedPane(a));
            step("setExpandedPane(null)", () -> acc.setExpandedPane(null));
            step("setExpandedPane(b), b.setExpanded(false)", () -> { acc.setExpandedPane(b); b.setExpanded(false); });
            page("made (5, 2)", () -> {});
            page("setCurrentPageIndex(4)", () -> pages.setCurrentPageIndex(4));
            page("setCurrentPageIndex(9)", () -> pages.setCurrentPageIndex(9));
            page("setCurrentPageIndex(-3)", () -> pages.setCurrentPageIndex(-3));
            page("setCurrentPageIndex(3), setPageCount(2)", () -> { pages.setCurrentPageIndex(3); pages.setPageCount(2); });
            page("setPageCount(0)", () -> pages.setPageCount(0));
            page("setPageCount(-4)", () -> pages.setPageCount(-4));
            page("setPageCount(INDETERMINATE), setCurrentPageIndex(50)", () -> { pages.setPageCount(Pagination.INDETERMINATE); pages.setCurrentPageIndex(50); });
            page("setMaxPageIndicatorCount(0)", () -> pages.setMaxPageIndicatorCount(0));
            page("setMaxPageIndicatorCount(30)", () -> pages.setMaxPageIndicatorCount(30));
            Platform.exit();
        });
    }
}
