import javafx.scene.transform.*; import javafx.geometry.*;
public class ProbeAffine { static void p(String n, Transform t){ System.out.printf(java.util.Locale.US,"%s %.4f %.4f %.4f %.4f %.4f %.4f%n",n,t.getMxx(),t.getMxy(),t.getTx(),t.getMyx(),t.getMyy(),t.getTy()); }
 static Affine b(){ return new Affine(2,1,5,0.5,3,7);} 
 public static void main(String[] x) throws Exception { Affine a=b(); a.append(new Translate(3,4)); p("append",a); a=b(); a.prepend(new Scale(2,3)); p("prepend",a);
 a=b(); a.appendRotation(30,2,3); p("appendRotation",a); a=b(); a.prependRotation(30,2,3); p("prependRotation",a); a=b(); a.appendScale(2,3,4,5); p("appendScale",a); a=b(); a.prependScale(2,3,4,5); p("prependScale",a);
 a=b(); a.appendShear(2,3,4,5); p("appendShear",a); a=b(); a.prependShear(2,3,4,5); p("prependShear",a); a=b(); a.appendTranslation(1,2); p("appendTranslation",a); a=b(); a.prependTranslation(1,2); p("prependTranslation",a); a=b(); a.invert(); p("invert",a);
 p("shear",new Shear(2,3,4,5)); p("concat",b().createConcatenation(new Rotate(90))); System.out.println(b().deltaTransform(1,2)+" "+b().inverseTransform(1,2)+" "+b().inverseDeltaTransform(1,2)+" "+b().similarTo(new Affine(2,1,5.1,0.5,3,7),new BoundingBox(0,0,10,10),0.2));
 int[] n={0}; a=b(); a.setOnTransformChanged(e->n[0]++); a.setMxx(9); a.appendTranslation(1,2); a.setToTransform(1,2,3,4,5,6); System.out.println("events "+n[0]+" "+a.isIdentity()+" "+new Affine().isIdentity());
 try{ new Affine(1,2,0,2,4,0).createInverse(); }catch(Exception e){ System.out.println(e);} 
 double[] s={1,2,3,4}, d=new double[4]; b().transform2DPoints(s,0,d,0,2); System.out.println(java.util.Arrays.toString(d)+" "+java.util.Arrays.toString(b().toArray(MatrixType.MT_2D_2x3))+" "+java.util.Arrays.toString(b().toArray(MatrixType.MT_2D_3x3))+" "+b().row(MatrixType.MT_2D_2x3,1).length);
 } }
