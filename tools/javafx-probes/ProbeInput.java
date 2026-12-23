import javafx.application.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.scene.robot.Robot; import javafx.stage.Stage; import javafx.event.*; import javafx.scene.shape.*; import javafx.scene.text.*;
import java.util.*;
public class ProbeInput extends Application {
  static void p(String s){System.out.println(s);}
  void log(Node n,String name){ n.addEventHandler(MouseEvent.ANY,e->{ if(e.getEventType()!=MouseEvent.MOUSE_MOVED) p("  "+name+" "+e.getEventType()+" target="+((Node)e.getTarget()).getId()+" cc="+e.getClickCount()+" still="+e.isStillSincePress());}); }
  Robot r; List<Runnable> steps=new ArrayList<>();
  public void start(Stage st){
    r=new Robot();
    Region a=new Region(); a.setId("a"); a.setPrefSize(50,50); Region b=new Region(); b.setId("b"); b.setPrefSize(50,50);
    HBox h=new HBox(a,b); h.setId("h"); Button d=new Button("dis"); d.setId("d"); d.setDisable(true);
    Button ok=new Button("ok"); ok.setId("ok"); TextField tf=new TextField("abc"); tf.setId("tf"); Button b3=new Button("b3"); b3.setId("b3");
    HBox row=new HBox(ok,b3); row.setId("row");
    VBox v=new VBox(h,d,tf,row); v.setId("v"); Scene s=new Scene(v,200,200); st.setScene(s); st.show();
    log(a,"a");log(b,"b");log(h,"h");log(d,"d");log(v,"v");
    s.focusOwnerProperty().addListener((o,x,y)->p("  focus "+(y==null?null:y.getId())));
    for(Node n:new Node[]{ok,b3,tf,v}) n.addEventHandler(KeyEvent.ANY,e->p("  key "+n.getId()+" "+e.getEventType()+" "+e.getCode()+" ch="+(int)(e.getCharacter().isEmpty()?0:e.getCharacter().charAt(0))));
    ok.setOnAction(e->p("  ok ACTION"));
    p("initial focus "+(s.getFocusOwner()==null?null:s.getFocusOwner().getId()));
    double X=st.getX()+s.getX(), Y=st.getY()+s.getY();
    step("move to a",()->r.mouseMove(X+20,Y+20));
    step("move to b",()->r.mouseMove(X+70,Y+20));
    step("press b",()->r.mousePress(MouseButton.PRIMARY));
    step("drag to a",()->r.mouseMove(X+20,Y+20));
    step("release over a",()->r.mouseRelease(MouseButton.PRIMARY));
    step("click a",()->r.mouseClick(MouseButton.PRIMARY));
    step("click a again",()->r.mouseClick(MouseButton.PRIMARY));
    step("move to disabled",()->r.mouseMove(X+10,Y+60));
    step("click disabled",()->r.mouseClick(MouseButton.PRIMARY));
    step("move to ok",()->{ var q=ok.localToScene(5,5); r.mouseMove(X+q.getX(),Y+q.getY());});
    step("click ok",()->r.mouseClick(MouseButton.PRIMARY));
    step("tab",()->r.keyType(KeyCode.TAB));
    step("tab",()->r.keyType(KeyCode.TAB));
    step("down from tf",()->r.keyType(KeyCode.DOWN));
    step("focus ok, right",()->{ok.requestFocus(); r.keyType(KeyCode.RIGHT);});
    step("up",()->r.keyType(KeyCode.UP));
    step("focus ok, space",()->{ok.requestFocus(); r.keyType(KeyCode.SPACE);});
    step("enter",()->{r.keyType(KeyCode.ENTER);});
    step("disable focused",()->ok.setDisable(true));
    step("after",()->p("  owner "+(s.getFocusOwner()==null?null:s.getFocusOwner().getId())));
    step("remove focused b3",()->{b3.requestFocus();row.getChildren().remove(b3);p("  owner "+(s.getFocusOwner()==null?null:s.getFocusOwner().getId()));});
    step("exit",()->Platform.exit());
    new Thread(()->{try{Thread.sleep(700);for(Runnable q:steps){Platform.runLater(q);Thread.sleep(250);}}catch(Exception e){}}).start();
  }
  void step(String n,Runnable q){steps.add(()->{p(n);q.run();});}
  public static void main(String[] a){launch(a);}
}
