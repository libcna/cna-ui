import javafx.application.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.stage.*;
public class ProbePrompt extends Application {
  public void start(Stage stage) {
    TextField a=new TextField(), b=new TextField(); a.setPromptText("p"); b.setPromptText("q"); TextArea c=new TextArea(); c.setPromptText("r"); ComboBox<String> d=new ComboBox<>(); d.setEditable(true); d.setPromptText("s"); PasswordField e=new PasswordField(); e.setPromptText("t");
    stage.setScene(new Scene(new VBox(a,b,c,d,e),200,300)); stage.show(); a.requestFocus();
    Platform.runLater(()->{ System.out.println("focused "+a.isFocused()+" fill "+a.getPromptTextFill()+" other "+b.getPromptTextFill()+" area "+c.getPromptTextFill()+" pw "+e.getPromptTextFill()+" combo "+d.getEditor().getPromptTextFill());
      c.requestFocus(); Platform.runLater(()->{ System.out.println("area focused "+c.getPromptTextFill()+" first now "+a.getPromptTextFill()); d.requestFocus(); Platform.runLater(()->{System.out.println("combo focused "+d.getEditor().getPromptTextFill()+" "+d.getEditor().isFocused()); Platform.exit();}); }); });
  }
  public static void main(String[] a){launch(a);}
}
