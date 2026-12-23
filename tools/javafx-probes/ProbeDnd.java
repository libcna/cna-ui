import javafx.application.*; import javafx.scene.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.scene.paint.*; import javafx.scene.shape.*; import javafx.scene.robot.Robot; import javafx.stage.*; import javafx.event.*;
public class ProbeDnd extends Application {
  static String last="";
  static void log(String s){ if(!s.equals(last)) System.out.println(s); last=s; }
  static String nm(Object o){ return o==null?"null":o instanceof Node n&&n.getId()!=null?n.getId():o.getClass().getSimpleName(); }
  static boolean accept=true, take=true, full=false;
  static void watch(Node n){
    n.addEventHandler(DragEvent.ANY,e->{ log("  "+nm(n)+" "+e.getEventType()+" target="+nm(e.getTarget())+" gs="+nm(e.getGestureSource())+" gt="+nm(e.getGestureTarget())+" tm="+e.getTransferMode()+" acc="+e.isAccepted()+" am="+e.getAcceptedTransferMode()+" obj="+nm(e.getAcceptingObject())+" done="+e.isDropCompleted()+" str="+e.getDragboard().getString()+" modes="+e.getDragboard().getTransferModes()); });
    n.addEventHandler(MouseEvent.ANY,e->{ if(e.getEventType()==MouseEvent.MOUSE_MOVED) return; String g=e instanceof MouseDragEvent d?" gs="+nm(d.getGestureSource()):""; log("  "+nm(n)+" "+e.getEventType()+" target="+nm(e.getTarget())+g+(e.getEventType()==MouseEvent.DRAG_DETECTED?" dd="+e.isDragDetect():"")); });
  }
  Rectangle a=new Rectangle(60,60,Color.RED),b=new Rectangle(60,60,Color.BLUE),c=new Rectangle(60,60,Color.GREEN);
  public void start(Stage s) throws Exception {
    a.setId("A"); b.setId("B"); c.setId("C"); HBox in=new HBox(b); in.setId("IN"); HBox r=new HBox(20,a,in,c); r.setId("ROOT");
    for(Node n:new Node[]{a,b,in,c,r}) watch(n);
    a.setOnDragDetected(e->{ if(full){ a.startFullDrag(); } else { Dragboard d=a.startDragAndDrop(TransferMode.COPY_OR_MOVE); ClipboardContent k=new ClipboardContent(); k.putString("hi"); d.setContent(k);} e.consume(); });
    b.setOnDragOver(e->{ if(accept) e.acceptTransferModes(TransferMode.MOVE); e.consume(); });
    b.setOnDragDropped(e->{ e.setDropCompleted(take); e.consume(); });
    s.setScene(new Scene(r,300,100)); s.setX(0); s.setY(0); s.show();
    new Thread(()->{ try{ Thread.sleep(800);
      for(int t=0;t<5;t++){ final int T=t; Platform.runLater(()->{ full=T==0; accept=T!=2; take=T!=3; last=""; System.out.println("== "+new String[]{"full drag to C over B","dnd to B","dnd to B refused","dnd to B, not completed","dnd to C (nobody)"}[T]); });
        int[] xs= T==0||T==4? new int[]{30,40,50,70,110,150,190,190}:new int[]{30,40,50,70,110,112,114,114};
        m(xs[0]); p(true); for(int x:xs) m(x); p(false); Thread.sleep(400); m(30); Thread.sleep(200);}
      }catch(Exception e){e.printStackTrace();} Platform.runLater(Platform::exit); }).start(); }
  void m(int x) throws Exception { Platform.runLater(()->new Robot().mouseMove(x,30)); Thread.sleep(120); }
  void p(boolean d) throws Exception { Platform.runLater(()->{ if(d) new Robot().mousePress(MouseButton.PRIMARY); else new Robot().mouseRelease(MouseButton.PRIMARY);}); Thread.sleep(150); }
  public static void main(String[] a){ launch(a); }
}
