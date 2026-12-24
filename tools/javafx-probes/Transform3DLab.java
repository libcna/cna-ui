// SPDX-License-Identifier: MIT
// The numbers of JavaFX's 3D transforms: rotations about axes, scales and translations in z, their inverses and
// concatenations, determinants, toArray of the matrix types, transforms of points and bounds, and what is refused.
import javafx.geometry.BoundingBox;
import javafx.geometry.Point3D;
import javafx.scene.transform.*;
import java.util.Arrays;

public class Transform3DLab {
    static String m(Transform t) {
        return t.getClass().getSimpleName() + " [" + t.getMxx() + ", " + t.getMxy() + ", " + t.getMxz() + ", " + t.getTx() + "; " + t.getMyx() + ", " + t.getMyy() + ", "
            + t.getMyz() + ", " + t.getTy() + "; " + t.getMzx() + ", " + t.getMzy() + ", " + t.getMzz() + ", " + t.getTz() + "] 2D " + t.isType2D() + " identity " + t.isIdentity();
    }

    static void tryIt(String name, java.util.concurrent.Callable<Object> what) {
        try {
            Object o = what.call();
            System.out.println(name + ": " + (o instanceof double[] d ? Arrays.toString(d) : o instanceof Transform t ? m(t) : o));
        } catch (Exception e) {
            System.out.println(name + ": " + e.getClass().getSimpleName() + ": " + e.getMessage());
        }
    }

    public static void main(String[] args) {
        Transform[] all = {
            new Rotate(90, Rotate.X_AXIS), new Rotate(90, Rotate.Y_AXIS), new Rotate(30, Rotate.Y_AXIS), new Rotate(30, new Point3D(1, 1, 0)),
            new Rotate(45, 10, 20, 30, Rotate.Y_AXIS), new Rotate(30, new Point3D(0, 0, 0)), new Rotate(30, new Point3D(0, 0, -1)), new Rotate(180, Rotate.X_AXIS),
            new Rotate(-90, new Point3D(0, 2, 0)), new Rotate(30, 5, 6, 7), new Rotate(30, 5, 6),
            new Translate(1, 2, 3), new Scale(2, 3, 4), new Scale(2, 3, 4, 10, 20, 30), new Scale(2, 3, 10, 20),
            new Affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12), Transform.affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12)};
        for (Transform t : all)
            System.out.println(m(t) + " determinant " + t.determinant());
        Transform r = new Rotate(30, new Point3D(1, 1, 0));
        tryIt("inverse of the rotation about (1,1,0)", r::createInverse);
        tryIt("inverse of Translate(1,2,3)", () -> new Translate(1, 2, 3).createInverse());
        tryIt("inverse of Scale(2,3,4,10,20,30)", () -> new Scale(2, 3, 4, 10, 20, 30).createInverse());
        tryIt("inverse of Rotate(30, 1,2,3, Y)", () -> new Rotate(30, 1, 2, 3, Rotate.Y_AXIS).createInverse());
        tryIt("inverse of the singular Affine", () -> new Affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12).createInverse());
        tryIt("Translate(1,2,3) then Translate(4,5,6)", () -> new Translate(1, 2, 3).createConcatenation(new Translate(4, 5, 6)));
        tryIt("Rotate Y 30 then Rotate Y 40", () -> new Rotate(30, Rotate.Y_AXIS).createConcatenation(new Rotate(40, Rotate.Y_AXIS)));
        tryIt("Rotate Y 30 then Rotate X 40", () -> new Rotate(30, Rotate.Y_AXIS).createConcatenation(new Rotate(40, Rotate.X_AXIS)));
        tryIt("Scale(2,3,4) then Scale(5,6,7)", () -> new Scale(2, 3, 4).createConcatenation(new Scale(5, 6, 7)));
        tryIt("clone of Rotate(30,1,2,3,Y)", () -> new Rotate(30, 1, 2, 3, Rotate.Y_AXIS).clone());
        tryIt("transform 3D point", () -> r.transform(1, 2, 3));
        tryIt("transform 2D point", () -> r.transform(1, 2));
        tryIt("deltaTransform 3D", () -> new Translate(1, 2, 3).deltaTransform(4, 5, 6));
        tryIt("inverseTransform 3D", () -> r.inverseTransform(1, 2, 3));
        tryIt("inverseDeltaTransform 3D", () -> new Scale(2, 3, 4, 1, 1, 1).inverseDeltaTransform(4, 6, 8));
        tryIt("transform bounds", () -> r.transform(new BoundingBox(0, 0, 0, 10, 20, 30)));
        tryIt("transform flat bounds by Rotate Y 90", () -> new Rotate(90, Rotate.Y_AXIS).transform(new BoundingBox(0, 0, 10, 20)));
        tryIt("toArray MT_2D_2x3 of a 3D transform", () -> r.toArray(MatrixType.MT_2D_2x3));
        tryIt("toArray MT_2D_3x3 of a 3D transform", () -> r.toArray(MatrixType.MT_2D_3x3));
        tryIt("toArray MT_3D_3x4", () -> r.toArray(MatrixType.MT_3D_3x4));
        tryIt("toArray MT_3D_4x4", () -> r.toArray(MatrixType.MT_3D_4x4));
        tryIt("getElement MT_2D_2x3 of a 3D transform", () -> r.getElement(MatrixType.MT_2D_2x3, 0, 0));
        tryIt("getElement MT_3D_4x4 3,3", () -> r.getElement(MatrixType.MT_3D_4x4, 3, 3));
        tryIt("transform2DPoints of a 3D transform", () -> { double[] d = new double[2]; r.transform2DPoints(new double[] {1, 2}, 0, d, 0, 1); return d; });
        tryIt("transform3DPoints", () -> { double[] d = new double[6]; r.transform3DPoints(new double[] {1, 2, 3, 4, 5, 6}, 0, d, 0, 2); return d; });
        tryIt("similarTo 3D", () -> new Translate(0, 0, 1).similarTo(new Translate(), new BoundingBox(0, 0, 0, 1, 1, 1), 0.5));
        Affine a = new Affine();
        tryIt("Affine appendRotation(30, 1,2,3, 0,1,0)", () -> { a.appendRotation(30, 1, 2, 3, 0, 1, 0); return a.clone(); });
        tryIt("Affine prependScale(2,3,4, 1,1,1)", () -> { a.prependScale(2, 3, 4, 1, 1, 1); return a.clone(); });
        tryIt("Affine appendTranslation(1,2,3)", () -> { a.appendTranslation(1, 2, 3); return a.clone(); });
        tryIt("Affine prepend 12", () -> { a.prepend(1, 0, 0, 1, 0, 2, 0, 2, 0, 0, 3, 3); return a.clone(); });
        tryIt("Affine append array 3x4", () -> { a.append(new double[] {9, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0}, MatrixType.MT_3D_3x4, 1); return a.clone(); });
        tryIt("Affine setElement MT_2D_2x3 on a 3D affine", () -> { a.setElement(MatrixType.MT_2D_2x3, 0, 0, 5); return a.clone(); });
        tryIt("Affine setElement MT_3D_4x4 3,3 to 2", () -> { a.setElement(MatrixType.MT_3D_4x4, 3, 3, 2); return a.clone(); });
        tryIt("Affine setElement MT_3D_3x4 2,3 to 7", () -> { a.setElement(MatrixType.MT_3D_3x4, 2, 3, 7); return a.clone(); });
        tryIt("Affine(array 4x4 not affine)", () -> new Affine(new double[] {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1}, MatrixType.MT_3D_4x4, 0));
        tryIt("Affine invert singular 3D", () -> { Affine b = new Affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12); b.invert(); return b; });
        tryIt("Rotate toString", () -> new Rotate(30, 1, 2, 3, Rotate.Y_AXIS).toString());
        tryIt("Translate toString", () -> new Translate(1, 2, 3).toString());
        tryIt("Scale toString", () -> new Scale(2, 3, 4, 5, 6, 7).toString());
        tryIt("Affine toString", () -> new Affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12).toString());
        tryIt("Point3D", () -> new Point3D(1, 2, 3).toString() + " " + Rotate.Y_AXIS);
        tryIt("deltaTransform 2D of a 3D transform", () -> r.deltaTransform(1, 2));
        tryIt("inverseTransform 2D of a 3D transform", () -> r.inverseTransform(1, 2));
        tryIt("inverseDeltaTransform 2D of a 3D transform", () -> r.inverseDeltaTransform(1, 2));
        tryIt("inverseTransform2DPoints of a 3D transform", () -> { double[] d = new double[2]; r.inverseTransform2DPoints(new double[] {1, 2}, 0, d, 0, 1); return d; });
        tryIt("Translate(0,0,5) transform 2D point", () -> new Translate(0, 0, 5).transform(1, 2));
        tryIt("inverse of NaN scale", () -> new Scale(Double.NaN, 1, 1).createInverse());
        tryIt("inverse of Scale(0,1,1)", () -> new Scale(0, 1, 1).createInverse());
        tryIt("Rotate(90) about z", () -> new Rotate(90));
        tryIt("Rotate(90, Z_AXIS explicit 0,0,5)", () -> new Rotate(90, new Point3D(0, 0, 5)));
        tryIt("Affine(Transform) of Rotate X", () -> new Affine(new Rotate(90, Rotate.X_AXIS)));
    }
}
