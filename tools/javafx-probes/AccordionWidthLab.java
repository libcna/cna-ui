// SPDX-License-Identifier: MIT
// How wide an Accordion wants to be, against the panes and their content, before and after show(), with and
// without animation, and with a pane expanded or none.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.GridPane;
import javafx.stage.Stage;

public class AccordionWidthLab extends Application {
    static GridPane grid() {
        GridPane grid = new GridPane();
        grid.addRow(0, new Label("First Name:"), new TextField());
        grid.addRow(1, new Label("Last Name:"), new TextField());
        return grid;
    }

    static void report(String when, Accordion a) {
        StringBuilder sb = new StringBuilder(when + ": accordion pref " + a.prefWidth(-1) + "x" + a.prefHeight(-1) + " width " + a.getWidth());
        for (TitledPane p : a.getPanes())
            sb.append("\n  " + p.getText() + " expanded=" + p.isExpanded() + " pref " + p.prefWidth(-1) + "x" + p.prefHeight(-1)
                    + " min " + p.minWidth(-1) + " width " + p.getWidth() + " content pref " + p.getContent().prefWidth(-1)
                    + " content width " + ((GridPane) p.getContent()).getWidth());
        System.out.println(sb);
    }

    @Override
    public void start(Stage stage) {
        for (boolean animated : new boolean[] {true, false})
            for (int expanded : new int[] {-1, 0}) {
                Accordion a = new Accordion();
                TitledPane one = new TitledPane("General", grid()), two = new TitledPane("Address", grid());
                one.setAnimated(animated);
                two.setAnimated(animated);
                a.getPanes().addAll(one, two);
                if (expanded >= 0)
                    a.setExpandedPane(a.getPanes().get(expanded));
                Stage s = new Stage();
                s.setScene(new Scene(a));
                String name = "animated=" + animated + " expanded=" + expanded;
                report(name + " before show", a);
                s.show();
                report(name + " after show", a);
                System.out.println(name + " scene " + s.getScene().getWidth() + "x" + s.getScene().getHeight());
                s.hide();
            }
        TitledPane alone = new TitledPane("General", grid());
        Stage s = new Stage();
        s.setScene(new Scene(alone));
        s.show();
        System.out.println("alone titled pane: pref " + alone.prefWidth(-1) + " scene " + s.getScene().getWidth() + "x" + s.getScene().getHeight()
                + " content pref " + alone.getContent().prefWidth(-1));
        TitledPane collapsed = new TitledPane("General", grid());
        collapsed.setExpanded(false);
        Stage c = new Stage();
        c.setScene(new Scene(collapsed));
        c.show();
        System.out.println("collapsed titled pane: pref " + collapsed.prefWidth(-1) + " scene " + c.getScene().getWidth() + "x" + c.getScene().getHeight());
        // as in the book: a DatePicker in the first pane, and a padded, bordered root
        for (boolean styled : new boolean[] {false, true}) {
            GridPane g = new GridPane();
            Label first = new Label("First Name:");
            DatePicker date = new DatePicker();
            g.addRow(0, first, new TextField());
            g.addRow(1, new Label("DOB:"), date);
            TitledPane general = new TitledPane("General", g);
            Accordion a = new Accordion();
            a.getPanes().addAll(general, new TitledPane("Address", grid()));
            a.setExpandedPane(general);
            if (styled)
                a.setStyle("-fx-padding: 10; -fx-border-style: solid inside; -fx-border-width: 2; -fx-border-insets: 5; -fx-border-radius: 5; -fx-border-color: blue;");
            Stage d = new Stage();
            d.setScene(new Scene(a));
            d.show();
            report("datepicker styled=" + styled, a);
            System.out.println("  scene " + d.getScene().getWidth() + "x" + d.getScene().getHeight() + " grid pref " + g.prefWidth(-1) + " grid width " + g.getWidth()
                    + " label pref " + first.prefWidth(-1) + " width " + first.getWidth() + " date pref " + date.prefWidth(-1) + " width " + date.getWidth()
                    + " accordion insets " + a.getInsets() + " min " + a.minWidth(-1) + "x" + a.minHeight(-1) + " max " + a.maxWidth(-1));
            for (javafx.scene.Node n : g.getChildren())
                System.out.println("    " + n.getClass().getSimpleName() + " x " + n.getLayoutX() + " w " + ((javafx.scene.layout.Region) n).getWidth()
                        + " pref " + ((javafx.scene.layout.Region) n).prefWidth(-1) + " min " + ((javafx.scene.layout.Region) n).minWidth(-1));
            System.out.println("    titled pane padding " + general.getPadding() + " content padding " + ((javafx.scene.layout.Region) g.getParent()).getPadding()
                    + " content parent " + g.getParent().getClass().getSimpleName() + " grid padding " + g.getPadding() + " grid insets " + g.getInsets());
            d.hide();
        }
        Platform.exit();
    }
}
