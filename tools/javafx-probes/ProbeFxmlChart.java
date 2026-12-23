import javafx.application.*; import javafx.fxml.*; import javafx.scene.*; import javafx.stage.*; import javafx.scene.chart.*; import java.io.*;
public class ProbeFxmlChart extends Application {
  static void t(String s){ String h="<?import javafx.scene.chart.*?><?import javafx.scene.effect.*?><?import javafx.collections.*?><?import java.lang.*?>";
    try { Object o=new FXMLLoader().load(new ByteArrayInputStream((h+s).getBytes())); System.out.println("ok "+o.getClass());
      if(o instanceof XYChart c){ for(Object x:c.getData()){ XYChart.Series q=(XYChart.Series)x; System.out.println(q.getName()); for(Object d:q.getData()) System.out.println(((XYChart.Data)d).getXValue()+" "+((XYChart.Data)d).getYValue()+" "+((XYChart.Data)d).getYValue().getClass()); } }
      if(o instanceof PieChart p) System.out.println(p.getData()); 
    } catch(Throwable e){ Throwable c=e; while(c.getCause()!=null)c=c.getCause(); System.out.println("ERR "+e.getMessage()+" / "+c); } }
  public void start(Stage s){
    String ns=" xmlns:fx='http://javafx.com/fxml/1'";
    String ax="<xAxis><CategoryAxis label='x'/></xAxis><yAxis><NumberAxis label='y'/></yAxis>";
    t("<LineChart title='T'"+ns+">"+ax+"</LineChart>");
    t("<LineChart title='T'"+ns+">"+ax+"<data><FXCollections fx:factory='observableArrayList'><XYChart.Series name='S'><data><FXCollections fx:factory='observableArrayList'><XYChart.Data XValue='A' YValue='5'/></FXCollections></data></XYChart.Series></FXCollections></data></LineChart>");
    t("<LineChart title='T'"+ns+">"+ax+"<data><XYChart.Series name='S'><data><XYChart.Data XValue='A'><YValue><Double fx:value='5'/></YValue></XYChart.Data></data></XYChart.Series></data></LineChart>");
    t("<LineChart title='T'"+ns+">"+ax+"<XYChart.Series name='S'/></LineChart>");
    t("<LineChart"+ns+"/>");
    t("<PieChart"+ns+"><data><PieChart.Data name='a' pieValue='3'/></data></PieChart>");
    t("<PieChart"+ns+"><data><FXCollections fx:factory='observableArrayList'><PieChart.Data name='a' pieValue='3'/></FXCollections></data></PieChart>");
    Platform.exit(); }
  public static void main(String[] a){ launch(a);} }
