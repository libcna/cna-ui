import javafx.application.*; import javafx.beans.property.*; import javafx.collections.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.stage.*;
public class ProbeCellStyle extends Application {
  public void start(Stage stage) {
    TableView<String> t=new TableView<>(FXCollections.observableArrayList("a","b"));
    TableColumn<String,String> c=new TableColumn<>("C"); c.setCellValueFactory(d->new SimpleStringProperty(d.getValue()));
    c.setStyle("-fx-alignment: center-right; -fx-text-fill: blue;");
    final TableCell<String,String>[] cells=new TableCell[2];
    c.setCellFactory(col->new TableCell<>(){ protected void updateItem(String item, boolean empty){ super.updateItem(item,empty); setText(item); if("a".equals(item)){ setStyle("-fx-text-fill: red;"); cells[0]=this;} else if("b".equals(item)){cells[1]=this;} }});
    t.getColumns().add(c); stage.setScene(new Scene(t,300,200)); stage.show();
    Platform.runLater(()->{ for(TableCell<String,String> x:cells) System.out.println("style='"+x.getStyle()+"' bound="+x.styleProperty().isBound()+" align="+x.getAlignment()+" fill="+x.getTextFill());
      c.setStyle("-fx-alignment: center;");
      Platform.runLater(()->{ t.applyCss(); t.layout(); for(TableCell<String,String> x:cells) System.out.println("style='"+x.getStyle()+"' align="+x.getAlignment()+" fill="+x.getTextFill()); Platform.exit();});});
  }
  public static void main(String[] a){launch(a);}
}
