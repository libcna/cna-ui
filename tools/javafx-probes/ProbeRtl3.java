import javafx.application.*; import javafx.geometry.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.scene.shape.*; import javafx.scene.text.*; import javafx.stage.*; import javafx.event.*;
public class ProbeRtl3 extends Application {
  static void p(String n, Text t){ System.out.println(n+" hit left "+t.hitTest(new Point2D(5,30)).getCharIndex()+" caret0 "+t.caretShape(0,true)[0]); for (PathElement e: t.rangeShape(0,2)) System.out.println("   "+e); }
  public void start(Stage s){
    Text a=new Text("aaaaaaaaaaaa\nbb"); a.setTextAlignment(TextAlignment.LEFT); Text b=new Text("aaaaaaaaaaaa\nbb"); b.setTextAlignment(TextAlignment.RIGHT); Text w=new Text("hi"); w.setWrappingWidth(200);
    Text f1=new Text("one"), f2=new Text("two"); TextFlow tf=new TextFlow(f1,f2); tf.setPrefWidth(200); tf.setMaxWidth(200);
    TextFlow tr=new TextFlow(new Text("one")); tr.setTextAlignment(TextAlignment.RIGHT); tr.setMaxWidth(200); tr.setPrefWidth(200);
    ComboBox<String> cb=new ComboBox<>(); cb.getItems().addAll("a","a very very very very long entry"); cb.setPrefWidth(60);
    ToggleGroup g=new ToggleGroup(); RadioButton r1=new RadioButton("1"),r2=new RadioButton("2"),r3=new RadioButton("3"); for(RadioButton r:new RadioButton[]{r1,r2,r3}) r.setToggleGroup(g); HBox h=new HBox(r1,r2,r3); r2.setSelected(true);
    TextField f=new TextField("abcdef"); TextField fr=new TextField("abcdef"); fr.setAlignment(Pos.CENTER_RIGHT);
    ScrollPane sp=new ScrollPane(new Rectangle(1000,20)); sp.setPrefSize(200,50); sp.setHvalue(0.5);
    VBox v=new VBox(a,b,w,tf,tr,cb,h,f,fr,sp); Scene sc=new Scene(v,500,500); sc.setNodeOrientation(NodeOrientation.RIGHT_TO_LEFT); s.setScene(sc); s.show();
    Platform.runLater(()->{ p("left",a); p("right",b); p("wrap",w);
      System.out.println("flow mirror="+tf.usesMirroring()+" one "+f1.localToScene(f1.getLayoutBounds())+" two "+f2.localToScene(f2.getLayoutBounds()));
      System.out.println("flowR one "+tr.getChildren().get(0).localToScene(tr.getChildren().get(0).getLayoutBounds()));
      for (TextField x: new TextField[]{f,fr}) { Node t=x.lookup(".text"); System.out.println("field text at "+t.localToScene(t.getLayoutBounds()).getMinX()+".."+t.localToScene(t.getLayoutBounds()).getMaxX()); }
      r2.requestFocus(); Event.fireEvent(r2,new KeyEvent(KeyEvent.KEY_PRESSED,"","",KeyCode.RIGHT,false,false,false,false)); System.out.println("radio RIGHT -> "+(r1.isSelected()?1:r3.isSelected()?3:2));
      f.requestFocus(); f.positionCaret(3); robotless(f,KeyCode.RIGHT); System.out.println("caret RIGHT "+f.getCaretPosition()); f.positionCaret(3); robotless(f,KeyCode.LEFT); System.out.println("caret LEFT "+f.getCaretPosition());
      Event.fireEvent(sp.getContent(),new ScrollEvent(ScrollEvent.SCROLL,10,10,10,10,false,false,false,false,false,false,40,0,0,0,ScrollEvent.HorizontalTextScrollUnits.NONE,0,ScrollEvent.VerticalTextScrollUnits.NONE,0,0,null)); System.out.println("scroll dx=40: "+sp.getHvalue());
      cb.show(); Platform.runLater(()->{ PopupWindow p=(PopupWindow)Window.getWindows().stream().filter(x->x instanceof PopupWindow).findFirst().get(); System.out.println("combo "+cb.localToScreen(cb.getLayoutBounds()).getMinX()+".."+cb.localToScreen(cb.getLayoutBounds()).getMaxX()+" popup "+p.getX()+".."+(p.getX()+p.getWidth()));
      Platform.exit(); }); }); }
  static void robotless(Node n, KeyCode c){ Event.fireEvent(n,new KeyEvent(KeyEvent.KEY_PRESSED,"","",c,false,false,false,false)); }
  public static void main(String[] a){ launch(a);} }
