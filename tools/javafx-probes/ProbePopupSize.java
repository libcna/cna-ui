import javafx.application.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.scene.shape.*; import javafx.stage.*;
public class ProbePopupSize extends Application {
  public void start(Stage s){ VBox v=new VBox(); s.setScene(new Scene(v,300,200)); s.show();
    Popup p=new Popup(); Rectangle r=new Rectangle(50,20); p.getContent().add(r); p.show(s,10,10);
    PopupControl c=new PopupControl(); Rectangle q=new Rectangle(50,20); StackPane sp=new StackPane(q); c.setSkin(new Skin<PopupControl>(){ public PopupControl getSkinnable(){return c;} public Node getNode(){return sp;} public void dispose(){} }); c.show(s,10,10);
    ContextMenu m=new ContextMenu(new MenuItem("a")); m.show(s,10,10);
    Platform.runLater(()->{ System.out.println("first "+p.getWidth()+" "+c.getWidth()+" "+m.getWidth());
      r.setWidth(80); q.setWidth(80); m.getItems().add(new MenuItem("a much longer item than before"));
      Platform.runLater(()->Platform.runLater(()->{ System.out.println("while shown "+p.getWidth()+" "+c.getWidth()+" "+m.getWidth());
        p.hide(); c.hide(); r.setWidth(120); q.setWidth(120); c.setPrefSize(200,100); p.show(s,10,10); c.show(s,10,10);
        Platform.runLater(()->{ System.out.println("again "+p.getWidth()+" "+c.getWidth()); Platform.exit(); }); })); }); }
  public static void main(String[] a){ launch(a);} }
