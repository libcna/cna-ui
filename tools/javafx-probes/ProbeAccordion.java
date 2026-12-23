import javafx.application.*; import javafx.beans.property.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.stage.*;
public class ProbeAccordion extends Application {
  public void start(Stage stage) {
    TitledPane a=new TitledPane("A", new Label("content")), b=new TitledPane("B", new Label("content"));
    System.out.println("alone expanded "+a.isExpanded());
    Accordion acc=new Accordion(a,b); System.out.println("in accordion at once: "+a.isExpanded()+" "+b.isExpanded()+" expandedPane "+acc.getExpandedPane());
    TitledPane lone=new TitledPane("T", new Label("content"));
    TableView<String> t=new TableView<>(); TableColumn<String,String> c1=new TableColumn<>("One"), c2=new TableColumn<>("Two"); c1.setPrefWidth(120); t.getColumns().add(c1); t.getColumns().add(c2);
    VBox box=new VBox(acc,lone,t); box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;"); stage.setScene(new Scene(box,600,900)); stage.show(); box.applyCss(); box.layout();
    System.out.println("after show: "+a.isExpanded()+" "+b.isExpanded()+" accordion pref "+acc.prefWidth(-1)+"x"+acc.prefHeight(-1));
    a.setExpanded(true); box.layout(); System.out.println("a expanded: expandedPane "+(acc.getExpandedPane()==a)+" pref h "+acc.prefHeight(-1));
    b.setExpanded(true); System.out.println("b expanded: a "+a.isExpanded()+" expandedPane b "+(acc.getExpandedPane()==b));
    Region content=(Region)lone.lookup(".content"); System.out.println("titled pane "+lone.prefWidth(-1)+"x"+lone.prefHeight(-1)+" content insets "+content.getInsets()+" title h "+((Region)lone.lookup(".title")).getHeight());
    System.out.println("table with columns pref "+t.prefWidth(-1)+" col widths "+c1.getWidth()+" "+c2.getWidth());
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
