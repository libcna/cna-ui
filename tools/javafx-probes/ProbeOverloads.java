import javafx.application.*; import javafx.beans.*; import javafx.beans.binding.*; import javafx.beans.property.*; import javafx.collections.*; import javafx.scene.*; import javafx.scene.layout.*; import javafx.stage.*; import javafx.util.converter.*;
public class ProbeOverloads extends Application {
  static class P { StringProperty n=new SimpleStringProperty(); P(String s){n.set(s);} public String toString(){return n.get();} }
  public void start(Stage stage) {
    StringProperty t=new SimpleStringProperty("x"); IntegerProperty i=new SimpleIntegerProperty(5);
    t.bindBidirectional(i,new NumberStringConverter());
    System.out.println("init "+t.get()+" "+i.get());
    t.set("12"); System.out.println("12 -> "+i.get());
    i.set(7); System.out.println("7 -> "+t.get());
    try { t.set("abc"); } catch(Exception e){System.out.println("ex "+e);} System.out.println("abc -> "+i.get()+" text "+t.get());
    t.set("3.7"); System.out.println("3.7 -> "+i.get()+" text "+t.get());
    i.set(1234567); System.out.println("big -> "+t.get());
    t.unbindBidirectional(i); t.set("9"); System.out.println("unbound "+i.get());
    ObservableList<P> l=FXCollections.observableArrayList(p->new Observable[]{p.n});
    l.addListener((ListChangeListener<P>)c->{while(c.next())System.out.print("["+c.getFrom()+"-"+c.getTo()+(c.wasUpdated()?" upd":"")+(c.wasAdded()?" add":"")+(c.wasRemoved()?" rem":"")+(c.wasPermutated()?" perm":"")+"]");System.out.println();});
    P a=new P("a"),b=new P("b"),d=new P("d"); l.addAll(d,a,b); a.n.set("a2"); FXCollections.sort(l,(x,y)->x.toString().compareTo(y.toString())); a.n.set("a3"); d.n.set("d2"); l.remove(b); b.n.set("bb"); d.n.set("d3");
    l.add(a); a.n.set("a4");
    DoubleProperty x=new SimpleDoubleProperty(1),y=new SimpleDoubleProperty(1.05);
    System.out.println(Bindings.equal(x,y,0.1).get()+" "+Bindings.equal(x,y,0.01).get()+" "+Bindings.notEqual(x,1.5,0.5).get());
    stage.setScene(new Scene(new Pane(),300,200)); stage.setOnCloseRequest(e->{System.out.println("close request"); e.consume();}); stage.setOnHidden(e->System.out.println("hidden")); stage.show();
    WindowEvent w=new WindowEvent(stage,WindowEvent.WINDOW_CLOSE_REQUEST); stage.fireEvent(w); System.out.println("showing "+stage.isShowing());
    Popup p=new Popup(); p.getContent().add(new javafx.scene.shape.Rectangle(20,20)); p.show(stage); System.out.println("popup "+(p.getX()-stage.getX())+" "+(p.getY()-stage.getY())+" "+p.isShowing()+" anchor "+p.getAnchorX());
    p.fireEvent(new WindowEvent(p,WindowEvent.WINDOW_CLOSE_REQUEST)); System.out.println("popup showing "+p.isShowing());
    stage.setOnCloseRequest(null); stage.fireEvent(new WindowEvent(stage,WindowEvent.WINDOW_CLOSE_REQUEST)); System.out.println("showing "+stage.isShowing());
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
