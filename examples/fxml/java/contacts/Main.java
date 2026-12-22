// SPDX-License-Identifier: MIT
// JavaFX counterpart of ../../main.cpp: it loads the same Contacts.fxml, contacts.css and contacts.properties.
package contacts;
import javafx.application.Application;
import javafx.fxml.FXMLLoader;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.stage.Stage;
import java.io.*;
import java.util.*;
public class Main extends Application {
    public void start(Stage stage) throws Exception {
        File folder = new File(getParameters().getRaw().get(0));
        ResourceBundle bundle;
        try (Reader in = new InputStreamReader(new FileInputStream(new File(folder, "contacts.properties")), "UTF-8")) { bundle = new PropertyResourceBundle(in); }
        FXMLLoader loader = new FXMLLoader(new File(folder, "Contacts.fxml").toURI().toURL(), bundle);
        Parent root = loader.load();
        stage.setScene(new Scene(root)); stage.setTitle("Contacts"); stage.show();
    }
    public static void main(String[] a) { launch(a); }
}
