import javafx.application.*; import javafx.scene.canvas.*; import javafx.scene.image.*; import javafx.scene.paint.*; import javafx.stage.*;
public class ProbeWriter extends Application {
  static void t(String n, Runnable r){ try { r.run(); System.out.println(n+" ok"); } catch(Throwable e){ System.out.println(n+" "+e); } }
  public void start(Stage st) throws Exception {
    PixelWriter w=new Canvas(10,10).getGraphicsContext2D().getPixelWriter();
    t("out",()->w.setArgb(20,20,-1)); t("negative",()->w.setColor(-1,0,Color.RED)); t("block",()->w.setPixels(5,5,20,20,PixelFormat.getIntArgbInstance(),new int[400],0,20));
    int[] pal={0xff112233,0x80ff0000}; PixelFormat<java.nio.ByteBuffer> f=PixelFormat.createByteIndexedInstance(pal), g=PixelFormat.createByteIndexedPremultipliedInstance(pal);
    java.nio.ByteBuffer b=java.nio.ByteBuffer.wrap(new byte[]{0,1,5,(byte)200});
    for(int i=0;i<4;i++){int k=i; t("argb"+i,()->System.out.printf("%08x %08x%n",f.getArgb(b,k,0,2),g.getArgb(b,k,0,2)));}
    System.out.println(f.getType()+" "+f.isPremultiplied()+" "+g.isPremultiplied()+" "+f.isWritable());
    WritableImage i=new WritableImage(4,1); i.getPixelWriter().setPixels(0,0,4,1,f,new byte[]{0,1,5,(byte)200},0,4); for(int x=0;x<4;x++) System.out.printf("%08x ",i.getPixelReader().getArgb(x,0)); System.out.println();
    System.out.printf("%08x%n",PixelFormat.getIntArgbPreInstance().getArgb(java.nio.IntBuffer.wrap(new int[]{0x80402010}),0,0,1));
    Platform.exit(); } }
