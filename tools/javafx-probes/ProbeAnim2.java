import javafx.animation.*; import javafx.application.*; import javafx.beans.property.*; import javafx.scene.shape.*; import javafx.stage.*; import javafx.util.Duration; 
public class ProbeAnim2 extends Application {
  static void p(String s){System.out.println(s);}
  static Duration ms(double d){return Duration.millis(d);}
  static void curve(String n,Interpolator a,Interpolator b){DoubleProperty x=new SimpleDoubleProperty(0);Timeline t=new Timeline(new KeyFrame(ms(0),new KeyValue(x,10,a)),new KeyFrame(ms(100),new KeyValue(x,20,b)));t.play();t.pause();StringBuilder s=new StringBuilder(n);for(int i:new int[]{0,25,50,75,100}){t.jumpTo(ms(i));s.append(" ").append(x.get());}p(s.toString());t.stop();}
  public void start(Stage stage){
    curve("tan/tan",Interpolator.TANGENT(ms(20),5,ms(20),16),Interpolator.TANGENT(ms(50),18,ms(10),30));
    curve("tan1/tan1",Interpolator.TANGENT(ms(20),16),Interpolator.TANGENT(ms(50),18));
    curve("lin/tan",Interpolator.LINEAR,Interpolator.TANGENT(ms(50),18));
    curve("tan/lin",Interpolator.TANGENT(ms(20),16),Interpolator.LINEAR);
    curve("ease/lin",Interpolator.EASE_BOTH,Interpolator.LINEAR);
    Rectangle r=new Rectangle(10,10);
    TranslateTransition a=new TranslateTransition(ms(100),r),b=new TranslateTransition(ms(100),r); a.setByX(50);b.setByX(30);a.setInterpolator(Interpolator.LINEAR);b.setInterpolator(Interpolator.LINEAR);
    SequentialTransition s=new SequentialTransition(a,b); s.setInterpolator(Interpolator.LINEAR); s.setCycleCount(2);
    a.setOnFinished(e->p("  a fin x="+r.getTranslateX()+" "+a.getStatus()+" b "+b.getStatus())); b.setOnFinished(e->p("  b fin x="+r.getTranslateX()+" "+b.getStatus()));
    s.play(); s.pause(); p("child status "+a.getStatus()+" "+b.getStatus()); 
    for(int i:new int[]{50,150,200,250,350,50}){s.jumpTo(ms(i)); p("seq "+i+" x="+r.getTranslateX()+" a "+a.getStatus()+" "+a.getCurrentTime()+" b "+b.getStatus()+" "+b.getCurrentTime());}
    s.stop(); p("stopped "+a.getStatus()+" "+b.getStatus()+" x="+r.getTranslateX()); r.setTranslateX(0);
    p("ip par "+(new ParallelTransition().getInterpolator()==Interpolator.LINEAR)+" "+(new SequentialTransition().getInterpolator()==Interpolator.EASE_BOTH));
    s.statusProperty().addListener((o,x,y)->p("  s "+y)); a.statusProperty().addListener((o,x,y)->p("  a "+y)); b.statusProperty().addListener((o,x,y)->p("  b "+y));
    s.setOnFinished(e->{p("  s fin x="+r.getTranslateX()); s.setOnFinished(null);
      TranslateTransition c=new TranslateTransition(ms(100),r); c.setByX(100); c.setCycleCount(2); c.setInterpolator(Interpolator.LINEAR); r.setTranslateX(0); 
      c.setOnFinished(f->{p("  c fin "+r.getTranslateX()); c.setOnFinished(g->{p("  c again "+r.getTranslateX()+" "+c.getCurrentTime()); 
        SimpleDoubleProperty q=new SimpleDoubleProperty(1); Timeline z=new Timeline(new KeyFrame(Duration.ZERO,h->p("  kf0"),new KeyValue(q,20)),new KeyFrame(ms(50),h->p("  kf50"),new KeyValue(q,40))); z.setCycleCount(2); z.play(); p("zero after play "+q.get()); z.setOnFinished(h->{p("  z fin");Platform.exit();}); }); c.play();}); c.play();});
    s.play();
  }
  public static void main(String[] a){launch(a);}
}
