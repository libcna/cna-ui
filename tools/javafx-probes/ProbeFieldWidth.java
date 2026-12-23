import javafx.application.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.scene.text.*; import javafx.stage.*;
public class ProbeFieldWidth extends Application {
  public void start(Stage stage) {
    VBox box=new VBox(); stage.setScene(new Scene(box,400,400)); stage.show();
    for (String family : new String[]{"System","DejaVu Sans","Monospaced"}) for (double size : new double[]{12,13,20}) {
      Font f=Font.font(family,size); StringBuilder s=new StringBuilder(f.getName()+" "+size+":");
      for (int cols : new int[]{1,12,20}) { TextField t=new TextField(); t.setFont(f); t.setPrefColumnCount(cols); box.getChildren().setAll(t); box.applyCss(); box.layout(); s.append(" "+cols+"->"+t.prefWidth(-1)); }
      TextField t=new TextField(); t.setFont(f); box.getChildren().setAll(t); box.applyCss(); box.layout();
      Text w=new Text("W"); w.setFont(f); Text m=new Text("M"); m.setFont(f); Text x=new Text("x"); x.setFont(f); Text n=new Text("0"); n.setFont(f);
      s.append(" insets "+t.getInsets().getLeft()+"+"+t.getInsets().getRight()+" h "+t.prefHeight(-1)+" W "+w.getLayoutBounds().getWidth()+" M "+m.getLayoutBounds().getWidth()+" x "+x.getLayoutBounds().getWidth()+" 0 "+n.getLayoutBounds().getWidth()+" lineH "+w.getLayoutBounds().getHeight());
      TextArea a=new TextArea(); a.setFont(f); box.getChildren().setAll(a); box.applyCss(); box.layout(); s.append(" area "+a.prefWidth(-1)+"x"+a.prefHeight(-1)+" cols "+a.getPrefColumnCount()+" rows "+a.getPrefRowCount());
      System.out.println(s);
    }
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
