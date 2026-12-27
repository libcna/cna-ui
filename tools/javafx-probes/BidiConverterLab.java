// SPDX-License-Identifier: MIT
// JavaFX 21: a StringProperty bound both ways to an IntegerProperty through an IntegerStringConverter: values each way, text the
// converter cannot read, null, unbinding, and a second binding.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.binding.Bindings;
import javafx.beans.property.*;
import javafx.stage.Stage;
import javafx.util.converter.IntegerStringConverter;
import javafx.util.converter.NumberStringConverter;

public class BidiConverterLab extends Application {
    static StringProperty text = new SimpleStringProperty("start");
    static ObjectProperty<Integer> number = new SimpleObjectProperty<>(7);
    static StringBuilder events = new StringBuilder();

    static void s(String what, Runnable r) {
        events.setLength(0);
        try {
            r.run();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage() + "; text " + text.get() + ", number " + number.get() + ", events" + events);
            return;
        }
        System.out.println(what + " -> text " + text.get() + ", number " + number.get() + ", events" + events);
    }

    @Override
    public void start(Stage stage) {
        text.addListener((o, a, b) -> events.append(" text ").append(a).append("->").append(b));
        number.addListener((o, a, b) -> events.append(" number ").append(a).append("->").append(b));
        IntegerStringConverter conv = new IntegerStringConverter();
        s("bind text to number", () -> Bindings.bindBidirectional(text, number, conv));
        s("number = 42", () -> number.set(42));
        s("text = 13", () -> text.set("13"));
        s("text = abc", () -> text.set("abc"));
        s("text = empty", () -> text.set(""));
        s("number = 5", () -> number.set(5));
        s("number = null", () -> number.set(null));
        s("text = \" 8 \"", () -> text.set(" 8 "));
        s("unbind, number = 99", () -> { Bindings.unbindBidirectional(text, number); number.set(99); });
        s("text = 1 after unbinding", () -> text.set("1"));
        DoubleProperty d = new SimpleDoubleProperty(1234.5);
        StringProperty t2 = new SimpleStringProperty("x");
        Bindings.bindBidirectional(t2, d, new NumberStringConverter());
        System.out.println("NumberStringConverter: bound -> text " + t2.get());
        t2.set("2,500.75");
        System.out.println("NumberStringConverter: text 2,500.75 -> number " + d.get());
        try {
            t2.set("nope");
        } catch (Exception e) {
            System.out.println("NumberStringConverter: text nope -> " + e.getClass().getSimpleName());
        }
        System.out.println("NumberStringConverter: after nope -> text " + t2.get() + ", number " + d.get());
        Platform.exit();
    }
}
