import javafx.application.*; import javafx.scene.*; import javafx.scene.canvas.*; import javafx.scene.effect.*; import javafx.scene.image.*; import javafx.scene.layout.*; import javafx.scene.paint.*; import javafx.scene.shape.*; import javafx.scene.text.*; import javafx.geometry.*; import javafx.stage.*;
public class ProbeBlend extends Application {
  static String at(Node n,int x,int y){ SnapshotParameters p=new SnapshotParameters(); p.setFill(Color.WHITE); p.setViewport(new Rectangle2D(0,0,40,40)); return hex(n.snapshot(p,null).getPixelReader().getArgb(x,y)); }
  static String hex(int v){ return String.format("%08x",v); }
  static Rectangle r(double x,double y,double w,double h,Paint c){ return new Rectangle(x,y,w,h){{setFill(c);}}; }
  public void start(Stage st) throws Exception {
    Font f=Font.loadFont(new java.io.File(System.getProperty("cnaui.font", "../../third_party/dejavu/DejaVuSans.ttf")).toURI().toString(),40); System.out.println(f);
    for (TextBoundsType t : TextBoundsType.values()) { Text x=new Text("Hxg"); x.setFont(f); x.setBoundsType(t); System.out.println(t+" "+x.getLayoutBounds()+" base "+x.getBaselineOffset()); x.setTextOrigin(VPos.TOP); System.out.println("  top "+x.getLayoutBounds()); x.setText("a\nb"); x.setTextOrigin(VPos.BASELINE); System.out.println("  2 lines "+x.getLayoutBounds()); }
    Text s=new Text("Hxg"); s.setFont(f); s.setStroke(Color.RED); s.setStrokeWidth(4); System.out.println("stroke "+s.getLayoutBounds()+" "+s.getBoundsInLocal());
    Color base=Color.rgb(200,100,50), top=Color.rgb(100,200,150);
    for (BlendMode m : BlendMode.values()) { Rectangle a=r(0,0,40,40,base), b=r(10,10,20,20,top); b.setBlendMode(m); Rectangle c=r(10,10,20,20,Color.rgb(100,200,150,0.5)); c.setBlendMode(m);
      System.out.println(m+" "+at(new Group(a,b),20,20)+" half "+at(new Group(r(0,0,40,40,base),c),20,20)); }
    // inner group passes through or isolates
    Rectangle in=r(10,10,20,20,top); in.setBlendMode(BlendMode.DIFFERENCE); Group g=new Group(in); System.out.println("pass "+at(new Group(r(0,0,40,40,base),g),20,20));
    g.setBlendMode(BlendMode.SRC_OVER); System.out.println("isolated "+at(new Group(r(0,0,40,40,base),g),20,20));
    g.setBlendMode(null); g.setOpacity(0.5); System.out.println("opacity "+at(new Group(r(0,0,40,40,base),g),20,20));
    in=r(10,10,20,20,top); Rectangle in2=r(20,20,10,10,Color.rgb(50,50,50)); g=new Group(in,in2); g.setBlendMode(BlendMode.MULTIPLY); Group all=new Group(r(0,0,40,40,base),g); System.out.println("group multiply "+at(all,15,15)+" "+at(all,25,25));
    // canvas
    Canvas c=new Canvas(40,40); GraphicsContext gc=c.getGraphicsContext2D(); gc.setFill(base); gc.fillRect(0,0,30,30); gc.setGlobalBlendMode(BlendMode.ADD); gc.setFill(top); gc.fillRect(20,20,20,20);
    all=new Group(r(0,0,40,40,Color.BLUE),c); System.out.println("canvas "+at(all,25,25)+" "+at(all,35,35));
    gc.setGlobalBlendMode(BlendMode.SRC_OVER); gc.applyEffect(new ColorAdjust(0,-1,0,0)); System.out.println("applied "+at(all,5,5)+" "+at(all,25,25)+" global "+gc.getEffect(null));
    gc.setEffect(new DropShadow(BlurType.ONE_PASS_BOX,Color.RED,0,0,5,5)); gc.setFill(Color.LIME); gc.fillRect(2,2,8,8); System.out.println("shadow "+at(all,5,5)+" "+at(all,12,12)+" "+gc.getEffect(null));
    gc.setEffect(null); gc.beginPath(); gc.rect(0,0,10,10); gc.translate(20,20); System.out.println("inpath "+gc.isPointInPath(5,5)+" "+gc.isPointInPath(25,25)+" "+gc.isPointInPath(-15,-15)); gc.rect(0,0,5,5); System.out.println(gc.isPointInPath(22,22)+" "+gc.isPointInPath(2,2));
    gc.getPixelWriter().setColor(3,3,Color.TRANSPARENT); gc.getPixelWriter().setColor(4,4,Color.YELLOW); System.out.println("writer "+at(all,3,3)+" "+at(all,4,4)+" "+gc.getFontSmoothingType()+" "+gc.isImageSmoothing()+" "+gc.getGlobalBlendMode()+" "+new Text().getFontSmoothingType()+" "+gc.getPixelWriter().getPixelFormat().getType());
    gc=new Canvas(100,60).getGraphicsContext2D(); gc.setFont(f); gc.setStroke(Color.RED); gc.setLineWidth(3); gc.strokeText("H",10,50); 
    SnapshotParameters p=new SnapshotParameters(); WritableImage w=gc.getCanvas().snapshot(p,null); for(int y=18;y<54;y+=2){ StringBuilder q=new StringBuilder(); for(int x=8;x<48;x++) q.append(w.getPixelReader().getColor(x,y).getSaturation()>0.5?'R':'.'); System.out.println(q); }
    Platform.exit();
  }
}
