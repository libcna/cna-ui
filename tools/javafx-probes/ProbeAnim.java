import javafx.animation.*; import javafx.application.*; import javafx.beans.property.*; import javafx.scene.*; import javafx.scene.layout.*; import javafx.scene.shape.*; import javafx.stage.*; import javafx.util.Duration; import javafx.scene.paint.Color;
public class ProbeAnim extends Application {
  static void p(String s){System.out.println(s);}
  static String st(Animation a){return a.getStatus()+" t="+a.getCurrentTime()+" r="+a.getCurrentRate();}
  public void start(Stage stage){
    double[] ts={0,0.1,0.2,0.25,0.5,0.75,0.8,0.9,1};
    Interpolator[] is={Interpolator.LINEAR,Interpolator.DISCRETE,Interpolator.EASE_BOTH,Interpolator.EASE_IN,Interpolator.EASE_OUT,Interpolator.SPLINE(0.25,0.1,0.25,1),Interpolator.SPLINE(0.9,0,0.1,1)};
    String[] n={"LIN","DISC","BOTH","IN","OUT","SPL","SPL2"};
    for(int i=0;i<is.length;i++){StringBuilder b=new StringBuilder(n[i]);for(double t:ts)b.append(" ").append(is[i].interpolate(0.0,1.0,t));p(b.toString());}
    p("int "+Interpolator.LINEAR.interpolate(0,3,0.5)+" "+Interpolator.LINEAR.interpolate(0,-3,0.5)+" bool "+Interpolator.LINEAR.interpolate(false,true,0.99)+" "+Interpolator.LINEAR.interpolate(false,true,1)+" str "+Interpolator.LINEAR.interpolate((Object)"a",(Object)"b",0.5));
    try{Interpolator.SPLINE(2,0,0,0);}catch(Exception e){p(""+e);}
    DoubleProperty x=new SimpleDoubleProperty(5);
    Timeline t=new Timeline(new KeyFrame(Duration.millis(100),e->p("  kf100 x="+x.get()),new KeyValue(x,100)),new KeyFrame(Duration.millis(200),"end",e->p("  kf200 x="+x.get()),new KeyValue(x,300)));
    t.setOnFinished(e->p("  finished x="+x.get()));
    p("new "+st(t)+" cyc="+t.getCycleDuration()+" tot="+t.getTotalDuration()+" cues="+t.getCuePoints()+" rate="+t.getRate()+" delay="+t.getDelay()+" cc="+t.getCycleCount()+" ar="+t.isAutoReverse()+" tf="+t.getTargetFramerate());
    t.jumpTo(Duration.millis(50)); p("jump stopped x="+x.get()+" "+st(t));
    t.jumpTo("end"); p("jump end "+st(t)+" x="+x.get());
    t.stop(); p("stop "+st(t)+" x="+x.get());
    x.set(5); t.play(); p("play "+st(t)+" x="+x.get()); t.pause(); p("pause "+st(t));
    t.jumpTo(Duration.millis(50)); p("jump paused 50 x="+x.get()+" "+st(t));
    t.jumpTo(Duration.millis(150)); p("jump paused 150 x="+x.get()+" "+st(t));
    t.jumpTo(Duration.millis(900)); p("jump paused 900 x="+x.get()+" "+st(t));
    t.jumpTo("start"); p("jump start x="+x.get()+" "+st(t));
    t.setRate(-1); p("rate-1 "+st(t)); t.play(); p("play rev at 0 "+st(t)); 
    t.stop(); p("stopped "+st(t)); t.play(); p("play rev "+st(t)); t.stop(); t.setRate(1);
    t.setCycleCount(3); t.setAutoReverse(true); p("tot3 "+t.getTotalDuration()); t.playFrom(Duration.millis(250)); p("from250 "+st(t)+" x="+x.get()); t.pause(); t.jumpTo(Duration.millis(250)); p("j250 "+st(t)+" x="+x.get());
    t.jumpTo(Duration.millis(400)); p("j400 "+st(t)+" x="+x.get()); t.jumpTo(Duration.millis(600)); p("j600 "+st(t)+" x="+x.get());
    t.stop(); t.setCycleCount(-1); p("indef "+t.getTotalDuration());
    try{t.setCycleCount(0);p("cc0 "+t.getCycleCount());}catch(Exception e){p(""+e+" cc="+t.getCycleCount());}
    try{t.setDelay(Duration.millis(-1));}catch(Exception e){p(""+e+" delay="+t.getDelay());}
    Timeline em=new Timeline(); em.setOnFinished(e->p("  empty finished")); em.play(); p("empty play "+st(em));
    Rectangle r=new Rectangle(10,10); 
    TranslateTransition tt=new TranslateTransition(Duration.millis(100),r); p("tt def from="+tt.getFromX()+" to="+tt.getToX()+" by="+tt.getByX()+" ip="+(tt.getInterpolator()==Interpolator.EASE_BOTH)+" dflt="+new TranslateTransition().getDuration());
    tt.setByX(50); r.setTranslateX(10); tt.setInterpolator(Interpolator.LINEAR); tt.play(); tt.pause(); tt.jumpTo(Duration.millis(50)); p("tt by x="+r.getTranslateX()); tt.stop(); p("after stop "+r.getTranslateX());
    FadeTransition ft=new FadeTransition(Duration.millis(100),r); ft.setFromValue(1.0); ft.setToValue(-3); ft.play(); ft.pause(); ft.jumpTo(Duration.millis(100)); p("fade "+r.getOpacity()); ft.stop();
    try{new FadeTransition(Duration.millis(10)).play(); p("fade no node ok");}catch(Exception e){p("no node "+e);}
    SequentialTransition sq=new SequentialTransition(new PauseTransition(Duration.millis(100)),new TranslateTransition(Duration.millis(200),r)); p("seq "+sq.getCycleDuration()+" "+sq.getTotalDuration());
    ((Transition)sq.getChildren().get(1)).setRate(2); p("seq rate2 "+sq.getCycleDuration()); sq.getChildren().get(1).setDelay(Duration.millis(30)); p("seq delay "+sq.getCycleDuration());
    ParallelTransition pr=new ParallelTransition(new PauseTransition(Duration.millis(100)),new PauseTransition(Duration.millis(300))); p("par "+pr.getCycleDuration());
    try{sq.getChildren().get(0).play();p("child play ok");}catch(Exception e){p("child play "+e);}
    try{pr.play();pr.getChildren().get(0).setCycleCount(-1);}catch(Exception e){p("par indef "+e);} pr.stop();
    Path path=new Path(new MoveTo(0,0),new LineTo(100,0),new LineTo(100,100)); PathTransition pt=new PathTransition(Duration.millis(100),path,r); pt.setInterpolator(Interpolator.LINEAR); pt.setOrientation(PathTransition.OrientationType.ORTHOGONAL_TO_TANGENT);
    r.setTranslateX(0); pt.play();pt.pause(); for(int q:new int[]{0,25,50,75,100}){pt.jumpTo(Duration.millis(q)); p("path "+q+" "+r.getTranslateX()+","+r.getTranslateY()+" rot "+r.getRotate());} pt.stop();
    FillTransition fl=new FillTransition(Duration.millis(100),r,Color.RED,Color.BLUE); fl.setInterpolator(Interpolator.LINEAR); fl.play();fl.pause();fl.jumpTo(Duration.millis(50)); p("fill "+r.getFill()); fl.stop();
    RotateTransition ro=new RotateTransition(Duration.millis(100),r); p("rot axis "+ro.getAxis()+" ps="+pt.getDuration());
    stage.setScene(new Scene(new Pane(r),100,100)); stage.show();
    x.set(5); Timeline u=new Timeline(new KeyFrame(Duration.millis(100),e->p("  u100 "+x.get()),new KeyValue(x,100)),new KeyFrame(Duration.millis(200),e->p("  u200 "+x.get()),new KeyValue(x,300))); u.setCycleCount(2); u.setAutoReverse(true); u.statusProperty().addListener((o,a,b)->p("  status "+b)); 
    u.setOnFinished(e->{p("  fin "+st(u)+" x="+x.get()); x.set(7); Timeline v=new Timeline(new KeyFrame(Duration.ZERO,new KeyValue(x,20)),new KeyFrame(Duration.millis(60),new KeyValue(x,40))); v.setDelay(Duration.millis(100)); v.play(); p("delayed "+st(v)+" x="+x.get()); v.setOnFinished(f->{p("  vfin "+st(v)+" x="+x.get()); Platform.exit();});});
    u.play(); p("u after play "+st(u));
  }
  public static void main(String[] a){launch(a);}
}
