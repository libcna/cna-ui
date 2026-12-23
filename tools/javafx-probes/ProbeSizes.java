import javafx.application.*; import javafx.collections.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.stage.*; import java.util.*;
public class ProbeSizes extends Application {
  public void start(Stage stage) {
    LinkedHashMap<String,Control> c=new LinkedHashMap<>();
    c.put("Button OK", new Button("OK")); c.put("Button Cancel", new Button("Cancel")); c.put("ToggleButton", new ToggleButton("Toggle")); c.put("CheckBox", new CheckBox("Check")); c.put("RadioButton", new RadioButton("Radio"));
    c.put("Label", new Label("Label")); c.put("Hyperlink", new Hyperlink("link")); c.put("TextField", new TextField()); c.put("PasswordField", new PasswordField()); c.put("TextArea", new TextArea());
    c.put("Spinner", new Spinner<Integer>(0,10,5)); ComboBox<String> e=new ComboBox<>(); c.put("ComboBox empty", e);
    ComboBox<String> f=new ComboBox<>(FXCollections.observableArrayList("One","Two","Three")); f.setValue("One"); c.put("ComboBox items", f);
    ComboBox<String> g=new ComboBox<>(FXCollections.observableArrayList("One","Two","Three")); g.setEditable(true); c.put("ComboBox editable", g);
    ChoiceBox<String> h=new ChoiceBox<>(FXCollections.observableArrayList("One","Two","Three")); h.setValue("One"); c.put("ChoiceBox", h);
    c.put("DatePicker", new DatePicker()); c.put("ColorPicker", new ColorPicker()); c.put("Slider", new Slider()); Slider sv=new Slider(); sv.setOrientation(javafx.geometry.Orientation.VERTICAL); c.put("Slider vertical", sv);
    c.put("ProgressBar", new ProgressBar(0.5)); c.put("ProgressIndicator", new ProgressIndicator(0.5)); c.put("ProgressIndicator indeterminate", new ProgressIndicator()); c.put("ScrollBar", new ScrollBar()); c.put("Separator", new Separator());
    c.put("MenuButton", new MenuButton("Menu")); c.put("SplitMenuButton", new SplitMenuButton()); c.put("ListView", new ListView<String>()); c.put("TableView", new TableView<String>()); c.put("TreeView", new TreeView<String>());
    TabPane tp=new TabPane(new Tab("Tab", new Label("content"))); c.put("TabPane", tp); c.put("TitledPane", new TitledPane("Title", new Label("content"))); c.put("Accordion", new Accordion(new TitledPane("Title", new Label("content"))));
    c.put("ToolBar", new ToolBar(new Button("OK"))); c.put("MenuBar", new MenuBar(new Menu("File"))); c.put("Pagination", new Pagination(5)); c.put("ButtonBar", new ButtonBar()); c.put("ScrollPane", new ScrollPane(new Label("content"))); c.put("SplitPane", new SplitPane(new Label("a"), new Label("b")));
    c.put("Tooltip-less TextField 20", new TextField()); ((TextField)c.get("Tooltip-less TextField 20")).setPrefColumnCount(20);
    VBox box=new VBox(); box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;"); box.getChildren().addAll(c.values()); stage.setScene(new Scene(box,600,3000)); stage.show();
    box.applyCss(); box.layout();
    for (Map.Entry<String,Control> x : c.entrySet()) { Control k=x.getValue(); System.out.printf(Locale.US, "%-34s pref %7.2f x %7.2f  min %7.2f x %7.2f%n", x.getKey(), k.prefWidth(-1), k.prefHeight(-1), k.minWidth(-1), k.minHeight(-1)); }
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
