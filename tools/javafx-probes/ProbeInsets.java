import javafx.application.*; import javafx.collections.*; import javafx.scene.*; import javafx.scene.control.*; import javafx.scene.layout.*; import javafx.stage.*; import java.util.*;
public class ProbeInsets extends Application {
  static void say(Node root, String selector){ for(Node n: root.lookupAll(selector)){ if(n instanceof Region){ Region r=(Region)n; javafx.geometry.Insets p=r.getPadding(), i=r.getInsets(); System.out.printf(Locale.US,"%-46s size %7.2f x %6.2f pad %5.2f %5.2f %5.2f %5.2f insets %5.2f %5.2f %5.2f %5.2f%n", selector, r.getWidth(), r.getHeight(), p.getTop(),p.getRight(),p.getBottom(),p.getLeft(), i.getTop(),i.getRight(),i.getBottom(),i.getLeft()); } else System.out.printf(Locale.US,"%-46s bounds %s%n", selector, n.getBoundsInParent()); break; } }
  public void start(Stage stage) {
    MenuBar bar=new MenuBar(new Menu("File"), new Menu("Edit"));
    TabPane tabs=new TabPane(new Tab("Charts", new Label("content")), new Tab("Form", new Label("x"))); tabs.setPrefHeight(80);
    TextArea area=new TextArea("text"); area.setPrefRowCount(3);
    ScrollBar sb=new ScrollBar(); ProgressBar pb=new ProgressBar(0.5); CheckBox cb=new CheckBox("Check"); RadioButton rb=new RadioButton("Radio"); Slider sl=new Slider();
    ScrollPane sp=new ScrollPane(new Label("a\nb\nc\nd\ne\nf\ng\nh")); sp.setPrefSize(100,60);
    SplitMenuButton smb=new SplitMenuButton(); smb.setText("Split"); MenuButton mb=new MenuButton("Menu"); Pagination pg=new Pagination(5); ColorPicker cp=new ColorPicker(); ToolBar tb=new ToolBar(new Button("OK"));
    VBox box=new VBox(bar,tabs,area,sb,pb,cb,rb,sl,sp,smb,mb,pg,cp,tb); box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;"); stage.setScene(new Scene(box,600,900)); stage.show(); box.applyCss(); box.layout();
    for (String s : new String[]{".menu-bar",".menu-bar > .container",".menu-bar > .container > .menu-button",".menu-bar > .container > .menu-button > .label",".tab-pane > .tab-header-area",".tab-pane > .tab-header-area > .headers-region",".tab-pane > .tab-header-area > .headers-region > .tab",".tab-pane > .tab-header-area > .headers-region > .tab > .tab-container",".tab-pane > .tab-header-area > .headers-region > .tab > .tab-container > .tab-label",".text-area",".text-area .content",".text-area .scroll-pane",".scroll-bar",".scroll-bar > .thumb",".scroll-bar > .increment-button",".progress-bar",".progress-bar > .track",".progress-bar > .bar",".check-box > .box",".check-box > .box > .mark",".radio-button > .radio",".radio-button > .radio > .dot",".slider > .track",".slider > .thumb",".scroll-pane",".scroll-pane > .viewport",".scroll-pane > .scroll-bar:vertical",".split-menu-button",".split-menu-button > .label",".split-menu-button > .arrow-button",".menu-button",".menu-button > .label",".menu-button > .arrow-button",".pagination",".pagination > .pagination-control",".pagination > .pagination-control > .control-box",".pagination .number-button",".color-picker",".color-picker > .color-picker-label",".color-picker > .arrow-button",".tool-bar",".tool-bar > .container"}) say(box,s);
    Platform.exit();
  }
  public static void main(String[] a){launch(a);}
}
