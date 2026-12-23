import javafx.collections.*; import javafx.collections.transformation.*;
public class ProbeFilterChange {
  public static void main(String[] a){
    String[][] outs={{"a"},{"c"},{"b","c"},{"a","c"},{"c","d","e"},{"a","b","c","d","e"}};
    for(String[] o:outs){ ObservableList<String> b=FXCollections.observableArrayList("a","b","c","d","e"); FilteredList<String> f=new FilteredList<>(b,x->true);
      f.addListener((ListChangeListener<String>)c->{ StringBuilder s=new StringBuilder(); while(c.next()) s.append("["+c.getFrom()+"-"+c.getTo()+(c.wasAdded()?" add":"")+(c.wasRemoved()?" rem"+c.getRemoved():"")+(c.wasReplaced()?" repl":"")+(c.wasPermutated()?" perm":"")+"]"); System.out.println(java.util.Arrays.toString(o)+" "+s); });
      java.util.List<String> out=java.util.Arrays.asList(o); f.setPredicate(x->!out.contains(x));
      f.setPredicate(x->true); }
  }
}
