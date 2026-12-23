import javafx.application.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.stage.*;
public class ProbeDialogPlace extends Application {
  public void start(Stage stage) {
    stage.setScene(new Scene(new Pane(),400,300)); stage.setX(120); stage.setY(90); stage.show();
    Platform.runLater(()->{
      Alert a=new Alert(Alert.AlertType.INFORMATION,"Hello"); a.initOwner(stage); a.show();
      Alert b=new Alert(Alert.AlertType.INFORMATION,"Hello"); b.show();
      Stage second=new Stage(); second.initOwner(stage); second.setScene(new Scene(new Pane(),200,100)); second.show();
      Platform.runLater(()->Platform.runLater(()->{
        javafx.geometry.Rectangle2D s=Screen.getPrimary().getVisualBounds();
        System.out.println("screen "+s.getWidth()+"x"+s.getHeight()+" stage "+stage.getX()+","+stage.getY()+" "+stage.getWidth()+"x"+stage.getHeight());
        System.out.println("owned alert "+a.getX()+","+a.getY()+" "+a.getWidth()+"x"+a.getHeight()+" centre dx "+(a.getX()+a.getWidth()/2-(stage.getX()+stage.getWidth()/2))+" dy "+(a.getY()+a.getHeight()/2-(stage.getY()+stage.getHeight()/2)));
        System.out.println("free alert "+b.getX()+","+b.getY()+" "+b.getWidth()+"x"+b.getHeight()+" centre dx "+(b.getX()+b.getWidth()/2-s.getWidth()/2)+" y/free "+(b.getY()/(s.getHeight()-b.getHeight())));
        System.out.println("owned stage "+second.getX()+","+second.getY()+" "+second.getWidth()+"x"+second.getHeight()+" y/free "+(second.getY()/(s.getHeight()-second.getHeight()))+" centre dx "+(second.getX()+second.getWidth()/2-s.getWidth()/2));
        Platform.exit(); })); });
  }
  public static void main(String[] a){launch(a);}
}
