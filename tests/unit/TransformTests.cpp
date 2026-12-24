// SPDX-License-Identifier: MIT
// The expected matrices were printed by JavaFX 21 for the same calls.
#include <gtest/gtest.h>

#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/transform/Affine.hpp"

using namespace cnaui::scene::transform;
using cnaui::geometry::Bounds;
using cnaui::geometry::Point2D;

namespace
{
    Affine base() { return {2, 1, 5, 0.5, 3, 7}; }
    void expect(const Transform& t, const std::vector<double>& wanted)
    {
        const auto got = t.toArray(MatrixType::MT_2D_2x3);
        for (std::size_t i = 0; i < 6; ++i)
            EXPECT_NEAR(got[i], wanted[i], 1e-4) << i;
    }
    template <typename F>
    void expectAfter(F change, const std::vector<double>& wanted)
    {
        Affine a = base();
        int events = 0;
        a.setOnTransformChanged([&](TransformChangedEvent&) { ++events; });
        change(a);
        expect(a, wanted);
        EXPECT_EQ(events, 1);
    }
}

TEST(Transforms, AffineOperations)
{
    expectAfter([](Affine& a) { a.append(Translate(3, 4)); }, {2, 1, 15, 0.5, 3, 20.5});
    expectAfter([](Affine& a) { a.prepend(Scale(2, 3)); }, {4, 2, 10, 1.5, 9, 21});
    expectAfter([](Affine& a) { a.appendRotation(30, 2, 3); }, {2.2321, -0.1340, 7.9378, 1.9330, 2.3481, 6.0897});
    expectAfter([](Affine& a) { a.prependRotation(30, 2, 3); }, {1.4821, -0.6340, 2.5981, 1.4330, 3.0981, 7.9641});
    expectAfter([](Affine& a) { a.appendScale(2, 3, 4, 5); }, {4, 3, -13, 1, 9, -25});
    expectAfter([](Affine& a) { a.prependScale(2, 3, 4, 5); }, {4, 2, 6, 1.5, 9, 11});
    expectAfter([](Affine& a) { a.appendShear(2, 3, 4, 5); }, {5, 5, -27, 9.5, 4, -34});
    expectAfter([](Affine& a) { a.prependShear(2, 3, 4, 5); }, {3, 7, 9, 6.5, 6, 10});
    expectAfter([](Affine& a) { a.appendTranslation(1, 2); }, {2, 1, 9, 0.5, 3, 13.5});
    expectAfter([](Affine& a) { a.prependTranslation(1, 2); }, {2, 1, 6, 0.5, 3, 9});
    expectAfter([](Affine& a) { a.invert(); }, {0.5455, -0.1818, -1.4545, -0.0909, 0.3636, -2.0909});
    expectAfter([](Affine& a) { a.setMxx(9); }, {9, 1, 5, 0.5, 3, 7});
    expect(Shear(2, 3, 4, 5), {1, 2, -10, 3, 1, -12});
    expect(*base().createConcatenation(Rotate(90)), {1, -2, 5, 3, -0.5, 7});
}

TEST(Transforms, PointsAndArrays)
{
    const Affine a = base();
    EXPECT_EQ(a.deltaTransform(1, 2), Point2D(4, 6.5));
    EXPECT_NEAR(a.inverseTransform(1, 2).getX(), -1.272727, 1e-5);
    EXPECT_NEAR(a.inverseDeltaTransform(1, 2).getY(), 0.636363, 1e-5);
    std::vector<double> points{1, 2, 3, 4};
    a.transform2DPoints(points, points);
    EXPECT_EQ(points, (std::vector<double>{9, 13.5, 15, 20.5}));
    EXPECT_EQ(a.row(MatrixType::MT_2D_3x3, 1), (std::vector<double>{0.5, 3, 7}));
    EXPECT_EQ(a.column(MatrixType::MT_2D_2x3, 2), (std::vector<double>{5, 7}));
    EXPECT_THROW((void)a.row(MatrixType::MT_2D_2x3, 2), std::out_of_range);
    EXPECT_TRUE(a.similarTo(Affine(2, 1, 5.1, 0.5, 3, 7), Bounds(0, 0, 10, 10), 0.2));
    EXPECT_FALSE(a.similarTo(Affine(2.1, 1, 5, 0.5, 3, 7), Bounds(0, 0, 10, 10), 0.2));
    EXPECT_THROW(Affine(1, 2, 0, 2, 4, 0).invert(), NonInvertibleTransformException);
    EXPECT_TRUE(Affine().isIdentity());
}

TEST(Transforms, NodeFollowsAnAffine)
{
    cnaui::scene::shape::Rectangle node(10, 10);
    const auto affine = std::make_shared<Affine>();
    node.getTransforms().add(affine);
    affine->appendScale(2, 3);
    affine->appendTranslation(1, 1);
    EXPECT_EQ(node.getBoundsInParent(), Bounds(2, 3, 20, 30));
}

TEST(Transforms, ElementsAndMatrixTypes)
{
    const Translate translate(1, 2);
    EXPECT_EQ(translate.getElement(MatrixType::MT_2D_2x3, 0, 2), 1);
    EXPECT_EQ(translate.getElement(MatrixType::MT_3D_4x4, 1, 3), 2);
    EXPECT_THROW((void)translate.getElement(MatrixType::MT_2D_2x3, 2, 0), std::out_of_range);
    EXPECT_EQ(MatrixType::MT_3D_3x4.elements(), 12);
    EXPECT_EQ(MatrixType::MT_2D_3x3.rows(), 3);
    EXPECT_TRUE(MatrixType::MT_2D_3x3.is2D());
    EXPECT_EQ(MatrixType::MT_3D_4x4.columns(), 4);

    Affine affine;
    std::vector<bool> identity;
    affine.identityProperty().addListener([&](const auto&, bool, bool now) { identity.push_back(now); });
    affine.setElement(MatrixType::MT_3D_3x4, 1, 3, 7);
    EXPECT_EQ(affine.getTy(), 7);
    affine.setToIdentity();
    EXPECT_EQ(identity, (std::vector<bool>{false, true}));
    EXPECT_TRUE(affine.type2DProperty().get());
    affine.setElement(MatrixType::MT_3D_3x4, 0, 2, 1); // mxz: the transform is no longer 2D (Transform3DTests)
    EXPECT_FALSE(affine.type2DProperty().get());
}

TEST(Transforms, PartsOfArrays)
{
    const Translate move(10, 20);
    std::vector<double> points{0, 0, 1, 1, 2, 2, 3, 3};
    move.transform2DPoints(points, 2, points, 4, 2); // overlapping: the points 1 and 2 go to the places 2 and 3
    EXPECT_EQ(points, (std::vector<double>{0, 0, 1, 1, 11, 21, 12, 22}));
    move.inverseTransform2DPoints(points, 4, points, 0, 1);
    EXPECT_EQ(points[0], 1);
    EXPECT_THROW(move.transform2DPoints(points, 6, points, 0, 2), std::out_of_range);
}
