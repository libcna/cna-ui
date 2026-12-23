import javafx.application.*; import javafx.beans.property.*; import javafx.beans.binding.*; import javafx.collections.*; import javafx.event.*; import javafx.geometry.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.scene.shape.*; import javafx.stage.*; import java.util.*;
public class Probe extends Application {
  static void p(String s){System.out.println(s);}
  public void start(Stage st){
    // lazy invalidation
    IntegerProperty a=new SimpleIntegerProperty(1); int[] n={0,0};
    a.addListener((javafx.beans.Observable o)->n[0]++); a.set(2); a.set(3); p("inval w/o get "+n[0]); a.get(); a.set(4); p("after get "+n[0]);
    a.set(4); p("same value set "+n[0]);
    a.addListener((o,x,y)->n[1]++); a.set(5);a.set(6);a.set(6); p("change "+n[1]+" inval "+n[0]);
    // bind set throws
    IntegerProperty b=new SimpleIntegerProperty(9); b.bind(a); try{b.set(1);}catch(Exception e){p("bound set: "+e.getClass()+" "+e.getMessage());}
    a.set(77); b.unbind(); p("after unbind "+b.get());
    IntegerProperty c=new SimpleIntegerProperty(5), d=new SimpleIntegerProperty(6); c.bindBidirectional(d); p("bidi "+c.get()+" "+d.get());
    // list changes
    ObservableList<String> l=FXCollections.observableArrayList("a","b","c","d","e");
    l.addListener((ListChangeListener<String>)ch->{ while(ch.next()) p(" ch from="+ch.getFrom()+" to="+ch.getTo()+" add="+ch.wasAdded()+" rem="+ch.wasRemoved()+" repl="+ch.wasReplaced()+" perm="+ch.wasPermutated()+" removed="+ch.getRemoved()); p(" end");});
    p("removeAll b,d");l.removeAll("b","d"); p("set");l.set(0,"z"); p("setAll");l.setAll("1","2"); p("setAll same"); l.setAll("1","2"); p("sort"); l.setAll("3","1","2"); FXCollections.sort(l); p("clear");l.clear(); p("clear empty");l.clear();p("addAll empty");l.addAll();
    // events
    Group root=new Group(); VBox v=new VBox(); Button bt=new Button("Hi"); v.getChildren().add(bt); root.getChildren().add(v);
    Scene sc=new Scene(root,300,200); 
    class L{void on(Node x,String s){ x.addEventFilter(MouseEvent.ANY,e->p(s+" filter ANY src="+(e.getSource()==x)));x.addEventFilter(MouseEvent.MOUSE_PRESSED,e->p(s+" filter PRESSED")); x.addEventHandler(MouseEvent.ANY,e->p(s+" handler ANY")); x.setOnMousePressed(e->p(s+" onMousePressed")); x.addEventHandler(MouseEvent.MOUSE_PRESSED,e->p(s+" handler PRESSED"));}}
    new L().on(v,"vbox"); Rectangle r=new Rectangle(10,10); v.getChildren().add(r); new L().on(r,"rect");
    Event.fireEvent(r,new MouseEvent(MouseEvent.MOUSE_PRESSED,1,1,1,1,MouseButton.PRIMARY,1,false,false,false,false,true,false,false,false,false,true,null));
    // layout
    st.setScene(sc); st.show();
    p("button "+bt.getLayoutBounds()+" pref "+bt.prefWidth(-1)+"x"+bt.prefHeight(-1)+" font "+bt.getFont()+" pad "+bt.getPadding());
    try{ v.getChildren().add(bt);}catch(Exception e){p("dup: "+e.getClass()+" "+e.getMessage());}
    Pane q=new Pane(); q.getChildren().add(bt); p("moved: vbox has "+v.getChildren().size()+" parent==q "+(bt.getParent()==q));
    HBox h=new HBox(5); h.setPadding(new Insets(10)); Region r1=new Region(),r2=new Region(); r1.setMinWidth(20);r1.setPrefSize(50,30); r2.setPrefSize(70,20); HBox.setHgrow(r2,Priority.ALWAYS); h.getChildren().addAll(r1,r2);
    h.resize(300,100); h.layout(); p("hbox r1 "+r1.getBoundsInParent()+" r2 "+r2.getBoundsInParent()); h.resize(100,100); h.layout(); p("shrink r1 "+r1.getBoundsInParent()+" r2 "+r2.getBoundsInParent()); p("hbox pref "+h.prefWidth(-1)+" min "+h.minWidth(-1)+" max "+h.maxWidth(-1));
    Region h1=new Region(),h2=new Region(); h1.setPrefSize(100,10);h2.setPrefSize(100,10); h1.setMinWidth(80); h2.setMinWidth(0); HBox hh=new HBox(h1,h2); hh.resize(150,20);hh.layout(); p("shrink2 "+h1.getWidth()+" "+h2.getWidth());
    Region m1=new Region(),m2=new Region();m1.setPrefSize(10,10);m2.setPrefSize(10,10);m1.setMaxWidth(40);m2.setMaxWidth(Double.MAX_VALUE);HBox.setHgrow(m1,Priority.ALWAYS);HBox.setHgrow(m2,Priority.ALWAYS);HBox mm=new HBox(m1,m2);mm.resize(201,20);mm.layout();p("grow "+m1.getWidth()+" "+m2.getLayoutX()+" "+m2.getWidth()+" h "+m1.getHeight());
    Region un=new Region(); p("region max "+un.maxWidth(-1)+" min "+un.minWidth(-1)+" pref "+un.prefWidth(-1)+" btn max "+new Button("x").maxWidth(-1));
    p("lookup "+sc.getRoot().getStyleClass()+" "+bt.getStyleClass()+" "+bt.getPseudoClassStates());
    Circle ci=new Circle(10); ci.setStroke(javafx.scene.paint.Color.RED); ci.setStrokeWidth(4); p("circle "+ci.getLayoutBounds()); ci.setScaleX(2); ci.setTranslateX(5); ci.setRotate(90); p(" bip "+ci.getBoundsInParent());
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
