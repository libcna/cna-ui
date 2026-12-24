// SPDX-License-Identifier: MIT
// Transforms in three dimensions. The expected numbers were printed by JavaFX 21 for the same calls
// (tools/javafx-probes/Transform3DLab, Transform3DLab-fx.txt).
#include <gtest/gtest.h>

#include <functional>
#include <stdexcept>
#include <vector>

#include "CNAUI/geometry/BoundingBox.hpp"
#include "CNAUI/scene/transform/Affine.hpp"

using namespace cnaui::scene::transform;
using cnaui::geometry::BoundingBox;
using cnaui::geometry::Point2D;
using cnaui::geometry::Point3D;

namespace
{
    /// The twelve elements of the matrix, row by row.
    std::vector<double> elements(const Transform& t)
    {
        return {t.getMxx(), t.getMxy(), t.getMxz(), t.getTx(), t.getMyx(), t.getMyy(), t.getMyz(), t.getTy(), t.getMzx(), t.getMzy(), t.getMzz(), t.getTz()};
    }
    void expect(const Transform& t, const std::vector<double>& wanted, double tolerance = 1e-12)
    {
        const auto got = elements(t);
        ASSERT_EQ(got.size(), wanted.size());
        for (std::size_t i = 0; i < got.size(); ++i)
            EXPECT_NEAR(got[i], wanted[i], tolerance) << "element " << i << " of " << t.toString();
    }
    void expect(Point3D got, double x, double y, double z)
    {
        EXPECT_NEAR(got.getX(), x, 1e-12);
        EXPECT_NEAR(got.getY(), y, 1e-12);
        EXPECT_NEAR(got.getZ(), z, 1e-12);
    }
}

TEST(Transforms3D, RotationsAboutAxesLikeJavaFX)
{
    expect(Rotate(90, Rotate::X_AXIS), {1, 0, 0, 0, 0, 6.123233995736766E-17, -1, 0, 0, 1, 6.123233995736766E-17, 0});
    expect(Rotate(90, Rotate::Y_AXIS), {6.123233995736766E-17, 0, 1, 0, 0, 1, 0, 0, -1, 0, 6.123233995736766E-17, 0});
    expect(Rotate(30, Point3D(1, 1, 0)), {0.9330127018922193, 0.06698729810778063, 0.3535533905932737, 0, 0.06698729810778063, 0.9330127018922193, -0.3535533905932737, 0,
                                          -0.3535533905932737, 0.3535533905932737, 0.8660254037844387, 0});
    expect(Rotate(45, 10, 20, 30, Rotate::Y_AXIS), {0.7071067811865476, 0, 0.7071067811865475, -18.2842712474619, 0, 1, 0, 0, -0.7071067811865475, 0, 0.7071067811865476,
                                                    15.857864376269049});
    const Rotate none(30, Point3D(0, 0, 0)); // no axis: no rotation
    expect(none, {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0});
    EXPECT_TRUE(none.isIdentity());
    const Rotate backwards(30, Point3D(0, 0, -1));
    expect(backwards, {0.8660254037844387, 0.49999999999999994, 0, 0, -0.49999999999999994, 0.8660254037844387, 0, 0, 0, 0, 1, 0});
    EXPECT_TRUE(backwards.isType2D());
    expect(Rotate(-90, Point3D(0, 2, 0)), {6.123233995736766E-17, 0, -1, 0, 0, 1, 0, 0, 1, 0, 6.123233995736766E-17, 0});
    // about the z axis, with a pivot in z that does not matter
    expect(Rotate(30, 5, 6, 7), {0.8660254037844387, -0.49999999999999994, 0, 3.669872981077806, 0.49999999999999994, 0.8660254037844387, 0, -1.6961524227066318, 0, 0, 1, 0});
    EXPECT_FALSE(Rotate(90, Rotate::X_AXIS).isType2D());
    EXPECT_EQ(Rotate(90, Rotate::X_AXIS).determinant(), 1);
    EXPECT_EQ(Rotate::Z_AXIS, Point3D(0, 0, 1));
}

TEST(Transforms3D, TranslationsScalesAndAffinesLikeJavaFX)
{
    const Translate move(1, 2, 3);
    expect(move, {1, 0, 0, 1, 0, 1, 0, 2, 0, 0, 1, 3});
    EXPECT_FALSE(move.isType2D());
    const Scale scale(2, 3, 4);
    expect(scale, {2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 4, 0});
    EXPECT_TRUE(std::signbit(scale.getTx())); // -0.0, as JavaFX has it
    EXPECT_EQ(scale.determinant(), 24);
    expect(Scale(2, 3, 4, 10, 20, 30), {2, 0, 0, -10, 0, 3, 0, -40, 0, 0, 4, -90});
    const Scale flat(2, 3, 10, 20);
    EXPECT_TRUE(flat.isType2D());
    EXPECT_EQ(flat.determinant(), 6);
    const Affine affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    expect(affine, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12});
    EXPECT_EQ(affine.determinant(), 0);
    expect(*Transform::affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12), {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12});
    EXPECT_EQ(move.toString(), "Translate [x=1.0, y=2.0, z=3.0]");
    EXPECT_EQ(Scale(2, 3, 4, 5, 6, 7).toString(), "Scale [x=2.0, y=3.0, z=4.0, pivotX=5.0, pivotY=6.0, pivotZ=7.0]");
    EXPECT_EQ(Rotate(30, 1, 2, 3, Rotate::Y_AXIS).toString(), "Rotate [angle=30.0, pivotX=1.0, pivotY=2.0, pivotZ=3.0, axis=Point3D [x = 0.0, y = 1.0, z = 0.0]]");
    EXPECT_EQ(affine.toString(), "Affine [\n\t1.0, 2.0, 3.0, 4.0\n\t5.0, 6.0, 7.0, 8.0\n\t9.0, 10.0, 11.0, 12.0\n]");
}

TEST(Transforms3D, InversesConcatenationsAndClonesLikeJavaFX)
{
    const Rotate tilted(30, Point3D(1, 1, 0));
    const auto inverse = tilted.createInverse();
    EXPECT_NE(std::dynamic_pointer_cast<Rotate>(inverse), nullptr);
    expect(*inverse, {0.9330127018922193, 0.06698729810778063, -0.3535533905932737, 0, 0.06698729810778063, 0.9330127018922193, 0.3535533905932737, 0, 0.3535533905932737,
                      -0.3535533905932737, 0.8660254037844387, 0});
    expect(*Translate(1, 2, 3).createInverse(), {1, 0, 0, -1, 0, 1, 0, -2, 0, 0, 1, -3});
    expect(*Scale(2, 3, 4, 10, 20, 30).createInverse(), {0.5, 0, 0, 5, 0, 0.3333333333333333, 0, 13.333333333333336, 0, 0, 0.25, 22.5});
    expect(*Rotate(30, 1, 2, 3, Rotate::Y_AXIS).createInverse(),
           {0.8660254037844387, 0, -0.49999999999999994, 1.6339745962155612, 0, 1, 0, 0, 0.49999999999999994, 0, 0.8660254037844387, -0.09807621135331607});
    try
    {
        (void)Affine(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12).createInverse();
        ADD_FAILURE() << "no exception";
    }
    catch (const NonInvertibleTransformException& e)
    {
        EXPECT_STREQ(e.what(), "Determinant is 0");
    }
    const auto moves = Translate(1, 2, 3).createConcatenation(Translate(4, 5, 6));
    EXPECT_NE(std::dynamic_pointer_cast<Translate>(moves), nullptr);
    expect(*moves, {1, 0, 0, 5, 0, 1, 0, 7, 0, 0, 1, 9});
    const auto turns = Rotate(30, Rotate::Y_AXIS).createConcatenation(Rotate(40, Rotate::Y_AXIS));
    EXPECT_NE(std::dynamic_pointer_cast<Rotate>(turns), nullptr);
    expect(*turns, {0.3420201433256688, 0, 0.9396926207859083, 0, 0, 1, 0, 0, -0.9396926207859083, 0, 0.3420201433256688, 0});
    const auto mixed = Rotate(30, Rotate::Y_AXIS).createConcatenation(Rotate(40, Rotate::X_AXIS));
    EXPECT_NE(std::dynamic_pointer_cast<Affine>(mixed), nullptr);
    expect(*mixed, {0.8660254037844387, 0.32139380484326957, 0.38302222155948895, 0, 0, 0.766044443118978, -0.6427876096865393, 0, -0.49999999999999994, 0.5566703992264194,
                    0.6634139481689384, 0});
    const auto scales = Scale(2, 3, 4).createConcatenation(Scale(5, 6, 7));
    EXPECT_NE(std::dynamic_pointer_cast<Scale>(scales), nullptr);
    expect(*scales, {10, 0, 0, 0, 0, 18, 0, 0, 0, 0, 28, 0});
    const auto copy = Rotate(30, 1, 2, 3, Rotate::Y_AXIS).clone();
    EXPECT_EQ(copy->toString(), "Rotate [angle=30.0, pivotX=1.0, pivotY=2.0, pivotZ=3.0, axis=Point3D [x = 0.0, y = 1.0, z = 0.0]]");
}

TEST(Transforms3D, PointsBoundsAndArraysLikeJavaFX)
{
    const Rotate tilted(30, Point3D(1, 1, 0));
    expect(tilted.transform(1, 2, 3), 2.1276474698876013, 0.8723525301123982, 2.9516296019465895);
    expect(tilted.transform(Point3D(1, 2, 3)), 2.1276474698876013, 0.8723525301123982, 2.9516296019465895);
    EXPECT_THROW((void)tilted.transform(1, 2), std::logic_error); // IllegalStateException: a 2D point and a 3D transform
    EXPECT_THROW((void)tilted.transform(Point2D(1, 2)), std::logic_error);
    expect(Translate(1, 2, 3).deltaTransform(4, 5, 6), 4, 5, 6);
    expect(tilted.inverseTransform(1, 2, 3), 0.00632712632795962, 2.99367287367204, 2.2445228207600425);
    expect(Scale(2, 3, 4, 1, 1, 1).inverseDeltaTransform(4, 6, 8), 2, 2, 2);
    const auto box = tilted.transform(BoundingBox(0, 0, 0, 10, 20, 30));
    EXPECT_NEAR(box.getMinX(), 0, 1e-12);
    EXPECT_NEAR(box.getMinY(), -10.60660171779821, 1e-12);
    EXPECT_NEAR(box.getMinZ(), -3.535533905932737, 1e-12);
    EXPECT_NEAR(box.getWidth(), 21.276474698876015, 1e-12);
    EXPECT_NEAR(box.getHeight(), 29.9367287367204, 1e-12);
    EXPECT_NEAR(box.getDepth(), 36.58736383133137, 1e-12);
    const auto turned = Rotate(90, Rotate::Y_AXIS).transform(BoundingBox(0, 0, 10, 20));
    EXPECT_NEAR(turned.getMinZ(), -10, 1e-12);
    EXPECT_NEAR(turned.getDepth(), 10, 1e-12);
    EXPECT_NEAR(turned.getWidth(), 6.123233995736766E-16, 1e-20);

    try
    {
        (void)tilted.toArray(MatrixType::MT_2D_2x3);
        ADD_FAILURE() << "no exception";
    }
    catch (const std::invalid_argument& e)
    {
        EXPECT_STREQ(e.what(), "Cannot access 2D matrix for a 3D transform");
    }
    EXPECT_THROW((void)tilted.toArray(MatrixType::MT_2D_3x3), std::invalid_argument);
    try
    {
        (void)tilted.getElement(MatrixType::MT_2D_2x3, 0, 0);
        ADD_FAILURE() << "no exception";
    }
    catch (const std::invalid_argument& e)
    {
        EXPECT_STREQ(e.what(), "Cannot access 2D matrix of a 3D transform");
    }
    const auto array = tilted.toArray(MatrixType::MT_3D_4x4);
    ASSERT_EQ(array.size(), 16U);
    EXPECT_NEAR(array[2], 0.3535533905932737, 1e-12);
    EXPECT_EQ(array[15], 1);
    EXPECT_EQ(tilted.getElement(MatrixType::MT_3D_4x4, 3, 3), 1);
    std::vector<double> flat{1, 2}, out(2);
    EXPECT_THROW(tilted.transform2DPoints(flat, 0, out, 0, 1), std::logic_error);
    std::vector<double> points{1, 2, 3, 4, 5, 6}, moved(6);
    tilted.transform3DPoints(points, 0, moved, 0, 2);
    EXPECT_NEAR(moved[3], 6.188307641667422, 1e-12);
    EXPECT_NEAR(moved[5], 5.549705813299906, 1e-12);
    tilted.inverseTransform3DPoints(moved, 0, moved, 0, 2);
    EXPECT_NEAR(moved[4], 5, 1e-12);
    EXPECT_FALSE(Translate(0, 0, 1).similarTo(Translate(), BoundingBox(0, 0, 0, 1, 1, 1), 0.5));
}

TEST(Transforms3D, AffineInThreeDimensionsLikeJavaFX)
{
    Affine a;
    int events = 0;
    a.setOnTransformChanged([&](TransformChangedEvent&) { ++events; });
    a.appendRotation(30, 1, 2, 3, 0, 1, 0);
    expect(a, {0.8660254037844387, 0, 0.49999999999999994, -1.3660254037844384, 0, 1, 0, 0, -0.49999999999999994, 0, 0.8660254037844387, 0.901923788646684});
    a.prependScale(2, 3, 4, 1, 1, 1);
    expect(a, {1.7320508075688774, 0, 0.9999999999999999, -3.7320508075688767, 0, 3, 0, -2, -1.9999999999999998, 0, 3.464101615137755, 0.607695154586736});
    a.appendTranslation(1, 2, 3);
    expect(a, {1.7320508075688774, 0, 0.9999999999999999, 1, 0, 3, 0, 4, -1.9999999999999998, 0, 3.464101615137755, 9});
    a.prepend(1, 0, 0, 1, 0, 2, 0, 2, 0, 0, 3, 3);
    expect(a, {1.7320508075688774, 0, 0.9999999999999999, 2, 0, 6, 0, 10, -5.999999999999999, 0, 10.392304845413264, 30});
    a.append(std::vector<double>{9, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0}, MatrixType::MT_3D_3x4, 1);
    expect(a, {1.7320508075688774, 0.9999999999999999, 0, 3.7320508075688776, 0, 0, 0, 10, -5.999999999999999, 10.392304845413264, 0, 24});
    EXPECT_EQ(events, 5);
    try
    {
        a.setElement(MatrixType::MT_2D_2x3, 0, 0, 5);
        ADD_FAILURE() << "no exception";
    }
    catch (const std::invalid_argument& e)
    {
        EXPECT_STREQ(e.what(), "Cannot access 2D matrix of a 3D transform");
    }
    try
    {
        a.setElement(MatrixType::MT_3D_4x4, 3, 3, 2);
        ADD_FAILURE() << "no exception";
    }
    catch (const std::invalid_argument& e)
    {
        EXPECT_STREQ(e.what(), "Cannot set affine matrix MT_3D_4x4 element [3, 3] to 2.0");
    }
    a.setElement(MatrixType::MT_3D_3x4, 2, 3, 7);
    EXPECT_EQ(a.getTz(), 7);
    try
    {
        Affine(std::vector<double>{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1}, MatrixType::MT_3D_4x4, 0);
        ADD_FAILURE() << "no exception";
    }
    catch (const std::invalid_argument& e)
    {
        EXPECT_STREQ(e.what(), "The matrix is not affine");
    }
    Affine singular(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    EXPECT_THROW(singular.invert(), NonInvertibleTransformException);
    EXPECT_EQ(singular.getMzz(), 11); // unchanged
    Affine b;
    std::vector<bool> flat;
    b.type2DProperty().addListener([&](const auto&, bool, bool now) { flat.push_back(now); });
    b.setTz(1);
    b.setTz(0);
    EXPECT_EQ(flat, (std::vector<bool>{false, true}));
    b.setToTransform(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 5);
    EXPECT_EQ(b.getTz(), 5);
    b.prependRotation(90, Point3D(0, 0, 0), Rotate::X_AXIS);
    EXPECT_NEAR(b.getTy(), -5, 1e-12);
    b.appendScale(2, 2, 2, Point3D(1, 1, 1));
    EXPECT_NEAR(b.getMzz(), 2 * 6.123233995736766E-17, 1e-20);
}
