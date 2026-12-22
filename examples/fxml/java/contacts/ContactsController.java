// SPDX-License-Identifier: MIT
// JavaFX counterpart of ../../main.cpp: it loads the same Contacts.fxml, contacts.css and contacts.properties.
package contacts;
import javafx.collections.ListChangeListener;
import javafx.fxml.FXML;
import javafx.scene.control.*;
public class ContactsController {
    @FXML private TableView<Contact> table;
    @FXML private TableColumn<Contact, Number> ageColumn;
    @FXML private TextField name, email;
    @FXML private Slider age;
    @FXML private Label count;
    @FXML private void initialize() {
        table.getItems().addListener((ListChangeListener<Contact>) c -> showCount());
        table.getItems().addAll(new Contact("Grace Hopper", "grace@example.org", 85), new Contact("Alan Turing", "alan@example.org", 41));
        showCount();
    }
    @FXML private void add() {
        if (name.getText().isEmpty() || email.getText().isEmpty()) return;
        table.getItems().add(new Contact(name.getText(), email.getText(), (int) age.getValue()));
        name.clear(); email.clear(); name.requestFocus();
    }
    private void showCount() { count.setText(Integer.toString(table.getItems().size())); }
}
