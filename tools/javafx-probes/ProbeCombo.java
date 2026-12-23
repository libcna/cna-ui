import javafx.application.*; import javafx.collections.*; import javafx.event.*; import javafx.geometry.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.input.*; import javafx.scene.layout.*; import javafx.stage.*; import java.util.*;
public class ProbeCombo extends Application {
  static void p(String n, Object v){ System.out.println(n+" = "+v); }
  static void tree(Node n,int d){ System.out.println("  ".repeat(d)+n.getClass().getSimpleName()+" "+n.getStyleClass()+" "+n.getPseudoClassStates()+" "+(n instanceof Region r? r.getWidth()+"x"+r.getHeight():"")); if(n instanceof Parent q && d<5) for(Node c:q.getChildrenUnmodifiable()) tree(c,d+1); }
  public void start(Stage s){ VBox root=new VBox(); root.setAlignment(Pos.TOP_LEFT); s.setScene(new Scene(root,500,800)); s.show();
    ComboBox<String> c=new ComboBox<>(FXCollections.observableArrayList("a","b","c")); root.getChildren().add(c); c.setValue("b"); c.setOnAction(e->p(" action",c.getValue())); root.applyCss(); root.layout(); tree(c,0);
    c.getItems().remove("b"); p("remove selected", c.getValue()+" "+c.getSelectionModel().getSelectedIndex()); c.setValue("a"); c.getItems().remove("a"); p("remove first selected", c.getValue()+" "+c.getSelectionModel().getSelectedIndex()); c.getItems().add(0,"n"); p("insert", c.getValue()+" "+c.getSelectionModel().getSelectedIndex());
    c.getSelectionModel().select(0); c.setPromptText("prompt"); c.setValue(null); root.layout(); p("null idx",c.getSelectionModel().getSelectedIndex()); tree(c,0);
    ComboBox<String> e=new ComboBox<>(FXCollections.observableArrayList("a","b","c")); e.setEditable(true); root.getChildren().add(e); root.applyCss(); root.layout(); tree(e,0); e.show(); p("shown",e.isShowing());
    ChoiceBox<String> h=new ChoiceBox<>(FXCollections.observableArrayList("a","b")); h.setValue("a"); root.getChildren().add(h); root.applyCss(); root.layout(); tree(h,0); h.getItems().add(0,"z"); p("choice insert",h.getValue()+" "+h.getSelectionModel().getSelectedIndex());
    Spinner<Integer> sp=new Spinner<>(0,10,5); root.getChildren().add(sp); root.applyCss(); root.layout(); tree(sp,0); p("editor pref cols",sp.getEditor().getPrefColumnCount()+" focusTrav "+sp.isFocusTraversable()+" "+sp.getEditor().isFocusTraversable()); sp.requestFocus(); p("focused",sp.isFocused()+" editor "+sp.getEditor().isFocused()+" owner "+s.getScene().getFocusOwner().getClass());
    ListView<String> l=new ListView<>(FXCollections.observableArrayList("a","b")); l.setOrientation(Orientation.HORIZONTAL); p("hl pref",l.prefWidth(-1)+"x"+l.prefHeight(-1)+" "+l.getPseudoClassStates()); root.getChildren().add(l); root.applyCss(); root.layout(); p("hl pref",l.prefWidth(-1)+"x"+l.prefHeight(-1)+" "+l.getPseudoClassStates()+" min "+l.minWidth(-1)+"x"+l.minHeight(-1));
    Platform.exit(); }
  public static void main(String[] a){ launch(a); }
}
