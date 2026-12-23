import javafx.application.*; import javafx.geometry.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.scene.shape.*; import javafx.scene.text.*; import javafx.scene.image.*; import javafx.scene.canvas.*; import javafx.stage.*;
public class ProbeRtl extends Application {
  static void p(String n, Node x){ System.out.println(n+" eff="+x.getEffectiveNodeOrientation()+" mirror="+x.usesMirroring()+" layoutX="+x.getLayoutX()+" bip="+x.getBoundsInParent()+" l2p="+x.getLocalToParentTransform()+" l2s="+x.getLocalToSceneTransform()); }
  public void start(Stage s){
    Rectangle r=new Rectangle(30,10); Text t=new Text("Hello"); Label l=new Label("Hi"); TextField f=new TextField("abc"); ImageView iv=new ImageView(new WritableImage(10,10)); Canvas c=new Canvas(20,10); Button b=new Button("B");
    HBox h=new HBox(10,r,t,l,f,iv,c,b); h.setPrefWidth(400);
    Pane inner=new Pane(new Rectangle(5,5)); inner.setNodeOrientation(NodeOrientation.LEFT_TO_RIGHT); inner.setPrefSize(50,20);
    VBox v=new VBox(h,inner); Scene sc=new Scene(v,500,300); s.setScene(sc);
    System.out.println("scene "+sc.getNodeOrientation()+" "+sc.getEffectiveNodeOrientation()+" node "+v.getNodeOrientation());
    sc.setNodeOrientation(NodeOrientation.RIGHT_TO_LEFT); s.show();
    Platform.runLater(()->{ p("root",v);p("hbox",h);p("rect",r);p("text",t);p("label",l);p("field",f);p("image",iv);p("canvas",c);p("button",b);p("inner",inner);p("inner0",inner.getChildren().get(0)); p("labelText",l.lookup(".text"));
      System.out.println("rect 0,0 in scene "+r.localToScene(0,0)+" text "+t.localToScene(0,0)); r.setRotate(30); p("rot",r); Platform.exit(); });
  }
  public static void main(String[] a){ launch(a);} }
