import javafx.application.*; import javafx.scene.*; import javafx.scene.image.*; import javafx.scene.layout.*; import javafx.scene.paint.*; import javafx.scene.shape.*; import javafx.geometry.*; import javafx.stage.*;
public class ProbeBorders extends Application {
  static void dump(String name, Region r, double w, double h){
    r.resize(w,h); r.setPrefSize(w,h); r.setMinSize(w,h);
    Group g=new Group(r); Scene s=new Scene(g,w,h,Color.WHITE); g.applyCss(); g.layout();
    SnapshotParameters p=new SnapshotParameters(); p.setFill(Color.WHITE); p.setViewport(new Rectangle2D(0,0,w,h));
    WritableImage i=r.snapshot(p,null); System.out.println("== "+name+" insets "+r.getInsets()+" border "+(r.getBorder()==null?null:r.getBorder().getInsets()+" outsets "+r.getBorder().getOutsets()));
    var pr=i.getPixelReader();
    for(int y=0;y<h;y++){ StringBuilder b=new StringBuilder(); for(int x=0;x<w;x++){ Color c=pr.getColor(x,y); double d=1-c.getBrightness(); String ch; if(c.getSaturation()<0.1) ch=c.getBrightness()>0.95?".":c.getBrightness()>0.5?"-":"#"; else { double hue=c.getHue(); ch=hue<30||hue>330?"R":hue<90?"Y":hue<180?"G":"B"; if(c.getSaturation()<0.6) ch=ch.toLowerCase(); } b.append(ch);} System.out.println(b);}
  }
  static Region css(String c){ Region r=new Region(); r.setStyle(c); return r; }
  public void start(Stage st) throws Exception {
    WritableImage im=new WritableImage(9,9); var pw=im.getPixelWriter();
    for(int y=0;y<9;y++)for(int x=0;x<9;x++){ int cx=x/3,cy=y/3; Color c= cx==1&&cy==1?Color.YELLOW: cx==1?Color.LIME: cy==1?Color.BLUE: Color.RED; if((cx==1&&cy!=1&&x==4)||(cy==1&&cx!=1&&y==4)) c=Color.BLACK; pw.setColor(x,y,c);}
    for (BorderRepeat rep : BorderRepeat.values()) for (boolean f : new boolean[]{false,true}) {
      Region r=new Region(); r.setBorder(new Border(new BorderImage(im,new BorderWidths(3),Insets.EMPTY,new BorderWidths(3),f,rep,rep)));
      if(!f||rep==BorderRepeat.STRETCH) dump(rep+" "+f,r,20,14); }
    Region r=new Region(); r.setBorder(new Border(new BorderImage(im,new BorderWidths(5),new Insets(1),new BorderWidths(1/3.0,1/3.0,1/3.0,1/3.0,true,true,true,true),false,BorderRepeat.STRETCH,BorderRepeat.STRETCH))); dump("scaled",r,20,14);
    r=new Region(); r.setBorder(new Border(new BorderImage(im,BorderWidths.DEFAULT,Insets.EMPTY,BorderWidths.DEFAULT,false,BorderRepeat.STRETCH,BorderRepeat.STRETCH))); dump("default widths",r,12,8);
    dump("styles per side",css("-fx-border-color: red; -fx-border-width: 2; -fx-border-style: solid none dashed dotted;"),24,16);
    dump("dashes",css("-fx-border-color: red; -fx-border-width: 2; -fx-border-style: segments(4,2) line-cap butt;"),24,12);
    dump("dashes phase",css("-fx-border-color: red; -fx-border-width: 2; -fx-border-style: segments(4,2) phase 2 line-cap butt;"),24,12);
    dump("centered",css("-fx-border-color: red; -fx-border-width: 2; -fx-border-insets: 4; -fx-border-style: solid centered;"),24,16);
    dump("outside",css("-fx-border-color: red; -fx-border-width: 2; -fx-border-insets: 4; -fx-border-style: solid outside;"),24,16);
    dump("inside",css("-fx-border-color: red; -fx-border-width: 2; -fx-border-insets: 4; -fx-border-style: solid inside;"),24,16);
    dump("percent",css("-fx-border-color: red; -fx-border-width: 10% 20%;"),20,20);
    r=css("-fx-border-style: segments(4,2) phase 2 line-cap round line-join round centered; -fx-border-color:red;"); dump("x",r,12,12); var s=r.getBorder().getStrokes().get(0).getTopStyle(); System.out.println(s.getType()+" "+s.getLineCap()+" "+s.getLineJoin()+" "+s.getMiterLimit()+" "+s.getDashOffset()+" "+s.getDashArray());
    s=new BorderStroke(Color.RED,null,null,null).getTopStyle(); System.out.println(s+" "+new BorderStroke(Color.RED,null,null,null).getWidths().getTop()+" "+new BorderStroke(Color.RED,BorderStrokeStyle.SOLID,null,null).getRadii());
    var bi=new BorderImage(im,null,null,null,false,null,null); System.out.println(bi.getWidths().getTop()+" "+bi.getSlices().isTopAsPercentage()+" "+bi.getSlices().getTop()+" "+bi.getRepeatX()+" "+bi.getRepeatY());
    Region a=new Region(); a.setBackground(new Background(new BackgroundImage(im,BackgroundRepeat.NO_REPEAT,BackgroundRepeat.NO_REPEAT,new BackgroundPosition(Side.RIGHT,2,false,Side.BOTTOM,0.25,true),BackgroundSize.DEFAULT))); dump("position",a,20,18);
    Platform.exit();
  }
}
