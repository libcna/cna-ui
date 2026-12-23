import javafx.application.*; import javafx.collections.*; import javafx.collections.transformation.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.stage.*;
public class ProbeListFilter extends Application {
  public void start(Stage stage) {
    ListView<String> list=new ListView<>(); stage.setScene(new Scene(list,200,200));
    ObservableList<String> b=FXCollections.observableArrayList("a","b","c","d","e"); FilteredList<String> f=new FilteredList<>(b,x->true); list.setItems(f); stage.show();
    MultipleSelectionModel<String> sm=list.getSelectionModel();
    String[][] outs={{"a"},{"a","b"},{},{"c"},{},{"e"},{}};
    for(int mode=0;mode<3;mode++){
      f.setPredicate(x->true);
      if(mode==0) sm.select(2); else if(mode==1) sm.clearAndSelect(2); else { sm.clearSelection(); sm.select(2); }
      StringBuilder s=new StringBuilder("mode "+mode+": start "+sm.getSelectedIndex()+sm.getSelectedItem());
      for(String[] o:outs){ java.util.List<String> out=java.util.Arrays.asList(o); f.setPredicate(x->!out.contains(x)); s.append(" | out"+out+" "+sm.getSelectedIndex()+" "+sm.getSelectedItem()); }
      System.out.println(s);
    }
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
