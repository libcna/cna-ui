// SPDX-License-Identifier: MIT
// JavaFX counterpart of ../../main.cpp: it loads the same Contacts.fxml, contacts.css and contacts.properties.
package contacts;
import javafx.beans.property.*;
public class Contact {
    private final StringProperty name = new SimpleStringProperty(this, "name"), email = new SimpleStringProperty(this, "email");
    private final IntegerProperty age = new SimpleIntegerProperty(this, "age");
    public Contact(String n, String e, int a) { name.set(n); email.set(e); age.set(a); }
    public StringProperty nameProperty() { return name; }
    public StringProperty emailProperty() { return email; }
    public IntegerProperty ageProperty() { return age; }
}
