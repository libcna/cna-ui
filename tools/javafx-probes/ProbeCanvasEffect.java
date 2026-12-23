import javafx.application.*; import javafx.scene.*; import javafx.scene.canvas.*; import javafx.scene.effect.*; import javafx.scene.image.*; import javafx.scene.paint.*; import javafx.scene.text.*; import javafx.stage.*;
public class ProbeCanvasEffect extends Application {
  static void show(String n, Canvas c){ System.out.println(n); WritableImage w=c.snapshot(new SnapshotParameters(),null); for(int y=0;y<40;y+=2){ StringBuilder q=new StringBuilder(); for(int x=0;x<60;x+=2){ Color k=w.getPixelReader().getColor(x,y); q.append(k.equals(Color.WHITE)?'.':k.getBlue()>0.9&&k.getRed()<0.2?'B':k.getRed()>0.9?'R':'?'); } System.out.println(q);} }
  public void start(Stage st) throws Exception {
    Canvas c=new Canvas(60,40); GraphicsContext g=c.getGraphicsContext2D(); g.scale(2,2); DropShadow d=new DropShadow(BlurType.ONE_PASS_BOX,Color.RED,0,0,5,5); g.setEffect(d); g.setFill(Color.BLUE); g.fillRect(2,2,8,6); d.setOffsetX(12); show("scaled, then changed",c);
    c=new Canvas(60,40); g=c.getGraphicsContext2D(); g.setFill(Color.BLUE); g.fillRect(5,5,10,10); g.scale(2,2); g.applyEffect(d); show("applied under scale",c);
    c=new Canvas(60,40); g=c.getGraphicsContext2D(); g.beginPath(); g.rect(0,0,30,40); g.clip(); g.setEffect(new DropShadow(BlurType.ONE_PASS_BOX,Color.RED,0,0,12,5)); g.setFill(Color.BLUE); g.fillRect(10,4,12,12); g.setEffect(null); show("clipped",c);
    c=new Canvas(60,40); g=c.getGraphicsContext2D(); g.setGlobalAlpha(0.5); g.beginPath(); g.rect(0,0,10,40); g.clip(); g.getPixelWriter().setColor(20,20,Color.BLUE); show("writer under clip",c);
    g=new Canvas(20,20).getGraphicsContext2D(); g.save(); g.setGlobalBlendMode(BlendMode.ADD); g.setImageSmoothing(false); g.setFontSmoothingType(FontSmoothingType.LCD); g.setEffect(d); g.restore(); System.out.println(g.getGlobalBlendMode()+" "+g.isImageSmoothing()+" "+g.getFontSmoothingType()+" "+g.getEffect(null)); g.setGlobalBlendMode(null); System.out.println(g.getGlobalBlendMode());
    Platform.exit();
  }
}
