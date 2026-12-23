import javafx.application.*; import javafx.concurrent.*; import javafx.stage.*; import javafx.util.Duration;
public class ProbeTask extends Application {
  static void p(String s){System.out.println(s);}
  static void watch(String n, Worker<?> w){ w.stateProperty().addListener((o,a,b)->p("  "+n+" "+b+" run="+w.isRunning()+" val="+w.getValue()+" exc="+w.getException()+" prog="+w.getProgress()+" work="+w.getWorkDone()+"/"+w.getTotalWork()+" msg="+w.getMessage()));}
  public void start(Stage st) throws Exception {
    Task<Integer> t=new Task<>(){ protected Integer call() throws Exception { updateMessage("m");updateTitle("t"); updateProgress(3,10); updateValue(7); Thread.sleep(50); updateProgress(20,10); return 42;} protected void succeeded(){p("  succeeded() "+getState());} protected void running(){p("  running()");} protected void scheduled(){p("  scheduled()");}};
    p("new "+t.getState()+" "+t.getProgress()+" "+t.getWorkDone()+"/"+t.getTotalWork()+" ["+t.getMessage()+"]["+t.getTitle()+"] "+t.getValue());
    watch("t",t); t.setOnSucceeded(e->{p("  onSucceeded "+t.getValue()+" "+e.getEventType()+" src="+(e.getSource()==t)); next();}); t.setOnRunning(e->p("  onRunning")); t.setOnScheduled(e->p("  onScheduled"));
    new Thread(t).start();
  }
  void next(){
    Task<Integer> f=new Task<>(){ protected Integer call() throws Exception { throw new Exception("bad"); }}; watch("f",f); f.setOnFailed(e->{p("  onFailed"); third();}); new Thread(f).start();
  }
  int n=0;
  void third(){
    Task<Integer> c=new Task<>(){ protected Integer call() throws Exception { while(!isCancelled()) try{Thread.sleep(10);}catch(InterruptedException e){p("  interrupted "+isCancelled());} return 1; }}; watch("c",c); c.setOnCancelled(e->p("  onCancelled"));
    new Thread(c).start(); try{Thread.sleep(50);}catch(Exception e){} p("cancel "+c.cancel()+" "+c.getState()+" again "+c.cancel());
    Task<Integer> r=new Task<>(){ protected Integer call(){return 1;}}; p("cancel ready "+r.cancel()+" "+r.getState()); r.run(); p("run after "+r.getState());
    Service<Integer> s=new Service<>(){ protected Task<Integer> createTask(){ p("  createTask"); return new Task<>(){ protected Integer call() throws Exception{ updateProgress(1,2); updateMessage("x"); Thread.sleep(20); return ++n; }}; }};
    watch("s",s); p("service "+s.getState()); s.start(); p("started "+s.getState()); try{s.start();}catch(Exception e){p(""+e);} try{s.reset();}catch(Exception e){p(""+e);}
    s.setOnSucceeded(e->{ if(n==1){ try{s.start();}catch(Exception x){p(""+x);} s.restart(); } else { s.reset(); p("reset "+s.getState()+" "+s.getValue()+" ["+s.getMessage()+"] "+s.getProgress()); sched(); }});
  }
  int m=0;
  void sched(){
    ScheduledService<Integer> q=new ScheduledService<>(){ protected Task<Integer> createTask(){ return new Task<>(){ protected Integer call() throws Exception{ m++; if(m==2) throw new Exception("e2"); return m; }}; }};
    p("sched period="+q.getPeriod()+" delay="+q.getDelay()+" restart="+q.getRestartOnFailure()+" max="+q.getMaximumFailureCount()+" cum="+q.getCumulativePeriod()+" maxcum="+q.getMaximumCumulativePeriod()+" lin="+(q.getBackoffStrategy()==ScheduledService.LOGARITHMIC_BACKOFF_STRATEGY));
    q.setPeriod(Duration.millis(30)); q.stateProperty().addListener((o,a,b)->{p("  q "+b+" last="+q.getLastValue()+" val="+q.getValue()+" fails="+q.getCurrentFailureCount()+" cum="+q.getCumulativePeriod()); if(m==4&&b==Worker.State.SUCCEEDED) Platform.runLater(()->{q.cancel(); p("cancelled "+q.getState()); Platform.exit();});}); q.start();
  }
  public static void main(String[] a){launch(a);}
}
