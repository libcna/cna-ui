import javafx.application.*; import javafx.geometry.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.scene.shape.*; import javafx.scene.text.*; import javafx.scene.transform.*; import javafx.stage.*; import javafx.event.*;
public class ProbeRtl2 extends Application {
  static void key(Node n, KeyCode c){ Event.fireEvent(n,new KeyEvent(KeyEvent.KEY_PRESSED,"","",c,false,false,false,false)); }
  static String m(Transform t){ return String.format("[%.3f %.3f %.3f | %.3f %.3f %.3f]",t.getMxx(),t.getMxy(),t.getTx(),t.getMyx(),t.getMyy(),t.getTy()); }
  public void start(Stage s){
    Pane inner=new Pane(); inner.setNodeOrientation(NodeOrientation.LEFT_TO_RIGHT); inner.setMinSize(100,20); inner.setMaxSize(100,20); inner.setRotate(30); inner.setTranslateX(7);
    Pane in2=new Pane(); in2.setNodeOrientation(NodeOrientation.LEFT_TO_RIGHT); in2.setMinSize(100,20); in2.setMaxSize(100,20); in2.getTransforms().add(new Translate(5,3)); in2.setScaleX(2);
    Slider sl=new Slider(0,100,50); ChoiceBox<String> cb=new ChoiceBox<>(); TextField f=new TextField("abc"); TabPane tp=new TabPane(new Tab("a"),new Tab("b"),new Tab("c")); tp.getSelectionModel().select(1);
    Button b1=new Button("1"),b2=new Button("2"),b3=new Button("3"); HBox h=new HBox(b1,b2,b3);
    Spinner<Integer> sp=new Spinner<>(0,10,5); TreeItem<String> root=new TreeItem<>("r"); root.getChildren().add(new TreeItem<>("c")); TreeView<String> tv=new TreeView<>(root); tv.setPrefHeight(80);
    ScrollPane pane=new ScrollPane(new Rectangle(1000,20)); pane.setPrefSize(200,50);
    Tooltip tip=new Tooltip("t"); MenuButton mb=new MenuButton("m",null,new MenuItem("aaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
    VBox v=new VBox(inner,in2,sl,h,f,tp,sp,tv,pane,mb); Scene sc=new Scene(v,500,500); sc.setNodeOrientation(NodeOrientation.RIGHT_TO_LEFT); s.setScene(sc); s.show();
    Platform.runLater(()->{
      System.out.println("inner "+m(inner.getLocalToParentTransform())); System.out.println("in2 "+m(in2.getLocalToParentTransform()));
      key(sl,KeyCode.RIGHT); System.out.println("slider after RIGHT "+sl.getValue());
      tp.requestFocus(); key(tp,KeyCode.RIGHT); System.out.println("tabs after RIGHT "+tp.getSelectionModel().getSelectedIndex());
      b2.requestFocus(); key(b2,KeyCode.RIGHT); System.out.println("focus after RIGHT b1="+b1.isFocused()+" b3="+b3.isFocused());
      f.requestFocus(); f.positionCaret(1); key(f,KeyCode.RIGHT); System.out.println("caret after RIGHT "+f.getCaretPosition());
      tv.requestFocus(); tv.getSelectionModel().select(0); key(tv,KeyCode.LEFT); System.out.println("tree after LEFT expanded="+root.isExpanded()); key(tv,KeyCode.RIGHT); System.out.println("tree after RIGHT expanded="+root.isExpanded());
      pane.requestFocus(); key(pane,KeyCode.RIGHT); System.out.println("scroll after RIGHT "+pane.getHvalue()); key(pane,KeyCode.LEFT); System.out.println("scroll after LEFT "+pane.getHvalue());
      System.out.println("bounds screen b1 "+b1.localToScreen(b1.getLayoutBounds()).getMinX()+" win "+(s.getX()+sc.getX()));
      Node ft=f.lookup(".text"); System.out.println("fieldtext "+m(ft.getLocalToSceneTransform())+" "+ft.getLayoutBounds()+" field "+m(f.getLocalToSceneTransform()));
      mb.show(); Platform.runLater(()->{ PopupWindow w=(PopupWindow)Window.getWindows().stream().filter(x->x instanceof ContextMenu).findFirst().get();
        System.out.println("menu x="+w.getX()+" w="+w.getWidth()+" anchor="+w.getAnchorX()+" loc="+w.getAnchorLocation()+" orient="+w.getScene().getEffectiveNodeOrientation()+"/"+w.getScene().getRoot().getEffectiveNodeOrientation()+" button "+mb.localToScreen(mb.getLayoutBounds()));
        Platform.exit(); }); });
  }
  public static void main(String[] a){ launch(a);} }
