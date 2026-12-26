// SPDX-License-Identifier: MIT
// JavaFX 21: a ListView of a list with an extractor shows a changed name at once; how often updateItem runs for it; and the change
// that FXCollections.copy reports.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.Observable;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.collections.ObservableList;
import javafx.scene.Scene;
import javafx.scene.control.ListCell;
import javafx.scene.control.ListView;
import javafx.stage.Stage;
import java.util.List;

public class ExtractorCellLab extends Application {
    static int updates = 0;

    @Override
    public void start(Stage stage) {
        ObservableList<SimpleStringProperty> people = FXCollections.observableArrayList(p -> new Observable[] {p});
        people.addAll(new SimpleStringProperty("Ada"), new SimpleStringProperty("Grace"), new SimpleStringProperty("Linus"));
        ListView<SimpleStringProperty> view = new ListView<>(people);
        view.setCellFactory(v -> new ListCell<>() {
            @Override
            protected void updateItem(SimpleStringProperty item, boolean empty) {
                super.updateItem(item, empty);
                updates++;
                setText(empty || item == null ? null : item.get());
            }
        });
        stage.setScene(new Scene(view, 200, 150));
        stage.show();
        Platform.runLater(() -> {
            int before = updates;
            people.get(1).set("Barbara");
            view.applyCss();
            view.layout();
            String shown = view.lookupAll(".list-cell").stream().map(n -> ((ListCell<?>) n).getText()).filter(t -> t != null).sorted().toList().toString();
            System.out.println("after renaming Grace: cells show " + shown + ", updateItem ran " + (updates - before) + " times");

            ObservableList<String> words = FXCollections.observableArrayList("alpha", "bravo", "charlie", "delta");
            words.addListener((ListChangeListener<String>) c -> {
                while (c.next())
                    System.out.println("copy: from " + c.getFrom() + " to " + c.getTo() + " removed " + c.getRemoved() + " added " + c.getAddedSubList() + (c.wasReplaced() ? " replaced" : ""));
            });
            FXCollections.copy(words, List.of("alpha", "beta"));
            System.out.println("words " + words);
            Platform.exit();
        });
    }
}
