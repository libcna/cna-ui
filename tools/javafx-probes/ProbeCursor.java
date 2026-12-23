import javafx.application.*; import javafx.scene.*; import javafx.scene.image.*; import javafx.scene.control.*; import javafx.stage.*; import javafx.geometry.*;
public class ProbeCursor extends Application {
  static void t(String n, java.util.concurrent.Callable<?> r){ try { System.out.println(n+" -> "+r.call()); } catch(Throwable e){ System.out.println(n+" !! "+e); } }
  public void start(Stage st) throws Exception {
    for (String s : new String[]{"HAND","hand","E_RESIZE","e-resize","DEFAULT","NONE","foo","","file:/nothing.png"}) t("'"+s+"'",()->Cursor.cursor(s)+" same "+(Cursor.cursor(s)==Cursor.HAND));
    t("null",()->Cursor.cursor(null));
    WritableImage i=new WritableImage(16,8);
    for (double[] h : new double[][]{{3,4},{-2,-2},{16,8},{50,50}}) t("hot "+h[0],()->{ImageCursor c=new ImageCursor(i,h[0],h[1]); return c.getHotspotX()+" "+c.getHotspotY()+" "+c;});
    t("empty",()->new ImageCursor().getImage()+" "+new ImageCursor(null).getHotspotX()+" "+new ImageCursor(null,3,4).getHotspotX());
    t("best",()->ImageCursor.getBestSize(20,30)+" "+ImageCursor.getBestSize(500,30)+" "+ImageCursor.getBestSize(0,0)+" "+ImageCursor.getMaximumColors());
    t("choose none",()->ImageCursor.chooseBestCursor(new Image[0],1,1));
    t("choose",()->{ImageCursor c=ImageCursor.chooseBestCursor(new Image[]{i,new WritableImage(32,32),new WritableImage(64,64)},4,4); return c.getImage().getWidth()+" "+c.getHotspotX()+" "+c.getHotspotY();});
    PopupControl p=new PopupControl(); System.out.println(p.getPrefWidth()+" "+p.getMinWidth()+" "+p.getMaxWidth()+" "+p.getId()+" "+p.getStyle()+" "+p.getStyleClass()+" "+p.prefWidth(-1));
    Label l=new Label("x"); l.setMinSize(50,20); p.setSkin(new Skin<PopupControl>(){ public PopupControl getSkinnable(){return p;} public Node getNode(){return l;} public void dispose(){} });
    System.out.println(p.prefWidth(-1)+" "+p.minWidth(-1)+" "+p.maxWidth(-1)+" "+p.prefHeight(-1)); p.setPrefSize(200,100); st.setScene(new Scene(new javafx.scene.layout.StackPane(),300,300)); st.show(); p.show(st); System.out.println(p.getWidth()+" "+p.getHeight()+" "+p.prefWidth(-1)+" "+l.getWidth());
    TextField f=new TextField("abc"); System.out.println(f.getCharacters()+" "+TextArea.DEFAULT_PREF_ROW_COUNT+" "+TextArea.DEFAULT_PREF_COLUMN_COUNT+" "+ImageView.SMOOTH_DEFAULT);
    Platform.exit(); } }
