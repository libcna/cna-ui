import javafx.fxml.FXMLLoader; import javafx.scene.control.*; import javafx.scene.layout.*; import java.io.*;
public class ProbeExpr {
  static void t(String e){
    String x="<?import javafx.scene.control.*?><?import javafx.scene.layout.*?><VBox xmlns:fx=\"http://javafx.com/fxml/1\"><TextField fx:id=\"n\"/><Slider fx:id=\"s\" value=\"20\"/><ListView fx:id=\"l\"/><CheckBox fx:id=\"c\"/><Label text=\"${"+e+"}\"/></VBox>";
    try{ FXMLLoader f=new FXMLLoader(); VBox v=f.load(new ByteArrayInputStream(x.getBytes("UTF-8")));
      Label b=(Label)v.getChildren().get(4); String a=b.getText(); ((TextField)v.getChildren().get(0)).setText("abc"); System.out.println(e+" => "+a+" | "+b.getText());
    }catch(Throwable q){ Throwable r=q; while(r.getCause()!=null) r=r.getCause(); System.out.println(e+" => "+q.getClass().getSimpleName()+": "+r.getClass().getSimpleName()+": "+String.valueOf(r.getMessage()).trim().split("\n")[0]); } }
  public static void main(String[] a){ javafx.application.Platform.startup(()->{
    for(String e:new String[]{"n.text","n.text.empty","n.text.length","n.text.blank","n.nosuch","n.nosuch.deeper","nobody.x","nobody","l.items.size","l.items.empty","l.items","s.value + 1","s.value","n.text == ''","!c.selected","s.value + 'x'","'a' + 1","n.length","1/2","5 % 3","-s.value","n.text + 1","true &amp;&amp; false","null","n.tooltip","n.tooltip == null","1 + 2.0","'a' == 'a'","s.value == 20","n.class","'q' &lt; 'r'"}) t(e);
    System.exit(0); }); }
}
