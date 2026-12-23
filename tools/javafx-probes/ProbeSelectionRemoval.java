import javafx.application.*; import javafx.beans.property.*; import javafx.collections.*; import javafx.collections.transformation.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.stage.*;
import java.util.function.*;
public class ProbeSelectionRemoval extends Application {
  ObservableList<String> items; SelectionModel<String> sm; MultipleSelectionModel<String> msm; String kind;
  void reset(int sel){ items.setAll("a","b","c","d","e"); sm.clearSelection(); if(sel>=0) sm.select(sel); }
  void say(String what){ System.out.println(kind+" "+what+" -> "+sm.getSelectedIndex()+" "+sm.getSelectedItem()+" "+msm.getSelectedIndices()); }
  void run(){
    reset(2); items.remove("c"); say("remove selected c");
    reset(2); items.remove("a"); say("remove a before");
    reset(2); items.remove("e"); say("remove e after");
    reset(2); items.remove(0,3); say("remove a..c");
    reset(2); items.remove(1,4); say("remove b..d");
    reset(2); items.setAll("x","c","y","z"); say("setAll with c");
    reset(2); items.setAll("x","y"); say("setAll without");
    reset(4); items.remove("e"); say("last, remove it");
    reset(0); items.remove("a"); say("first, remove it");
    reset(2); items.clear(); say("clear");
    reset(2); items.add(0,"n"); say("insert before");
    reset(2); items.set(2,"C"); say("replace selected");
    reset(2); FXCollections.sort(items, java.util.Comparator.reverseOrder()); say("sort reversed");
    reset(0); items.remove(0,5); say("first, remove all"); 
    items.setAll("p"); reset(-1); say("nothing selected");
  }
  public void start(Stage stage) {
    ListView<String> list=new ListView<>(); TableView<String> table=new TableView<>(); TableColumn<String,String> c=new TableColumn<>("c"); c.setCellValueFactory(d->new SimpleStringProperty(d.getValue())); table.getColumns().add(c);
    stage.setScene(new Scene(new HBox(list,table),400,300)); stage.show();
    kind="list"; items=list.getItems(); sm=list.getSelectionModel(); msm=list.getSelectionModel(); run();
    kind="table"; items=table.getItems(); sm=table.getSelectionModel(); msm=table.getSelectionModel(); run();
    // filtered
    ObservableList<String> base=FXCollections.observableArrayList("a","b","c","d","e"); FilteredList<String> f=new FilteredList<>(base,x->true);
    table.setItems(f); table.getSelectionModel().select(1); f.setPredicate(x->!x.equals("a")&&!x.equals("b")); kind="table"; say("filter out a,b with b selected");
    f.setPredicate(x->true); table.getSelectionModel().clearSelection(); table.getSelectionModel().select(3); f.setPredicate(x->!x.equals("a")); say("filter out a with d selected");
    list.setItems(f); f.setPredicate(x->true); list.getSelectionModel().select(1); sm=list.getSelectionModel(); msm=list.getSelectionModel(); kind="list"; f.setPredicate(x->!x.equals("a")&&!x.equals("b")); say("filter out a,b with b selected");
    for (int pass=0; pass<2; pass++) {
      final boolean isList=pass==0; kind=isList?"list2":"table2";
      java.util.function.Consumer<ObservableList<String>> set=l->{ if(isList){list.setItems(l); sm=list.getSelectionModel(); msm=list.getSelectionModel();} else {table.setItems(l); sm=table.getSelectionModel(); msm=table.getSelectionModel();} };
      ObservableList<String> plain=FXCollections.observableArrayList(); set.accept(plain); items=plain;
      reset(1); items.remove(0,2); say("remove a,b with b selected");
      reset(0); items.remove(0,2); say("remove a,b with a selected");
      reset(3); items.remove(1,4); say("remove b..d with d selected");
      reset(2); items.remove(2,5); say("remove c..e with c selected");
      reset(4); items.remove(2,5); say("remove c..e with e selected");
      reset(1); FXCollections.sort(items, java.util.Comparator.reverseOrder()); say("sort reversed with b");
      reset(1); items.removeAll("b","d"); say("removeAll b,d with b selected");
      reset(3); items.removeAll("b","d"); say("removeAll b,d with d selected");
      reset(2); items.removeAll("b","d"); say("removeAll b,d with c selected");
      String[][] outs={{"a"},{"c"},{"b","c"},{"a","b"},{"c","d","e"},{"a","c"},{"e"}}; int[] sels={2,2,2,0,2,2,4};
      for(int i=0;i<outs.length;i++){ ObservableList<String> b2=FXCollections.observableArrayList("a","b","c","d","e"); FilteredList<String> f2=new FilteredList<>(b2,x->true); set.accept(f2); sm.clearSelection(); sm.select(sels[i]); final java.util.List<String> out=java.util.Arrays.asList(outs[i]); f2.setPredicate(x->!out.contains(x)); say("filter out "+out+" with index "+sels[i]); }
      ObservableList<String> b3=FXCollections.observableArrayList("a","b","c","d","e"); FilteredList<String> f3=new FilteredList<>(b3,x->true); set.accept(f3); sm.select(2); b3.remove("c"); say("remove c from the source of a filtered list");
      sm.clearSelection(); sm.select(1); b3.remove(0,2); say("remove a,b from the source with b selected");
    }
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
