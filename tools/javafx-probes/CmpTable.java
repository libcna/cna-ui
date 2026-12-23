import javafx.application.*; import javafx.beans.property.*; import javafx.collections.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.stage.*;
public class CmpTable extends Application {
  public void start(Stage stage) {
    TableView<String[]> table=new TableView<>();
    for(int c=0;c<4;c++){final int k=c; TableColumn<String[],String> col=new TableColumn<>("Column "+c); col.setCellValueFactory(d->new SimpleStringProperty(d.getValue()[k])); table.getColumns().add(col);}
    ObservableList<String[]> rows=FXCollections.observableArrayList();
    for(int r=0;r<200;r++){String[] s=new String[4]; for(int c=0;c<4;c++)s[c]="Item "+r+"/"+c; rows.add(s);}
    table.setItems(rows);
    stage.setScene(new Scene(new VBox(table,new TextField("text"),new Button("Button")),640,480)); stage.show();
  }
  public static void main(String[] a){launch(a);}
}
