import javafx.application.*; import javafx.geometry.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.stage.*; import javafx.event.*;
public class ProbePanes extends Application {
  static void p(String n, Object v){ System.out.println(n+" = "+v); }
  static void key(Node n, KeyCode c, boolean ctrl){ Event.fireEvent(n,new KeyEvent(KeyEvent.KEY_PRESSED,"","",c,false,ctrl,false,false)); }
  static Region box(double w,double h){ Region r=new Region(); r.setPrefSize(w,h); r.setMinSize(10,10); return r; }
  static void lay(Region r,double w,double h){ new Scene(new Group(r)); r.applyCss(); r.resize(w,h); r.layout(); }
  static void size(String n, Region r){ new Scene(new Group(r)); r.applyCss(); p(n+" pref", r.prefWidth(-1)+"x"+r.prefHeight(-1)); p(n+" min", r.minWidth(-1)+"x"+r.minHeight(-1)); p(n+" max", r.maxWidth(-1)+"x"+r.maxHeight(-1)); p(n+" class", r.getStyleClass()+" "+r.getPseudoClassStates()+" focus "+r.isFocusTraversable()); }
  public void start(Stage s){
    SplitPane sp=new SplitPane(box(100,50),box(100,50),box(100,50)); 
    p("split pos new", java.util.Arrays.toString(sp.getDividerPositions()));
    size("split", sp); lay(sp,400,100);
    p("split pos", java.util.Arrays.toString(sp.getDividerPositions()));
    for(Node n: sp.getItems()) p("split item", n.getBoundsInParent()+" "+n.getParent().getBoundsInParent());
    sp.setDividerPositions(0.2,0.5); sp.layout(); p("split pos set", java.util.Arrays.toString(sp.getDividerPositions()));
    sp.resize(800,100); sp.layout(); p("split pos resized", java.util.Arrays.toString(sp.getDividerPositions()));
    SplitPane.setResizableWithParent(sp.getItems().get(0),false); sp.resize(400,100); sp.layout(); p("split pos fixed first", java.util.Arrays.toString(sp.getDividerPositions()));
    sp.setDividerPosition(0,0.9); sp.layout(); p("split pos crossing", java.util.Arrays.toString(sp.getDividerPositions()));
    sp.getItems().add(box(100,50)); p("split after add", java.util.Arrays.toString(sp.getDividerPositions()));
    TabPane tp=new TabPane(); p("empty tab sel", tp.getSelectionModel().getSelectedIndex());
    Tab a=new Tab("a",box(100,50)),b=new Tab("b",box(200,80)),c=new Tab("c"); 
    tp.getTabs().addAll(a,b,c); p("sel", tp.getSelectionModel().getSelectedIndex()+" "+a.isSelected());
    size("tabpane",tp); lay(tp,400,200); p("header", tp.lookup(".tab-header-area").getBoundsInParent()); p("content", b.getContent().getBoundsInParent());
    key(tp,KeyCode.RIGHT,false); p("tab RIGHT", tp.getSelectionModel().getSelectedIndex());
    key(tp,KeyCode.END,false); p("tab END", tp.getSelectionModel().getSelectedIndex());
    key(tp,KeyCode.RIGHT,false); p("tab RIGHT at end", tp.getSelectionModel().getSelectedIndex());
    key(tp,KeyCode.HOME,false); p("tab HOME", tp.getSelectionModel().getSelectedIndex());
    b.setDisable(true); key(tp,KeyCode.RIGHT,false); p("tab RIGHT over disabled", tp.getSelectionModel().getSelectedIndex()); b.setDisable(false);
    key(tp,KeyCode.TAB,true); p("tab ctrl TAB", tp.getSelectionModel().getSelectedIndex());
    key(tp,KeyCode.PAGE_DOWN,true); p("tab ctrl PGDN", tp.getSelectionModel().getSelectedIndex());
    tp.getSelectionModel().select(1); tp.getTabs().remove(b); p("remove selected middle", tp.getSelectionModel().getSelectedIndex()+" "+tp.getSelectionModel().getSelectedItem().getText()+" b.pane "+b.getTabPane()+" b.sel "+b.isSelected());
    tp.getSelectionModel().select(1); tp.getTabs().add(0,b); p("insert before", tp.getSelectionModel().getSelectedIndex()+" "+tp.getSelectionModel().getSelectedItem().getText());
    tp.getTabs().remove(c); p("remove selected last", tp.getSelectionModel().getSelectedIndex()+" "+tp.getSelectionModel().getSelectedItem().getText());
    tp.getTabs().clear(); p("clear", tp.getSelectionModel().getSelectedIndex()+" "+tp.getSelectionModel().getSelectedItem());
    p("tab closable", a.isClosable()+" "+a.getStyleClass()); p("tabMin", tp.getTabMinWidth()+" "+tp.getTabMaxWidth()+" "+tp.getTabMinHeight()+" "+tp.getTabMaxHeight()+" "+tp.getTabDragPolicy());
    TitledPane t1=new TitledPane("one",box(100,50)),t2=new TitledPane("two",box(120,70)); size("titled",t1); t1.setAnimated(false); t1.setExpanded(false); p("collapsed", t1.prefWidth(-1)+"x"+t1.prefHeight(-1)+" "+t1.getPseudoClassStates()+" content visible "+t1.getContent().isVisible());
    key(t1,KeyCode.SPACE,false); p("SPACE", t1.isExpanded()); key(t1,KeyCode.ENTER,false); p("ENTER", t1.isExpanded()); key(t1,KeyCode.RIGHT,false); p("RIGHT", t1.isExpanded()); key(t1,KeyCode.LEFT,false); p("LEFT", t1.isExpanded());
    t1.setCollapsible(false); key(t1,KeyCode.SPACE,false); p("not collapsible SPACE", t1.isExpanded()); t1.setCollapsible(true);
    t1.setExpanded(true); Accordion ac=new Accordion(t1,t2); p("accordion expanded pane", ac.getExpandedPane()+" t1 "+t1.isExpanded()+" t2 "+t2.isExpanded());
    size("accordion",ac); t1.setExpanded(true); p("acc after t1", (ac.getExpandedPane()==t1)+" "+t1.isExpanded()+t2.isExpanded());
    ac.setExpandedPane(t2); p("acc set t2", t1.isExpanded()+" "+t2.isExpanded()); t2.setExpanded(false); p("acc collapse", ac.getExpandedPane());
    t1.setExpanded(true); ac.getPanes().remove(t1); p("acc remove expanded", ac.getExpandedPane()==null);
    ToolBar tb=new ToolBar(new Button("a"),new Button("b"),new Separator(),new Button("c")); size("toolbar",tb); p("tb orient", tb.getOrientation());
    lay(tb,60,40); p("tb narrow", tb.lookup(".tool-bar-overflow-button").isVisible()); for(Node n:tb.getItems()) p(" item", n.getParent()+" "+n.getBoundsInParent());
    MenuButton mb=new MenuButton("m",null,new MenuItem("x")); size("menubutton",mb); p("mb side",mb.getPopupSide()+" "+mb.isShowing()+" mnem "+mb.isMnemonicParsing());
    SplitMenuButton sb=new SplitMenuButton(new MenuItem("x")); sb.setText("m"); size("splitmenu",sb); size("button", new Button("m"));
    Platform.exit();
  }
  public static void main(String[] a){ launch(a); }
}
