// SPDX-License-Identifier: MIT
// The JavaFX original of main.cpp, written for this project: a tree of notes, an editor, a search field, a clock,
// keyboard shortcuts and a question before unsaved changes are lost. See docs/development/porting.md.
import java.time.LocalTime;
import java.time.format.DateTimeFormatter;
import javafx.animation.Animation;
import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.beans.binding.Bindings;
import javafx.beans.property.BooleanProperty;
import javafx.beans.property.SimpleBooleanProperty;
import javafx.geometry.Insets;
import javafx.geometry.Pos;
import javafx.scene.Scene;
import javafx.scene.control.Alert;
import javafx.scene.control.Button;
import javafx.scene.control.ButtonBar;
import javafx.scene.control.ButtonType;
import javafx.scene.control.CheckBox;
import javafx.scene.control.ComboBox;
import javafx.scene.control.Label;
import javafx.scene.control.SplitPane;
import javafx.scene.control.TextArea;
import javafx.scene.control.TextField;
import javafx.scene.control.TextInputDialog;
import javafx.scene.control.ToolBar;
import javafx.scene.control.TreeCell;
import javafx.scene.control.TreeItem;
import javafx.scene.control.TreeView;
import javafx.scene.input.KeyCode;
import javafx.scene.input.KeyCodeCombination;
import javafx.scene.input.KeyCombination;
import javafx.scene.layout.BorderPane;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Priority;
import javafx.scene.layout.Region;
import javafx.scene.text.Font;
import javafx.stage.Stage;
import javafx.util.Duration;

public class Notes extends Application {
    /** A folder has no text; a note has. */
    public static class Entry {
        private final String title;
        private String text;
        private final boolean folder;

        public Entry(String title, String text, boolean folder) {
            this.title = title;
            this.text = text;
            this.folder = folder;
        }
        public String getTitle() { return title; }
        public String getText() { return text; }
        public void setText(String value) { text = value; }
        public boolean isFolder() { return folder; }
    }

    private final TreeView<Entry> tree = new TreeView<>();
    private final TextArea editor = new TextArea();
    private final BooleanProperty changed = new SimpleBooleanProperty(false);
    private TreeItem<Entry> shown;

    private static TreeItem<Entry> item(String title, String text, boolean folder) {
        return new TreeItem<>(new Entry(title, text, folder));
    }

    @Override
    public void start(Stage stage) {
        TreeItem<Entry> root = item("Notes", null, true);
        TreeItem<Entry> work = item("Work", null, true);
        work.getChildren().add(item("Meeting", "Agenda:\n- budget\n- schedule", false));
        work.getChildren().add(item("Ideas", "A port of the user interface.", false));
        TreeItem<Entry> home = item("Home", null, true);
        home.getChildren().add(item("Shopping", "milk, bread, apples", false));
        root.getChildren().add(work);
        root.getChildren().add(home);
        root.setExpanded(true);
        work.setExpanded(true);
        tree.setRoot(root);
        tree.setShowRoot(false);
        tree.setCellFactory(view -> new TreeCell<>() {
            @Override
            protected void updateItem(Entry entry, boolean empty) {
                super.updateItem(entry, empty);
                setText(empty || entry == null ? null : entry.getTitle());
                setStyle(!empty && entry != null && entry.isFolder() ? "-fx-font-weight: bold;" : "");
            }
        });

        // The editor shows the selected note and keeps its text when another one is selected.
        editor.setWrapText(true);
        editor.setPromptText("Select a note");
        editor.setDisable(true);
        tree.getSelectionModel().selectedItemProperty().addListener((observable, old, selected) -> {
            keep();
            shown = selected != null && !selected.getValue().isFolder() ? selected : null;
            editor.setDisable(shown == null);
            editor.setText(shown == null ? "" : shown.getValue().getText());
        });
        editor.textProperty().addListener((observable, old, text) -> {
            if (shown != null && !text.equals(shown.getValue().getText()))
                changed.set(true);
        });

        // Tools: a new note, the size of the letters, and saving.
        Button add = new Button("New note");
        add.setOnAction(event -> {
            TextInputDialog dialog = new TextInputDialog("Untitled");
            dialog.setHeaderText("The title of the note");
            dialog.initOwner(stage);
            dialog.showAndWait().filter(title -> !title.isBlank()).ifPresent(title -> {
                TreeItem<Entry> selected = tree.getSelectionModel().getSelectedItem();
                TreeItem<Entry> folder = selected == null ? root.getChildren().get(0) : selected.getValue().isFolder() ? selected : selected.getParent();
                TreeItem<Entry> created = item(title, "", false);
                folder.getChildren().add(created);
                folder.setExpanded(true);
                tree.getSelectionModel().select(created);
                changed.set(true);
                editor.requestFocus();
            });
        });
        ComboBox<Integer> size = new ComboBox<>();
        size.getItems().addAll(11, 13, 16, 20);
        size.setValue(13);
        editor.fontProperty().bind(Bindings.createObjectBinding(() -> Font.font(size.getValue()), size.valueProperty()));
        CheckBox wrap = new CheckBox("Wrap lines");
        wrap.selectedProperty().bindBidirectional(editor.wrapTextProperty());
        Button save = new Button("Save");
        save.disableProperty().bind(changed.not());
        save.setOnAction(event -> {
            keep();
            changed.set(false);
        });
        TextField search = new TextField();
        search.setPromptText("Find in the note");
        search.setOnAction(event -> {
            int at = editor.getText().toLowerCase().indexOf(search.getText().toLowerCase(), editor.getCaretPosition());
            if (at < 0)
                at = editor.getText().toLowerCase().indexOf(search.getText().toLowerCase());
            if (at >= 0 && !search.getText().isEmpty()) {
                editor.selectRange(at, at + search.getText().length());
                editor.requestFocus();
            }
        });
        Region spring = new Region();
        HBox.setHgrow(spring, Priority.ALWAYS);
        ToolBar tools = new ToolBar(add, save, new Label("Size:"), size, wrap, spring, search);

        // The status line counts words and shows the time.
        Label words = new Label();
        words.textProperty().bind(Bindings.createStringBinding(() -> {
            String text = editor.getText().trim();
            return (text.isEmpty() ? 0 : text.split("\\s+").length) + " words, " + editor.getText().length() + " characters";
        }, editor.textProperty()));
        Label state = new Label();
        state.textProperty().bind(Bindings.when(changed).then("Changed").otherwise("Saved"));
        state.textFillProperty().bind(Bindings.when(changed).then(javafx.scene.paint.Color.FIREBRICK).otherwise(javafx.scene.paint.Color.GRAY));
        Label clock = new Label();
        DateTimeFormatter format = DateTimeFormatter.ofPattern("HH:mm");
        Timeline ticking = new Timeline(new KeyFrame(Duration.ZERO, event -> clock.setText(LocalTime.now().format(format))), new KeyFrame(Duration.seconds(1)));
        ticking.setCycleCount(Animation.INDEFINITE);
        ticking.play();
        Region gap = new Region();
        HBox.setHgrow(gap, Priority.ALWAYS);
        HBox status = new HBox(12, words, state, gap, clock);
        status.setPadding(new Insets(3, 8, 3, 8));
        status.setAlignment(Pos.CENTER_LEFT);

        SplitPane split = new SplitPane(tree, editor);
        split.setDividerPositions(0.3);
        BorderPane pane = new BorderPane(split, tools, null, status, null);
        Scene scene = new Scene(pane, 760, 440);
        scene.getAccelerators().put(new KeyCodeCombination(KeyCode.S, KeyCombination.SHORTCUT_DOWN), save::fire);
        scene.getAccelerators().put(new KeyCodeCombination(KeyCode.F, KeyCombination.SHORTCUT_DOWN), search::requestFocus);

        // Closing with unsaved changes asks first.
        stage.setOnCloseRequest(event -> {
            if (!changed.get())
                return;
            ButtonType discard = new ButtonType("Discard", ButtonBar.ButtonData.NO);
            Alert alert = new Alert(Alert.AlertType.CONFIRMATION, "Save the changes before closing?", ButtonType.YES, discard, ButtonType.CANCEL);
            alert.initOwner(stage);
            ButtonType answer = alert.showAndWait().orElse(ButtonType.CANCEL);
            if (answer == ButtonType.CANCEL)
                event.consume();
            else if (answer == ButtonType.YES)
                save.fire();
        });
        stage.titleProperty().bind(Bindings.when(changed).then("Notes *").otherwise("Notes"));
        stage.setScene(scene);
        stage.show();
        tree.getSelectionModel().select(work.getChildren().get(0));
    }

    /** Puts the text of the editor into the note that is shown. */
    private void keep() {
        if (shown != null)
            shown.getValue().setText(editor.getText());
    }

    public static void main(String[] args) {
        launch(args);
    }
}
