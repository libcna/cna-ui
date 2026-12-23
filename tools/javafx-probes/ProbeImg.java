import javafx.application.*; import javafx.stage.*; import javafx.scene.*; import javafx.scene.layout.*; import javafx.scene.image.*; import javafx.scene.paint.*; import javafx.scene.shape.*;
public class ProbeImg extends Application { public static void main(String[] a){launch(a);} 
 public void start(Stage s) throws Exception { WritableImage w=new WritableImage(4,3); PixelReader r=w.getPixelReader(); PixelWriter p=w.getPixelWriter();
 System.out.println(r.getPixelFormat().getType()+" "+p.getPixelFormat().getType()+" "+r.getColor(0,0));
 p.setColor(1,1,Color.color(1,0.5,0,0.5)); System.out.println(Integer.toHexString(r.getArgb(1,1))+" "+r.getColor(1,1)); p.setArgb(0,0,0x80ff0000); System.out.println(Integer.toHexString(r.getArgb(0,0)));
 try{ r.getArgb(9,9);}catch(Exception e){System.out.println(e);} try{ p.setArgb(9,9,0);}catch(Exception e){System.out.println(e);} try{ new WritableImage(0,3);}catch(Exception e){System.out.println(e);}
 int[] b=new int[4]; r.getPixels(0,0,2,2,PixelFormat.getIntArgbInstance(),b,0,2); for(int v:b)System.out.print(Integer.toHexString(v)+" "); System.out.println();
 WritableImage c=new WritableImage(r,0,0,2,2); System.out.println(c.getWidth()+" "+c.getHeight()+" "+Integer.toHexString(c.getPixelReader().getArgb(0,0)));
 Rectangle q=new Rectangle(10,10,20.5,10); q.setFill(Color.RED); q.setTranslateX(5); Group g=new Group(q); WritableImage i=q.snapshot(null,null); System.out.println("snap "+i.getWidth()+"x"+i.getHeight()+" "+i.getPixelReader().getColor(0,0));
 SnapshotParameters sp=new SnapshotParameters(); System.out.println(sp.getFill()+" "+sp.getViewport()+" "+sp.getTransform()); sp.setFill(Color.TRANSPARENT); sp.setTransform(new javafx.scene.transform.Scale(2,2)); i=q.snapshot(sp,null); System.out.println("scaled "+i.getWidth()+"x"+i.getHeight());
 sp.setTransform(null); sp.setViewport(new javafx.geometry.Rectangle2D(0,0,40,30)); i=q.snapshot(sp,null); System.out.println("viewport "+i.getWidth()+"x"+i.getHeight()+" "+i.getPixelReader().getColor(16,12)+" "+i.getPixelReader().getColor(5,5));
 try{ q.snapshot(null,new WritableImage(3,3)); System.out.println("small ok"); }catch(Exception e){System.out.println(e);}
 Scene sc=new Scene(new StackPane(g),60,40); s.setScene(sc); i=sc.snapshot(null); System.out.println("scene "+i.getWidth()+"x"+i.getHeight());
 System.out.println(s.getMaxWidth()+" "+s.getFullScreenExitHint()+" "+s.getFullScreenExitKeyCombination()+" "+Window.getWindows().size()+" "+s.isForceIntegerRenderScale()+" "+s.getRenderScaleX()); s.setMaxWidth(300); s.show(); System.out.println(Window.getWindows().size()+" "+s.hasProperties()+" "+s.getUserData());
 Popup pop=new Popup(); System.out.println(pop.getAnchorLocation()+" "+pop.getAnchorX()); pop.getContent().add(new Rectangle(50,30)); pop.setAnchorLocation(PopupWindow.AnchorLocation.CONTENT_BOTTOM_RIGHT); pop.show(s,200,200); System.out.println(pop.getX()+" "+pop.getY()+" "+pop.getAnchorX()+" "+pop.getAnchorY()+" "+pop.getWidth()); pop.setAnchorX(210); System.out.println(pop.getX()+" "+pop.getAnchorX()); pop.setX(100); System.out.println(pop.getX()+" "+pop.getAnchorX()); 
 Platform.exit(); System.exit(0);} }
