import javafx.scene.text.*; import javafx.scene.layout.*; import javafx.scene.transform.*; import javafx.scene.shape.*; import javafx.scene.paint.*; import javafx.geometry.*;
public class ProbeEnums {
  public static void main(String[] a){
    for (String n : new String[]{"thin","Extra Light","ExtraLight","extra_light","ultra light","UltraLight","light","normal","regular","Medium","semi bold","SemiBold","demi bold","demibold","bold","extra bold","ultra bold","ultrabold","black","heavy","",null,"xx"})
      System.out.println(n+" -> "+FontWeight.findByName(n)+" / "+FontPosture.findByName(n));
    for (String n : new String[]{"italic","Oblique","REGULAR","normal","","roman"}) System.out.println(n+" -> "+FontPosture.findByName(n));
    for (int w : new int[]{-5,0,99,100,149,150,151,250,349,350,351,450,550,649,650,651,850,900,1500}) System.out.print(w+":"+FontWeight.findByWeight(w)+" ");
    System.out.println();
    for (MatrixType t : MatrixType.values()) System.out.println(t+" "+t.rows()+" "+t.columns()+" "+t.elements()+" "+t.is2D());
    System.out.println(Priority.max(Priority.SOMETIMES,Priority.ALWAYS)+" "+Priority.min(Priority.SOMETIMES,Priority.ALWAYS)+" "+Priority.max(Priority.NEVER,Priority.SOMETIMES));
    System.out.println(Color.grayRgb(100)+" "+Color.grayRgb(100,0.5)+" "+Color.RED.isOpaque()+" "+Color.TRANSPARENT.isOpaque());
    LinearGradient g=new LinearGradient(0,0,1,1,true,CycleMethod.NO_CYCLE,new Stop(0,Color.RED),new Stop(1,Color.color(1,0,0,0.5)));
    System.out.println(g.isOpaque());
    var bw=BorderWidths.FULL; System.out.println(bw.getTop()+" "+bw.isTopAsPercentage()+" "+BorderWidths.AUTO+" "+BorderWidths.DEFAULT.getTop()+" "+BorderWidths.EMPTY.getTop());
    for (BorderStrokeStyle s : new BorderStrokeStyle[]{BorderStrokeStyle.NONE,BorderStrokeStyle.SOLID,BorderStrokeStyle.DASHED,BorderStrokeStyle.DOTTED}) System.out.println(s+" "+s.getType()+" "+s.getLineCap()+" "+s.getLineJoin()+" "+s.getMiterLimit()+" "+s.getDashOffset()+" "+s.getDashArray());
    var b=new Background(new BackgroundFill(Color.RED,new CornerRadii(5),new Insets(-3)),new BackgroundFill(Color.RED,CornerRadii.EMPTY,new Insets(2,-6,1,0)));
    System.out.println(b.getOutsets()+" "+b.isFillPercentageBased()+" "+new Background(new BackgroundFill(Color.RED,new CornerRadii(50,true),Insets.EMPTY)).isFillPercentageBased());
    var bo=new Border(new BorderStroke(Color.RED,new BorderStrokeStyle(StrokeType.OUTSIDE,null,null,10,0,null),CornerRadii.EMPTY,new BorderWidths(4),new Insets(-3)));
    System.out.println(bo.getOutsets()+" "+bo.getInsets());
    bo=new Border(new BorderStroke(Color.RED,BorderStrokeStyle.SOLID,CornerRadii.EMPTY,new BorderWidths(0.1,0.2,3,4,true,true,false,false)));
    System.out.println(bo.getOutsets()+" "+bo.getInsets()+" "+bo.getStrokes().get(0).getWidths().isTopAsPercentage());
    bo=new Border(new BorderStroke(Color.RED,new BorderStrokeStyle(StrokeType.CENTERED,null,null,10,0,null),CornerRadii.EMPTY,new BorderWidths(4),new Insets(1)));
    System.out.println(bo.getOutsets()+" "+bo.getInsets());
    var p=BackgroundPosition.CENTER; System.out.println(p.getHorizontalSide()+" "+p.getHorizontalPosition()+" "+p.isHorizontalAsPercentage()+" "+p.getVerticalSide()+" "+BackgroundPosition.DEFAULT);
    Shape u=Shape.union(new Rectangle(0,0,10,10),new Rectangle(5,5,10,10)); System.out.println(u+" "+u.getFill()+" "+u.getStroke());
    System.out.println(Shape.subtract(new Rectangle(0,0,10,10),new Rectangle(5,5,10,10)));
    System.out.println(Shape.intersect(new Rectangle(0,0,10,10),new Circle(10,10,5)));
    Rectangle r=new Rectangle(0,0,10,10); r.setTranslateX(100); r.setFill(null); r.setStroke(Color.RED); r.setStrokeWidth(2);
    System.out.println(Shape.union(r,new Rectangle(0,0,1,1)));
    System.out.println(Shape.intersect(new Rectangle(0,0,1,1),new Rectangle(5,5,1,1)));
    System.out.println(new Translate(1,2).getElement(MatrixType.MT_2D_2x3,0,2)+" "+new Translate(0,0).isIdentity()+" "+new Scale(2,2).isType2D());
  }
}
