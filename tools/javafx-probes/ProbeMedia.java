import javafx.application.*; import javafx.scene.*; import javafx.scene.layout.*; import javafx.scene.media.*; import javafx.stage.*; import javafx.util.Duration; import javafx.animation.*;
public class ProbeMedia extends Application {
  long t0=System.currentTimeMillis(); MediaPlayer p;
  void say(String s){ System.out.println(String.format("%5d ms %-22s status=%s time=%.0f count=%d", System.currentTimeMillis()-t0, s, p.getStatus(), p.getCurrentTime().toMillis(), p.getCurrentCount())); }
  public void start(Stage stage) {
    stage.setScene(new Scene(new Pane(),100,100)); stage.show();
    Media m=new Media(new java.io.File("tone.wav").toURI().toString());
    System.out.println("media duration at once "+m.getDuration()+" source "+m.getSource().startsWith("file:"));
    p=new MediaPlayer(m); say("created");
    p.setOnReady(()->{ say("onReady"); System.out.println("  duration "+m.getDuration().toMillis()+" total "+p.getTotalDuration().toMillis()+" cycleDuration "+p.getCycleDuration().toMillis()+" volume "+p.getVolume()+" rate "+p.getRate()+" balance "+p.getBalance()+" cycleCount "+p.getCycleCount()+" autoPlay "+p.isAutoPlay()); });
    p.setOnPlaying(()->say("onPlaying")); p.setOnPaused(()->say("onPaused")); p.setOnStopped(()->say("onStopped")); p.setOnEndOfMedia(()->say("onEndOfMedia")); p.setOnRepeat(()->say("onRepeat")); p.setOnError(()->System.out.println("onError "+p.getError())); p.setOnHalted(()->say("onHalted"));
    p.statusProperty().addListener((o,a,b)->say("status "+a+"->"+b));
    p.play(); say("after play()");
    Timeline tl=new Timeline(
      new KeyFrame(Duration.millis(600), e->{ say("t600: pause()"); p.pause(); }),
      new KeyFrame(Duration.millis(900), e->{ say("t900: play()"); p.play(); }),
      new KeyFrame(Duration.millis(2200), e->{ say("t2200 after end"); p.play(); say("play() after end"); }),
      new KeyFrame(Duration.millis(2600), e->{ say("t2600: seek(0)"); p.seek(Duration.ZERO); }),
      new KeyFrame(Duration.millis(3100), e->{ say("t3100: stop()"); p.stop(); }),
      new KeyFrame(Duration.millis(3400), e->{ say("t3400: cycleCount 2, play()"); p.setCycleCount(2); p.play(); }),
      new KeyFrame(Duration.millis(6200), e->{ say("t6200"); p.setVolume(0.5); p.setMute(true); say("volume/mute "+p.getVolume()+" "+p.isMute()); p.dispose(); say("after dispose()"); }),
      new KeyFrame(Duration.millis(6500), e->{ say("t6500"); try { p.play(); say("play after dispose"); } catch(Exception x){ System.out.println("exception "+x); } Platform.exit(); }));
    tl.play();
  }
  public static void main(String[] a){launch(a);}
}
