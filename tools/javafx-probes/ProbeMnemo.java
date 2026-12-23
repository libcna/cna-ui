import javafx.application.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.scene.robot.Robot; import javafx.stage.*; import javafx.event.*;
public class ProbeMnemo extends Application {
  static void log(String s){ System.out.println(s);}
  Button a=new Button("_Alpha"), b=new Button("Al_ternative"), c=new Button("_Again"), d=new Button("Go _Cat"); Label l=new Label("_Name"); TextField t=new TextField(); CheckBox k=new CheckBox("_Kilo"); Label plain=new Label("x_y");
  MenuItem open=new MenuItem("_Open"); Menu file=new Menu("_File"); MenuBar bar=new MenuBar(file); Scene sc;
  public void start(Stage s) throws Exception {
    file.getItems().addAll(open,new MenuItem("_Save")); l.setMnemonicParsing(true); l.setLabelFor(t);
    a.setOnAction(e->log("  alpha")); b.setOnAction(e->log("  alternative")); c.setOnAction(e->log("  again")); d.setOnAction(e->log("  d")); k.setOnAction(e->log("  kilo "+k.isSelected())); open.setOnAction(e->log("  open"));
    file.setOnShown(e->log("  file shown")); file.setOnHidden(e->log("  file hidden"));
    VBox r=new VBox(bar,a,b,c,d,l,t,k,plain); sc=new Scene(r,300,300); s.setScene(sc); s.setX(0); s.setY(0); s.show();
    log("defaults: button "+a.isMnemonicParsing()+" label "+plain.isMnemonicParsing()+" check "+k.isMnemonicParsing()+" menuitem "+open.isMnemonicParsing()+" tab "+" titled "+new TitledPane().isMnemonicParsing()+" hyper "+new Hyperlink().isMnemonicParsing()+" toggle "+new ToggleButton().isMnemonicParsing()+" menubutton "+new MenuButton().isMnemonicParsing());
    sc.focusOwnerProperty().addListener((o,x,y)->log("  focus "+(y==null?null:y.getClass().getSimpleName())));
    log("mnemonics "+sc.getMnemonics().keySet()); log("d text: "+((Labeled)d).getText()+" shown "+((javafx.scene.text.Text)d.lookup(".text")).getText());
    new Thread(()->{ try{ Thread.sleep(900);
      alt("A",KeyCode.A); alt("A again",KeyCode.A); alt("T",KeyCode.T); alt("C",KeyCode.C); alt("N",KeyCode.N); alt("K",KeyCode.K); alt("F",KeyCode.F); key("O",KeyCode.O); alt("alone",null); key("F",KeyCode.F); key("esc",KeyCode.ESCAPE); key("esc",KeyCode.ESCAPE);
      Platform.runLater(()->log("showmnemonics pc: "+a.getPseudoClassStates()+" "+a.lookupAll(".mnemonic-underline")));
      Platform.runLater(()->{ a.setDisable(true);}); alt("A with alpha disabled",KeyCode.A);
      Platform.runLater(()->{ ((VBox)sc.getRoot()).getChildren().remove(c); log("mnemonics "+sc.getMnemonics().keySet());}); 
      Thread.sleep(300);
      }catch(Exception e){e.printStackTrace();} Platform.runLater(Platform::exit); }).start(); }
  void alt(String n,KeyCode k) throws Exception { Platform.runLater(()->{ log("Alt+"+n); Robot r=new Robot(); r.keyPress(KeyCode.ALT); if(k!=null){ r.keyPress(k); r.keyRelease(k);} r.keyRelease(KeyCode.ALT); }); Thread.sleep(350); }
  void key(String n,KeyCode k) throws Exception { Platform.runLater(()->{ log(n); Robot r=new Robot(); r.keyPress(k); r.keyRelease(k); }); Thread.sleep(350); }
  public static void main(String[] a){ launch(a); }
}
