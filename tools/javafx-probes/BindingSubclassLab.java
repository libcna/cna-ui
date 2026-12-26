// SPDX-License-Identifier: MIT
// A binding of one's own in JavaFX 21, as Ensemble8's String Binding sample makes it: a subclass of StringBinding that
// calls bind() and overrides computeValue(). When it computes, when onInvalidating() is called, what its listeners hear,
// what unbind() and dispose() do, and what toString() and isValid() tell.

import javafx.application.Platform;
import javafx.beans.binding.StringBinding;
import javafx.beans.property.SimpleStringProperty;
import javafx.beans.property.StringProperty;

public class BindingSubclassLab {
    static StringBuilder log = new StringBuilder();

    static class Own extends StringBinding {
        final StringProperty source;
        int computed, invalidating;

        Own(StringProperty source, StringProperty other) {
            this.source = source;
            bind(source, other);
        }

        void forget(StringProperty p) {
            unbind(p);
        }

        @Override
        protected String computeValue() {
            ++computed;
            return "<" + source.get() + ">";
        }

        @Override
        protected void onInvalidating() {
            ++invalidating;
        }

        String state() {
            return "computed " + computed + " invalidating " + invalidating + " valid " + isValid() + " " + this;
        }
    }

    public static void main(String[] args) {
        StringProperty a = new SimpleStringProperty("a"), b = new SimpleStringProperty("x");
        Own own = new Own(a, b);
        System.out.println("new: " + own.state() + " dependencies " + own.getDependencies());
        own.addListener(o -> log.append("invalidated "));
        System.out.println("after listener: " + own.state());
        System.out.println("get " + own.get() + ": " + own.state());
        a.set("b");
        System.out.println("a=b: " + own.state() + " heard " + log);
        a.set("c");
        System.out.println("a=c while invalid: " + own.state() + " heard " + log);
        System.out.println("get " + own.get() + ": " + own.state());
        b.set("y");
        System.out.println("b=y: " + own.state() + " heard " + log);
        System.out.println("get " + own.get() + ": " + own.state());
        own.forget(a);
        a.set("d");
        System.out.println("unbind a, a=d: " + own.state() + " heard " + log);
        System.out.println("get " + own.get() + ": " + own.state());
        b.set("w");
        System.out.println("after unbind a, b=w: " + own.state() + " heard " + log);
        System.out.println("get " + own.get() + ": " + own.state());
        StringProperty c = new SimpleStringProperty("c"), d = new SimpleStringProperty("d");
        Own second = new Own(c, d);
        second.get();
        second.dispose();
        d.set("e");
        System.out.println("second: dispose, d=e: " + second.state());
        own.dispose();
        b.set("z");
        System.out.println("dispose, b=z: " + own.state() + " heard " + log);
        System.out.println("get " + own.get() + ": " + own.state());
        own.invalidate();
        System.out.println("invalidate(): " + own.state() + " heard " + log);
        own.invalidate();
        System.out.println("invalidate() again: " + own.state() + " heard " + log);
        StringProperty target = new SimpleStringProperty();
        target.bind(own);
        System.out.println("bound property: " + target.get() + " " + own.state());
        Platform.exit();
    }
}
