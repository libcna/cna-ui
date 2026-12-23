import javafx.application.*; import javafx.scene.*; import javafx.scene.canvas.*; import javafx.scene.image.*; import javafx.scene.layout.*; import javafx.scene.paint.*; import javafx.stage.*;
public class ProbeCanvasResize extends Application {
  static String at(Canvas c, int x, int y){ SnapshotParameters p=new SnapshotParameters(); p.setFill(Color.WHITE); p.setViewport(new javafx.geometry.Rectangle2D(0,0,200,100)); WritableImage i=c.getParent().snapshot(p,null); return i.getPixelReader().getColor(x,y).toString(); }
  public void start(Stage stage) {
    Canvas c=new Canvas(200,100); Pane pane=new Pane(c); stage.setScene(new Scene(pane,200,100)); stage.show();
    GraphicsContext g=c.getGraphicsContext2D(); g.setFill(Color.RED); g.fillRect(0,0,200,100);
    System.out.println("full: left "+at(c,50,50)+" right "+at(c,150,50));
    c.setWidth(100); System.out.println("shrunk: left "+at(c,50,50)+" right "+at(c,150,50)+" bounds "+c.getBoundsInLocal().getWidth());
    c.setWidth(200); System.out.println("wide again: left "+at(c,50,50)+" right "+at(c,150,50));
    g.setFill(Color.BLUE); g.fillRect(120,0,20,100); System.out.println("after drawing: right "+at(c,130,50)+" far right "+at(c,170,50));
    c.setHeight(50); c.setHeight(100); System.out.println("height shrunk and back: top "+at(c,50,20)+" bottom "+at(c,50,80));
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
