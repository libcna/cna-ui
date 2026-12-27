// SPDX-License-Identifier: MIT
// JavaFX 21: the layout bounds and baseline offset of Text nodes with wrapping widths, line spacing, alignment, bounds types, tabs,
// newlines and empty text, in the default font.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Scene;
import javafx.scene.layout.Pane;
import javafx.scene.text.Text;
import javafx.scene.text.TextAlignment;
import javafx.scene.text.TextBoundsType;
import javafx.stage.Stage;
import java.util.function.Consumer;

public class TextLayoutLab extends Application {
    static Pane root = new Pane();

    static void m(String what, String content, Consumer<Text> setup) {
        Text t = new Text(content);
        setup.accept(t);
        root.getChildren().setAll(t);
        root.applyCss();
        Bounds b = t.getLayoutBounds();
        System.out.println(String.format("%s -> x %.2f y %.2f w %.2f h %.2f, baseline %.2f", what, b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight(), t.getBaselineOffset()));
    }

    @Override
    public void start(Stage stage) {
        stage.setScene(new Scene(root, 400, 300));
        stage.show();
        Platform.runLater(() -> {
            m("plain 'a b c'", "a b c", t -> {});
            m("empty", "", t -> {});
            m("'abc' and a newline", "abc\n", t -> {});
            m("two lines", "abc\ndefgh", t -> {});
            m("two lines, lineSpacing 5", "abc\ndefgh", t -> t.setLineSpacing(5));
            m("long, wrappingWidth 60", "the quick brown fox jumps", t -> t.setWrappingWidth(60));
            m("long, wrappingWidth 60, CENTER", "the quick brown fox jumps", t -> { t.setWrappingWidth(60); t.setTextAlignment(TextAlignment.CENTER); });
            m("short, wrappingWidth 200, RIGHT", "abc", t -> { t.setWrappingWidth(200); t.setTextAlignment(TextAlignment.RIGHT); });
            m("one long word, wrappingWidth 30", "abcdefghijkl", t -> t.setWrappingWidth(30));
            m("'ace' VISUAL", "ace", t -> t.setBoundsType(TextBoundsType.VISUAL));
            m("'Ag' VISUAL", "Ag", t -> t.setBoundsType(TextBoundsType.VISUAL));
            m("'Ag' LOGICAL_VERTICAL_CENTER", "Ag", t -> t.setBoundsType(TextBoundsType.LOGICAL_VERTICAL_CENTER));
            m("'a\\tb' tab 8", "a\tb", t -> {});
            m("'a\\tb' tab 2", "a\tb", t -> t.setTabSize(2));
            m("'  x  ' spaces", "  x  ", t -> {});
            m("'  x  ' spaces, wrappingWidth 100", "  x  ", t -> t.setWrappingWidth(100));
            Platform.exit();
        });
    }
}
