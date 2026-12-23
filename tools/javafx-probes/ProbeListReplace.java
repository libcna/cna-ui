import javafx.application.*; import javafx.collections.*; import javafx.collections.transformation.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.stage.*;
public class ProbeListReplace extends Application {
  public void start(Stage stage) {
    ListView<String> list=new ListView<>(); stage.setScene(new Scene(list,200,200)); stage.show();
    SelectionModel<String> sm=list.getSelectionModel();
    ObservableList<String> p=FXCollections.observableArrayList("a","b","c","d","e"); list.setItems(p); sm.select(2); p.setAll("b","c","d","e"); System.out.println("plain setAll b..e -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    p.setAll("a","b","c","d","e"); sm.clearSelection(); sm.select(2); p.setAll("x","c","y","z"); System.out.println("plain setAll x,c,y,z -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    p.setAll("a","b","c","d","e"); sm.clearSelection(); sm.select(2); p.setAll("x","y","z","w"); System.out.println("plain setAll x,y,z,w -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    p.setAll("a","b","c","d","e"); sm.clearSelection(); sm.select(2); p.setAll("a","b","c"); System.out.println("plain setAll a,b,c -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    p.setAll("a","b","c","d","e"); sm.clearSelection(); sm.select(2); p.setAll("a","b"); System.out.println("plain setAll a,b -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    p.setAll("a","b","c","d","e"); sm.clearSelection(); sm.select(2); p.setAll("a","b","q","d","e"); System.out.println("plain setAll a,b,q,d,e -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    ObservableList<String> b=FXCollections.observableArrayList("a","b","c","d","e"); FilteredList<String> f=new FilteredList<>(b,x->true); list.setItems(f); sm.select(2); f.setPredicate(x->!x.equals("a")); System.out.println("filter a -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    TableView<String> table=new TableView<>(); SelectionModel<String> tm=table.getSelectionModel(); 
    ObservableList<String> q=FXCollections.observableArrayList("a","b","c","d","e"); table.setItems(q); tm.select(2); q.set(2,"C"); System.out.println("table set -> "+tm.getSelectedIndex()+" "+tm.getSelectedItem());
    q.setAll("a","b","c","d","e"); tm.clearSelection(); tm.select(2); q.set(1,"B"); System.out.println("table set other -> "+tm.getSelectedIndex()+" "+tm.getSelectedItem());
    q.setAll("a","b","c","d","e"); tm.clearSelection(); tm.select(2); q.set(3,"D"); System.out.println("table set after -> "+tm.getSelectedIndex()+" "+tm.getSelectedItem());
    q.setAll("a","b","c","d","e"); tm.clearSelection(); tm.select(2); q.remove(1,3); q.add(1,"n"); System.out.println("table remove+add -> "+tm.getSelectedIndex()+" "+tm.getSelectedItem());
    p.setAll("a","b","c","d","e"); list.setItems(p); sm.clearSelection(); sm.select(2); p.set(1,"B"); System.out.println("list set other -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem());
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
