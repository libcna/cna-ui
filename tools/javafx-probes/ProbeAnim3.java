import javafx.animation.*; import javafx.application.*; import javafx.beans.property.*; import javafx.scene.shape.*; import javafx.stage.*; import javafx.util.Duration; import javafx.scene.paint.*;
public class ProbeAnim3 extends Application {
  static void p(String s){System.out.println(s);} static Duration ms(double d){return Duration.millis(d);}
  public void start(Stage stage){
    DoubleProperty x=new SimpleDoubleProperty(0);
    Timeline t=new Timeline(new KeyFrame(Duration.ZERO,e->p("  zero kf"),new KeyValue(x,9))); t.setOnFinished(e->p("  zero fin "+x.get()+" "+t.getStatus())); t.play(); p("zero dur "+x.get()+" "+t.getStatus());
    Rectangle r=new Rectangle(10,10); FadeTransition f=new FadeTransition(Duration.ZERO,r); f.setToValue(0.2); f.setOnFinished(e->p("  fade fin")); f.play(); p("fade0 "+r.getOpacity()+" "+f.getStatus());
    ObjectProperty<Paint> pt=new SimpleObjectProperty<>(Color.RED); Timeline c=new Timeline(new KeyFrame(ms(100),new KeyValue(pt,Color.BLUE))); c.play();c.pause();c.jumpTo(ms(50)); p("paint "+pt.get()); c.stop();
    ParallelTransition a=new ParallelTransition(new PauseTransition(ms(10))); try{new SequentialTransition(a.getChildren().get(0));p("two parents ok");}catch(Exception e){p("two parents "+e);}
    try{a.getChildren().add(a);p("self ok");}catch(Exception e){p("self "+e);}
    Circle ci=new Circle(50,50,20); ci.setTranslateX(100); PathTransition q=new PathTransition(ms(100),ci,r); q.setInterpolator(Interpolator.LINEAR); r.setLayoutX(1000); q.play();q.pause();for(int i:new int[]{0,25,50}){q.jumpTo(ms(i));p("circle "+i+" "+r.getTranslateX()+","+r.getTranslateY());} q.stop();
    x.set(0); Timeline u=new Timeline(new KeyFrame(ms(60),new KeyValue(x,60))); u.setOnFinished(e->{p("  u fin "+x.get()); u.setOnFinished(g->{p("  u rev fin "+x.get()+" "+u.getCurrentTime()); Platform.exit();}); u.setRate(-1); u.play(); p("rev after fin "+u.getCurrentTime());}); u.play();
  }
  public static void main(String[] a){launch(a);}
}
