// SPDX-License-Identifier: MIT
// The third dimension of nodes. The expected numbers were printed by JavaFX 21 for the same calls
// (tools/javafx-probes/Node3DLab, Node3DLab-fx.txt); JavaFX computes bounds in floats, CNAUI in doubles.
#include <gtest/gtest.h>

#include <memory>

#include "CNAUI/scene/DepthTest.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/transform/Rotate.hpp"

using namespace cnaui::scene;
using cnaui::geometry::Bounds;
using cnaui::geometry::Point2D;
using cnaui::geometry::Point3D;
using cnaui::scene::transform::Matrix;
using cnaui::scene::transform::Rotate;

namespace
{
    void expect(const Matrix& m, const std::vector<double>& wanted)
    {
        const std::vector<double> got{m.getMxx(), m.getMxy(), m.getMxz(), m.getTx(), m.getMyx(), m.getMyy(), m.getMyz(), m.getTy(), m.getMzx(), m.getMzy(), m.getMzz(), m.getTz()};
        for (std::size_t i = 0; i < got.size(); ++i)
            EXPECT_NEAR(got[i], wanted[i], 1e-9) << "element " << i;
    }
    void expect(const Bounds& b, double minX, double minY, double minZ, double width, double height, double depth)
    {
        EXPECT_NEAR(b.getMinX(), minX, 1e-5);
        EXPECT_NEAR(b.getMinY(), minY, 1e-5);
        EXPECT_NEAR(b.getMinZ(), minZ, 1e-5);
        EXPECT_NEAR(b.getWidth(), width, 1e-5);
        EXPECT_NEAR(b.getHeight(), height, 1e-5);
        EXPECT_NEAR(b.getDepth(), depth, 1e-5);
    }
    void expect(Point3D p, double x, double y, double z)
    {
        EXPECT_NEAR(p.getX(), x, 1e-9);
        EXPECT_NEAR(p.getY(), y, 1e-9);
        EXPECT_NEAR(p.getZ(), z, 1e-9);
    }
    void expect(Point2D p, double x, double y)
    {
        EXPECT_NEAR(p.getX(), x, 1e-5);
        EXPECT_NEAR(p.getY(), y, 1e-5);
    }
}

TEST(Nodes3D, PropertiesAndTheirMatrixLikeJavaFX)
{
    auto r = std::make_shared<shape::Rectangle>(10, 20, 100, 50);
    EXPECT_EQ(r->getTranslateZ(), 0);
    EXPECT_EQ(r->getScaleZ(), 1);
    EXPECT_EQ(r->getRotationAxis(), Rotate::Z_AXIS);
    EXPECT_EQ(r->getDepthTest(), DepthTest::INHERIT);
    r->setRotationAxis(Rotate::Y_AXIS);
    r->setRotate(30);
    r->setTranslateZ(40);
    r->setScaleZ(2);
    r->setScaleX(1.5);
    // rotation and scale about the center of the layout bounds, in x, y and z
    expect(r->getLocalToParentTransform(), {1.299038105676658, 0, 0.9999999999999999, -17.94228634059948, 0, 1, 0, 0, -0.7499999999999999, 0, 1.7320508075688774, 85});
    expect(r->getBoundsInParent(), -4.951905250549316, 20, 2.5, 129.90380859375, 50, 75);
    auto inner = std::make_shared<Group>(r);
    inner->setTranslateZ(-5);
    inner->setRotationAxis(Point3D(1, 0, 0));
    inner->setRotate(20);
    auto root = std::make_shared<Group>(inner);
    expect(inner->getBoundsInLocal(), -4.951905250549316, 20, 2.5, 129.90380859375, 50, 75);
    expect(inner->getBoundsInParent(), -4.951905250549316, 8.681928634643555, -8.788976669311523, 129.90380859375, 72.63613891601562, 87.57795715332031);
    expect(r->getLocalToSceneTransform(), {1.299038105676658, 0, 0.9999999999999999, -17.94228634059948, 0.2565151074942515, 0.9396926207859084, -0.5923962654520477,
                                           -12.677074385020973, -0.7047694655894312, 0.3420201433256687, 1.6275953626987476, 61.89526148571079});
    expect(r->localToScene(0, 0, 0), -17.94228634059948, -12.677074385020973, 61.89526148571079);
    expect(r->localToScene(Point3D(10, 20, 5)), 0.048094716167099705, 5.719947778379474, 69.82594650982358);
    expect(r->sceneToLocal(r->localToScene(10, 20, 5)), 10, 20, 5);
    expect(r->localToParent(1, 2, 3), -13.643248234922822, 2, 89.44615242270663);
    expect(r->parentToLocal(r->localToParent(Point3D(1, 2, 3))), 1, 2, 3);
    // the 2D conversions leave z behind at each parent, as JavaFX does
    expect(r->localToScene(10, 20), -4.951905250549316, 35.18849182128906);
    expect(r->sceneToLocal(10, 20), 44.4658203125, 9.536979675292969);
    expect(r->localToScene(r->getBoundsInLocal()), -4.9519052838329, 8.68192910563971, -8.788976862613273, 129.9038105676658, 72.63614178872056, 87.57795372522655);
    expect(r->sceneToLocal(Bounds(0, 0, 0, 10, 10, 10)), 28.05945353861999, -9.25687295176428, -24.05799210090862, 10.04587857226818, 12.817127641115771, 8.049979070376988);
    expect(r->parentToLocal(Bounds(0, 0, 0, 10, 10, 10)), 35.35898384862245, 0, -32.32050807568877, 9.10683602522959, 10, 6.830127018922191);
    (void)root;
}

TEST(Nodes3D, DepthOfBoundsLikeJavaFX)
{
    auto plain = std::make_shared<shape::Rectangle>(0, 0, 10, 10);
    plain->setTranslateZ(7);
    expect(plain->getBoundsInParent(), 0, 0, 7, 10, 10, 0);
    expect(plain->getLocalToParentTransform(), {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 7});
    EXPECT_FALSE(plain->getBoundsInParent().contains(5, 5)); // the 2D query asks at z = 0
    auto tilted = std::make_shared<shape::Rectangle>(0, 0, 100, 100);
    tilted->setRotationAxis(Rotate::X_AXIS);
    tilted->setRotate(90);
    expect(tilted->getBoundsInParent(), 0, 50, -50, 100, 0, 100);
    auto noAxis = std::make_shared<shape::Rectangle>(0, 0, 100, 100);
    noAxis->setRotationAxis(Point3D(0, 0, 0));
    noAxis->setRotate(45);
    expect(noAxis->getLocalToParentTransform(), {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0});
    auto group = std::make_shared<Group>(plain, tilted);
    expect(group->getBoundsInLocal(), 0, 0, -50, 100, 50, 100);
    expect(group->getLayoutBounds(), 0, 0, -50, 100, 50, 100);
    group->setDepthTest(DepthTest::DISABLE);
    EXPECT_EQ(group->getDepthTest(), DepthTest::DISABLE);
}
