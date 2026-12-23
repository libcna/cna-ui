import javafx.application.*; import javafx.scene.*; import javafx.scene.layout.*; import javafx.scene.input.*; import javafx.scene.robot.*; import javafx.stage.*;
public class ProbeDrag extends Application {
  public void start(Stage s){ Pane p=new Pane(); p.setPrefSize(200,200); p.addEventHandler(MouseEvent.ANY, e->System.out.println(e.getEventType()+" "+e.getButton()+" primary "+e.isPrimaryButtonDown())); s.setScene(new Scene(p)); s.setX(0); s.setY(0); s.show();
    new Thread(()->{ try{ Thread.sleep(800); Robot[] r=new Robot[1]; int[][] at={{50,50},{60,60},{90,90}}; for(int i=0;i<5;i++){ int k=i; Platform.runLater(()->{ if(r[0]==null) r[0]=new Robot(); if(k==1) r[0].mousePress(MouseButton.PRIMARY); else if(k==4) r[0].mouseRelease(MouseButton.PRIMARY); else r[0].mouseMove(at[k==0?0:k-1][0],at[k==0?0:k-1][1]); }); Thread.sleep(200);} Platform.exit(); }catch(Exception e){e.printStackTrace();} }).start(); }
  public static void main(String[] a){ launch(a); } }
