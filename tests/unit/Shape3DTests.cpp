// SPDX-License-Identifier: MIT
// The 3D shapes of JavaFX 21: their values (tools/javafx-probes/Shape3DLab, MaterialLab) and how they are drawn
// (DefaultLightLab, MeshShapeLab, TexCoordLab, WindingLab, SmoothingLab), compared line by line with the labs.
#include "UiFixture.hpp"

#include <fstream>
#include <map>
#include <regex>
#include <span>
#include <sstream>
#include <string>

#include "CNAUI/application/Platform.hpp"
#include "CNAUI/animation/RotateTransition.hpp"
#include "CNAUI/scene/DepthTest.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/LightBase.hpp"
#include "CNAUI/scene/ParallelCamera.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/SubScene.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/paint/PhongMaterial.hpp"
#include "CNAUI/scene/shape/Box.hpp"
#include "CNAUI/scene/shape/Cylinder.hpp"
#include "CNAUI/scene/shape/MeshView.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/shape/Sphere.hpp"
#include "CNAUI/scene/shape/TriangleMesh.hpp"
#include "CNAUI/scene/transform/Rotate.hpp"
#include "CNAUI/scene/transform/Translate.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::shape;
using cnaui::geometry::Bounds;
using cnaui::scene::paint::Color;
using cnaui::scene::paint::PhongMaterial;

namespace
{
    std::vector<std::string> labLines(const std::string& name)
    {
        std::ifstream in(std::string(CNAUI_TEST_PROBES) + "/" + name);
        std::vector<std::string> lines;
        for (std::string line; std::getline(in, line);)
            lines.push_back(line);
        return lines;
    }

    std::uint32_t rgbAt(const std::shared_ptr<image::WritableImage>& image, int x, int y) { return image->getPixelReader()->getArgb(x, y) & 0xffffffU; }

    int channelDifference(std::uint32_t a, std::uint32_t b)
    {
        int most = 0;
        for (int shift : {0, 8, 16})
            most = std::max(most, std::abs(static_cast<int>((a >> shift) & 255) - static_cast<int>((b >> shift) & 255)));
        return most;
    }
}

TEST(Shapes3D, ValuesLikeJavaFX)
{
    const Box box;
    EXPECT_EQ(box.getMaterial(), nullptr);
    EXPECT_EQ(box.getDrawMode(), DrawMode::FILL);
    EXPECT_EQ(box.getCullFace(), CullFace::BACK);
    EXPECT_EQ(box.getBoundsInLocal(), Bounds(-1, -1, -1, 2, 2, 2));
    EXPECT_EQ(box.getTypeSelector(), "Box");
    EXPECT_TRUE(box.getStyleClass().isEmpty());
    EXPECT_FALSE(box.isPickOnBounds());
    EXPECT_EQ(box.getDepthTest(), DepthTest::INHERIT);
    EXPECT_EQ(Box::DEFAULT_SIZE, 2);
    EXPECT_EQ(Box(100, 50, 20).getBoundsInLocal(), Bounds(-50, -25, -10, 100, 50, 20));
    EXPECT_TRUE(Box(-10, 20, 30).getBoundsInLocal().isEmpty());
    const Sphere sphere;
    EXPECT_EQ(sphere.getRadius(), 1);
    EXPECT_EQ(sphere.getDivisions(), 64);
    EXPECT_EQ(sphere.getBoundsInLocal(), Bounds(-1, -1, -1, 2, 2, 2));
    EXPECT_EQ(sphere.getTypeSelector(), "Sphere");
    for (const auto& [asked, got] : std::map<int, int>{{-1, 1}, {0, 1}, {1, 1}, {2, 2}, {3, 3}, {5, 5}, {7, 7}, {64, 64}})
        EXPECT_EQ(Sphere(50, asked).getDivisions(), got) << asked;
    EXPECT_TRUE(Sphere(-5).getBoundsInLocal().isEmpty());
    const Cylinder cylinder;
    EXPECT_EQ(cylinder.getRadius(), 1);
    EXPECT_EQ(cylinder.getHeight(), 2);
    EXPECT_EQ(cylinder.getDivisions(), 64);
    EXPECT_EQ(cylinder.getBoundsInLocal(), Bounds(-1, -1, -1, 2, 2, 2));
    for (const auto& [asked, got] : std::map<int, int>{{-1, 3}, {0, 3}, {1, 3}, {2, 3}, {3, 3}, {5, 5}, {64, 64}})
        EXPECT_EQ(Cylinder(50, 100, asked).getDivisions(), got) << asked;
    const MeshView empty;
    EXPECT_EQ(empty.getMesh(), nullptr);
    EXPECT_TRUE(empty.getBoundsInLocal().isEmpty());
    EXPECT_EQ(empty.getTypeSelector(), "MeshView");
}

TEST(Shapes3D, TriangleMeshesLikeJavaFX)
{
    TriangleMesh mesh;
    EXPECT_EQ(mesh.getVertexFormat(), VertexFormat::POINT_TEXCOORD);
    EXPECT_EQ(mesh.getPointElementSize(), 3);
    EXPECT_EQ(mesh.getNormalElementSize(), 3);
    EXPECT_EQ(mesh.getTexCoordElementSize(), 2);
    EXPECT_EQ(mesh.getFaceElementSize(), 6);
    EXPECT_EQ(TriangleMesh(VertexFormat::POINT_NORMAL_TEXCOORD).getFaceElementSize(), 9);
    EXPECT_EQ(VertexFormat::POINT_NORMAL_TEXCOORD.toString(), "POINT_NORMAL_TEXCOORD");
    EXPECT_EQ(VertexFormat::POINT_NORMAL_TEXCOORD.getNormalIndexOffset(), 1);
    EXPECT_EQ(VertexFormat::POINT_NORMAL_TEXCOORD.getTexCoordIndexOffset(), 2);
    EXPECT_EQ(VertexFormat::POINT_NORMAL_TEXCOORD.getVertexIndexSize(), 3);
    EXPECT_EQ(VertexFormat::POINT_TEXCOORD.getNormalIndexOffset(), -1);
    EXPECT_EQ(VertexFormat::POINT_TEXCOORD.getTexCoordIndexOffset(), 1);
    EXPECT_EQ(VertexFormat::POINT_TEXCOORD.getVertexIndexSize(), 2);

    auto triangle = std::make_shared<TriangleMesh>();
    triangle->getPoints().addAll(0, 0, 0, 100, 0, 0, 0, 50, 30);
    triangle->getTexCoords().addAll(0, 0);
    triangle->getFaces().addAll(0, 0, 1, 0, 2, 0);
    MeshView view(triangle);
    EXPECT_EQ(view.getBoundsInLocal(), Bounds(0, 0, 0, 100, 50, 30));
    int invalidated = 0;
    auto watch = view.boundsInLocalProperty().subscribe([&] { ++invalidated; });
    triangle->getFaces().addAll(0, 0, 1, 0, 7, 0); // a point that is not there: not drawn
    EXPECT_EQ(triangle->geometry().triangles.size(), 3U);
    EXPECT_TRUE(triangle->getFaceSmoothingGroups().size() == 0);
    auto unused = std::make_shared<TriangleMesh>();
    unused->getPoints().addAll(-500, -500, -500, 0, 0, 0, 10, 0, 0, 0, 10, 0);
    unused->getTexCoords().addAll(0, 0);
    unused->getFaces().addAll(1, 0, 2, 0, 3, 0);
    EXPECT_EQ(MeshView(unused).getBoundsInLocal(), Bounds(-500, -500, -500, 510, 510, 500)); // all points, as in JavaFX
    triangle->getPoints().set(4, -20);
    EXPECT_GT(invalidated, 0); // CNAUI follows the mesh at once; JavaFX at the next pulse
    EXPECT_EQ(view.getBoundsInLocal(), Bounds(0, -20, 0, 100, 70, 30));
}

TEST(Shapes3D, BoundsOfTurnedShapesLikeJavaFX)
{
    auto box = std::make_shared<Box>(10, 20, 30);
    box->setTranslateZ(5);
    box->setRotationAxis(transform::Rotate::Y_AXIS);
    box->setRotate(90);
    const Bounds turned = box->getBoundsInParent();
    EXPECT_NEAR(turned.getMinX(), -15, 1e-9);
    EXPECT_NEAR(turned.getMinY(), -10, 1e-9);
    EXPECT_NEAR(turned.getMinZ(), 0, 1e-9);
    EXPECT_NEAR(turned.getWidth(), 30, 1e-9);
    EXPECT_NEAR(turned.getHeight(), 20, 1e-9);
    EXPECT_NEAR(turned.getDepth(), 10, 1e-9);
    EXPECT_EQ(Group(std::make_shared<Box>(10, 10, 10)).getBoundsInLocal(), Bounds(-5, -5, -5, 10, 10, 10));
}

TEST(Shapes3D, PhongMaterialLikeJavaFX)
{
    PhongMaterial material;
    EXPECT_EQ(material.toString(), "PhongMaterial[diffuseColor=0xffffffff, specularColor=null, specularPower=32.0, diffuseMap=null, specularMap=null, bumpMap=null, "
                                   "selfIlluminationMap=null]");
    EXPECT_EQ(PhongMaterial(Color::RED).toString().substr(0, 37), "PhongMaterial[diffuseColor=0xff0000ff");
    material.setSpecularColor(Color::WHITE);
    material.setSpecularPower(-5);
    EXPECT_EQ(material.getSpecularPower(), -5);
    EXPECT_NE(material.toString().find("specularColor=0xffffffff, specularPower=-5.0"), std::string::npos);
    material.setDiffuseColor(std::nullopt);
    EXPECT_FALSE(material.getDiffuseColor());
    EXPECT_EQ(PhongMaterial(Color::BLUE, nullptr, nullptr, nullptr, nullptr).toString().substr(0, 37), "PhongMaterial[diffuseColor=0x0000ffff");
    int changes = 0;
    auto watch = material.subscribe([&] { ++changes; });
    material.setSpecularPower(4);
    material.setDiffuseColor(Color::GREEN);
    EXPECT_EQ(changes, 2);
}

class ShapesDrawn : public cnaui::test::UiTest
{
};

TEST_F(ShapesDrawn, LitFromTheEyeWithoutLightsLikeJavaFX)
{
    // DefaultLightLab: boxes and a sphere through a perspective camera, six materials (the last without a diffuse
    // colour, which leaves the shapes out), nine samples each.
    const auto lines = labLines("DefaultLightLab-fx.txt");
    ASSERT_GE(lines.size(), 7U);
    std::vector<std::shared_ptr<PhongMaterial>> materials{nullptr, std::make_shared<PhongMaterial>(Color::RED), std::make_shared<PhongMaterial>(Color::RED),
                                                          std::make_shared<PhongMaterial>(Color::RED), std::make_shared<PhongMaterial>(Color::gray(0.5)),
                                                          std::make_shared<PhongMaterial>(std::nullopt)};
    materials[2]->setSpecularColor(Color::WHITE);
    materials[3]->setSpecularColor(Color::WHITE);
    materials[3]->setSpecularPower(4);
    const std::regex sample(R"(\((\d+),(\d+)\)=([0-9a-f]{6}))");
    int compared = 0, worst = 0;
    for (std::size_t i = 0; i < materials.size(); ++i)
    {
        auto front = std::make_shared<Box>(100, 100, 100);
        front->setTranslateX(100);
        front->setTranslateY(150);
        auto turned = std::make_shared<Box>(100, 100, 100);
        turned->setTranslateX(300);
        turned->setTranslateY(150);
        turned->setRotationAxis(transform::Rotate::Y_AXIS);
        turned->setRotate(30);
        auto ball = std::make_shared<Sphere>(40);
        ball->setTranslateX(200);
        ball->setTranslateY(250);
        for (const auto& s : std::initializer_list<std::shared_ptr<Shape3D>>{front, turned, ball})
            s->setMaterial(materials[i]);
        Scene seen(std::make_shared<Group>(front, turned, ball), 400, 300, true);
        seen.setFill(Color::WHITE);
        seen.setCamera(std::make_shared<PerspectiveCamera>());
        const auto image = seen.snapshot();
        const std::string& line = lines[i + 1];
        for (std::sregex_iterator it(line.begin(), line.end(), sample), end; it != end; ++it)
        {
            const int x = std::stoi((*it)[1]), y = std::stoi((*it)[2]);
            const auto expected = static_cast<std::uint32_t>(std::stoul((*it)[3], nullptr, 16));
            const int difference = channelDifference(rgbAt(image, x, y), expected);
            worst = std::max(worst, difference);
            EXPECT_LE(difference, 3) << line.substr(0, line.find(':')) << " at " << x << "," << y << ": " << std::hex << rgbAt(image, x, y) << " vs " << expected;
            ++compared;
        }
    }
    EXPECT_EQ(compared, 54);
    std::printf("largest difference per channel: %d\n", worst);
}

TEST_F(ShapesDrawn, SpheresAndCylindersDividedLikeJavaFX)
{
    // MeshShapeLab: where the black silhouette reaches on rows through a 300x300 view, from the front and along y.
    const auto lines = labLines("MeshShapeLab-fx.txt");
    ASSERT_EQ(lines.size(), 10U);
    const std::regex row(R"(y(\d+):(-|(\d+)\.\.(\d+)))");
    int compared = 0;
    for (const std::string& line : lines)
    {
        const std::string name = line.substr(0, line.find(" from"));
        const bool fromAbove = line.find("from above") != std::string::npos;
        const int divisions = std::stoi(name.substr(name.find(' ') + 1));
        std::shared_ptr<Shape3D> shape;
        if (name.starts_with("sphere"))
            shape = std::make_shared<Sphere>(100, divisions);
        else
            shape = std::make_shared<Cylinder>(100, 200, divisions);
        shape->setMaterial(std::make_shared<PhongMaterial>(Color::BLACK));
        shape->getTransforms().add(std::make_shared<transform::Translate>(150, 150, 0));
        if (fromAbove)
            shape->getTransforms().add(std::make_shared<transform::Rotate>(90, transform::Rotate::X_AXIS));
        Scene seen(std::make_shared<Group>(shape), 300, 300, true);
        seen.setFill(Color::WHITE);
        seen.setCamera(std::make_shared<ParallelCamera>());
        const auto image = seen.snapshot();
        for (std::sregex_iterator it(line.begin(), line.end(), row), end; it != end; ++it)
        {
            const int y = std::stoi((*it)[1]);
            int x0 = -1, x1 = -1;
            for (int x = 0; x < 300; ++x)
                if (rgbAt(image, x, y) != 0xffffffU)
                {
                    if (x0 < 0)
                        x0 = x;
                    x1 = x;
                }
            ++compared;
            if ((*it)[2] == "-")
            {
                EXPECT_EQ(x0, -1) << line.substr(0, line.find(':')) << " y " << y;
                continue;
            }
            // The pole of the sphere of four divisions lies exactly on the edge of row 50: JavaFX fills one pixel of
            // it, CNAUI none, as both pixels the tip touches lie on its edges.
            if (x0 == -1 && std::stoi((*it)[4]) - std::stoi((*it)[3]) <= 1 && name == "sphere 4")
                continue;
            EXPECT_NEAR(x0, std::stoi((*it)[3]), 1) << line.substr(0, line.find(':')) << " y " << y << ": " << x0 << ".." << x1;
            EXPECT_NEAR(x1, std::stoi((*it)[4]), 1) << line.substr(0, line.find(':')) << " y " << y << ": " << x0 << ".." << x1;
        }
    }
    EXPECT_EQ(compared, 150);
}

TEST_F(ShapesDrawn, TexturesLieWhereJavaFXPutsThem)
{
    // TexCoordLab: a map of four quadrants on each side of a box, a sphere and a cylinder, as letters on a grid.
    const auto lines = labLines("TexCoordLab-fx.txt");
    auto map = std::make_shared<image::WritableImage>(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
            map->getPixelWriter()->setColor(x, y, y < 32 ? (x < 32 ? Color::RED : Color::LIME) : (x < 32 ? Color::BLUE : Color::YELLOW));
    const auto letter = [](std::uint32_t rgb) {
        const int r = static_cast<int>(rgb >> 16) & 255, g = static_cast<int>(rgb >> 8) & 255, b = static_cast<int>(rgb) & 255;
        if (r < 40 && g < 40 && b < 40)
            return '.';
        if (r > 200 && g > 200 && b < 60)
            return 'y';
        if (r > 200 && g < 60 && b < 60)
            return 'r';
        if (g > 200 && r < 60 && b < 60)
            return 'g';
        if (b > 200 && r < 60 && g < 60)
            return 'b';
        return '?';
    };
    int views = 0, cells = 0, wrong = 0;
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        if (lines[i].empty() || lines[i].starts_with("  "))
            continue;
        const std::string& title = lines[i];
        std::shared_ptr<Shape3D> shape;
        if (title.starts_with("Box"))
            shape = std::make_shared<Box>(200, 200, 200);
        else if (title.starts_with("Sphere"))
            shape = std::make_shared<Sphere>(100);
        else
            shape = std::make_shared<Cylinder>(100, 200);
        auto material = std::make_shared<PhongMaterial>(Color::WHITE);
        material->setDiffuseMap(map);
        shape->setMaterial(material);
        shape->getTransforms().add(std::make_shared<transform::Translate>(150, 150, 0));
        if (title.find("90 about y") != std::string::npos && title.find("-90 about y") == std::string::npos)
            shape->getTransforms().add(std::make_shared<transform::Rotate>(90, transform::Rotate::Y_AXIS));
        if (title.find("-90 about x") != std::string::npos)
            shape->getTransforms().add(std::make_shared<transform::Rotate>(-90, transform::Rotate::X_AXIS));
        if (title.find("180 about y") != std::string::npos)
            shape->getTransforms().add(std::make_shared<transform::Rotate>(180, transform::Rotate::Y_AXIS));
        if (title.find("-90 about y") != std::string::npos)
            shape->getTransforms().add(std::make_shared<transform::Rotate>(-90, transform::Rotate::Y_AXIS));
        if (title.find(" 90 about x") != std::string::npos && title.find("-90 about x") == std::string::npos)
            shape->getTransforms().add(std::make_shared<transform::Rotate>(90, transform::Rotate::X_AXIS));
        Scene seen(std::make_shared<Group>(shape, std::make_shared<AmbientLight>(Color::WHITE)), 300, 300, true);
        seen.setFill(Color::BLACK);
        seen.setCamera(std::make_shared<ParallelCamera>());
        const auto image = seen.snapshot();
        ++views;
        for (int row = 0; row < 13; ++row)
        {
            const std::string& expected = lines[i + 1 + static_cast<std::size_t>(row)];
            for (int column = 0; column < 25; ++column)
            {
                const char want = expected[2 + static_cast<std::size_t>(column)];
                if (want == '?')
                    continue;
                const std::uint32_t rgb = rgbAt(image, 55 + 8 * column, 55 + 15 * row);
                ++cells;
                if (letter(rgb) != want)
                {
                    ++wrong;
                    ADD_FAILURE() << title << " row " << row << " column " << column << ": " << letter(rgb) << " instead of " << want;
                }
            }
        }
    }
    EXPECT_EQ(views, 18);
    EXPECT_GT(cells, 4900); // every cell with a letter
    EXPECT_EQ(wrong, 0);
}

TEST_F(ShapesDrawn, FacesTurnedAwayAndLinesLikeJavaFX)
{
    // WindingLab: a face whose corners run counter-clockwise on the screen is turned to the camera; a back face that
    // is drawn is lit black; lines are a pixel wide, a line at y 50 lies on row 49.
    const auto triangle = [](float x, std::array<int, 3> order) {
        auto mesh = std::make_shared<TriangleMesh>();
        mesh->getPoints().addAll(x, 50, 0, x + 100, 50, 0, x, 150, 0);
        mesh->getTexCoords().addAll(0, 0);
        mesh->getFaces().addAll(order[0], 0, order[1], 0, order[2], 0);
        auto view = std::make_shared<MeshView>(mesh);
        view->setMaterial(std::make_shared<PhongMaterial>(Color::WHITE));
        return view;
    };
    const std::map<CullFace, std::pair<std::uint32_t, std::uint32_t>> expected{
        {CullFace::NONE, {0x000000, 0xfcfcfc}}, {CullFace::BACK, {0x000000, 0xfcfcfc}}, {CullFace::FRONT, {0x000000, 0x000000}}};
    for (const auto& [cull, colours] : expected)
    {
        auto a = triangle(20, {0, 1, 2}), b = triangle(220, {0, 2, 1});
        a->setCullFace(cull);
        b->setCullFace(cull);
        Scene seen(std::make_shared<Group>(a, b), 400, 300, true);
        seen.setFill(Color::BLACK);
        seen.setCamera(std::make_shared<PerspectiveCamera>());
        const auto image = seen.snapshot();
        EXPECT_LE(channelDifference(rgbAt(image, 50, 80), colours.first), 2) << static_cast<int>(cull);
        EXPECT_LE(channelDifference(rgbAt(image, 250, 80), colours.second), 2) << static_cast<int>(cull);
    }
    auto lines = triangle(20, {0, 2, 1});
    lines->setDrawMode(DrawMode::LINE);
    lines->setCullFace(CullFace::NONE);
    Scene seen(std::make_shared<Group>(lines), 400, 300, true);
    seen.setFill(Color::BLACK);
    seen.setCamera(std::make_shared<PerspectiveCamera>());
    const auto image = seen.snapshot();
    for (int y = 45; y <= 56; ++y)
        EXPECT_EQ(rgbAt(image, 60, y) != 0, y == 49) << "column 60, y " << y;
    for (int x = 15; x <= 26; ++x)
        EXPECT_EQ(rgbAt(image, x, 100) != 0, x == 19) << "row 100, x " << x;
    EXPECT_LE(channelDifference(rgbAt(image, 60, 49), 0xf4f4f4), 3);
    EXPECT_LE(channelDifference(rgbAt(image, 19, 100), 0xf2f2f2), 3);
    EXPECT_EQ(rgbAt(image, 40, 70), 0U);
}

TEST_F(ShapesDrawn, FacesSmoothedLikeJavaFX)
{
    // SmoothingLab: two triangles folded along a shared edge, smooth without groups and with one group, sharp with
    // two groups or with the points given twice.
    const auto lines = labLines("SmoothingLab-fx.txt");
    ASSERT_EQ(lines.size(), 4U);
    const std::regex sample(R"((\d+):([0-9a-f]{6}))");
    int compared = 0;
    for (int k = 0; k < 4; ++k)
    {
        auto mesh = std::make_shared<TriangleMesh>();
        mesh->getPoints().addAll(200, 50, 0, 200, 250, 0, 60, 150, 140, 340, 150, 140, 200, 50, 0, 200, 250, 0);
        mesh->getTexCoords().addAll(0, 0);
        if (k < 3)
            mesh->getFaces().addAll(0, 0, 2, 0, 1, 0, 0, 0, 1, 0, 3, 0);
        else
            mesh->getFaces().addAll(0, 0, 2, 0, 1, 0, 4, 0, 5, 0, 3, 0);
        if (k == 1)
            mesh->getFaceSmoothingGroups().addAll(1, 1);
        if (k == 2)
            mesh->getFaceSmoothingGroups().addAll(1, 2);
        auto view = std::make_shared<MeshView>(mesh);
        view->setMaterial(std::make_shared<PhongMaterial>(Color::WHITE));
        view->setCullFace(CullFace::NONE);
        Scene seen(std::make_shared<Group>(view), 400, 300, true);
        seen.setFill(Color::BLACK);
        seen.setCamera(std::make_shared<PerspectiveCamera>());
        const auto image = seen.snapshot();
        const std::string& line = lines[static_cast<std::size_t>(k)];
        const std::string rest = line.substr(line.find(':') + 1);
        for (std::sregex_iterator it(rest.begin(), rest.end(), sample), end; it != end; ++it)
        {
            const int x = std::stoi((*it)[1]);
            const auto want = static_cast<std::uint32_t>(std::stoul((*it)[2], nullptr, 16));
            // Sharp folds match to 3. Between smoothed corners JavaFX shades up to 8 darker than normals that are
            // interpolated and made of length 1 again, which is what CNAUI does (at x 110: N·L 0.719, 0xb7 to 0xb8,
            // where JavaFX has 0xb1).
            EXPECT_LE(channelDifference(rgbAt(image, x, 150), want), k < 2 ? 8 : 3) << line.substr(0, line.find(':')) << " at " << x << ": " << std::hex << rgbAt(image, x, 150);
            ++compared;
        }
    }
    EXPECT_EQ(compared, 40);
}

TEST_F(ShapesDrawn, InAFlatSceneLikeJavaFX)
{
    // Without a camera and a depth buffer: seen straight on, lit from the eye of the default camera (ParallelLightLab:
    // a face at the middle is white), and left out farther than half the larger side of the scene (ProjectionLab).
    auto near = std::make_shared<Box>(100, 100, 100);
    near->setTranslateX(200);
    near->setTranslateY(150);
    near->setMaterial(std::make_shared<PhongMaterial>(Color::RED));
    auto far = std::make_shared<Box>(50, 50, 50);
    far->setTranslateX(50);
    far->setTranslateY(50);
    far->setTranslateZ(1000);
    far->setMaterial(std::make_shared<PhongMaterial>(Color::BLUE));
    Scene seen(std::make_shared<Group>(near, far), 400, 300);
    seen.setFill(Color::WHITE);
    const auto image = seen.snapshot();
    EXPECT_LE(channelDifference(rgbAt(image, 200, 150), 0xff0000), 1);
    EXPECT_LE(channelDifference(rgbAt(image, 160, 150), 0xfe0000), 1); // N·L 0.9969 from (160, 150, -50)
    EXPECT_GT((rgbAt(image, 151, 150) >> 16) & 255U, 240U);
    EXPECT_LT((rgbAt(image, 151, 150) >> 8) & 255U, 10U);
    EXPECT_EQ(rgbAt(image, 148, 150), 0xffffffU); // the box is 100 wide, seen without perspective
    EXPECT_EQ(rgbAt(image, 50, 50), 0xffffffU);   // the far box is left out
}

TEST(Lights, ValuesLikeJavaFX)
{
    const PointLight point;
    EXPECT_EQ(point.getColor(), Color::WHITE);
    EXPECT_TRUE(point.isLightOn());
    EXPECT_EQ(point.getMaxRange(), std::numeric_limits<double>::infinity());
    EXPECT_EQ(point.getConstantAttenuation(), 1);
    EXPECT_EQ(point.getLinearAttenuation(), 0);
    EXPECT_EQ(point.getQuadraticAttenuation(), 0);
    EXPECT_TRUE(point.getBoundsInLocal().isEmpty());
    EXPECT_TRUE(point.getScope().isEmpty());
    EXPECT_EQ(point.getTypeSelector(), "PointLight");
    const SpotLight spot;
    EXPECT_EQ(spot.getDirection(), cnaui::geometry::Point3D(0, 0, 1));
    EXPECT_EQ(spot.getInnerAngle(), 0);
    EXPECT_EQ(spot.getOuterAngle(), 30);
    EXPECT_EQ(spot.getFalloff(), 1);
    EXPECT_EQ(spot.getTypeSelector(), "SpotLight");
    EXPECT_EQ(DirectionalLight().getDirection(), cnaui::geometry::Point3D(0, 0, 1));
    EXPECT_EQ(DirectionalLight().getTypeSelector(), "DirectionalLight");
    EXPECT_EQ(AmbientLight().getColor(), Color::WHITE);
    EXPECT_EQ(AmbientLight().getTypeSelector(), "AmbientLight");
    EXPECT_TRUE(AmbientLight().getStyleClass().isEmpty());
    EXPECT_TRUE(cnaui::application::Platform::isSupported(cnaui::application::ConditionalFeature::SCENE3D));
}

namespace
{
    /// A white wall whose face is at z 0 and fills a 400x300 scene, seen through a perspective camera.
    std::shared_ptr<Box> wall(double width = 400, double x = 200)
    {
        auto box = std::make_shared<Box>(width, 300, 10);
        box->setTranslateX(x);
        box->setTranslateY(150);
        box->setTranslateZ(5);
        box->setMaterial(std::make_shared<PhongMaterial>(Color::WHITE));
        return box;
    }

    template <typename L>
    std::shared_ptr<L> placed(std::shared_ptr<L> light, double x, double y, double z)
    {
        light->setTranslateX(x);
        light->setTranslateY(y);
        light->setTranslateZ(z);
        return light;
    }

    /// Compares the samples "x:rrggbb" of a lab line (after its name) and "| x,y:rrggbb" with the picture.
    void compareRow(const std::shared_ptr<image::WritableImage>& image, const std::string& line, int y, int tolerance, int& compared)
    {
        const std::string name = line.substr(0, line.find(':'));
        const std::string rest = line.substr(line.find(':') + 1);
        const std::regex sample(R"((\d+)(?:,(\d+))?:([0-9a-f]{6}))");
        for (std::sregex_iterator it(rest.begin(), rest.end(), sample), end; it != end; ++it)
        {
            const int x = std::stoi((*it)[1]), at = (*it)[2].matched ? std::stoi((*it)[2]) : y;
            const auto want = static_cast<std::uint32_t>(std::stoul((*it)[3], nullptr, 16));
            EXPECT_LE(channelDifference(rgbAt(image, x, at), want), tolerance) << name << " at " << x << "," << at << ": " << std::hex << rgbAt(image, x, at) << " vs " << want;
            ++compared;
        }
    }
}

TEST_F(ShapesDrawn, LightsLikeJavaFX)
{
    // LightLab: one light, or two, at a time on a white wall, sampled along the middle row and above and below.
    const auto lines = labLines("LightLab-fx.txt");
    ASSERT_EQ(lines.size(), 29U); // four lines of defaults, then 25 cases
    std::map<std::string, std::string> measured;
    for (const auto& line : lines)
        measured[line.substr(0, line.find(':'))] = line;
    const auto point = [](Color c, double x, double z) { return placed(std::make_shared<PointLight>(c), x, 150, z); };
    struct Case
    {
        std::string name;
        std::optional<Color> specular;
        std::vector<NodePtr> lights;
    };
    std::vector<Case> cases;
    cases.push_back({"no light", std::nullopt, {}});
    cases.push_back({"no light, white highlight", Color::WHITE, {}});
    cases.push_back({"ambient white", std::nullopt, {std::make_shared<AmbientLight>()}});
    cases.push_back({"ambient 0.3 grey", std::nullopt, {std::make_shared<AmbientLight>(Color::gray(0.3))}});
    cases.push_back({"point at 200,150,-300", std::nullopt, {point(Color::WHITE, 200, -300)}});
    cases.push_back({"point at 0,150,-100", std::nullopt, {point(Color::WHITE, 0, -100)}});
    cases.push_back({"point at 200,150,-300 red", std::nullopt, {point(Color::RED, 200, -300)}});
    auto linear = point(Color::WHITE, 200, -100);
    linear->setLinearAttenuation(0.01);
    cases.push_back({"point linear 0.01", std::nullopt, {linear}});
    auto quadratic = point(Color::WHITE, 200, -100);
    quadratic->setQuadraticAttenuation(0.0001);
    cases.push_back({"point quadratic 0.0001", std::nullopt, {quadratic}});
    auto constant = point(Color::WHITE, 200, -100);
    constant->setConstantAttenuation(2);
    cases.push_back({"point constant 2", std::nullopt, {constant}});
    auto range = point(Color::WHITE, 200, -100);
    range->setMaxRange(150);
    cases.push_back({"point range 150", std::nullopt, {range}});
    auto off = point(Color::WHITE, 200, -100);
    off->setLightOn(false);
    cases.push_back({"point off", std::nullopt, {off}});
    cases.push_back({"point behind the wall", std::nullopt, {point(Color::WHITE, 200, 100)}});
    cases.push_back({"directional default", std::nullopt, {std::make_shared<DirectionalLight>()}});
    auto slanted = std::make_shared<DirectionalLight>();
    slanted->setDirection({1, 0, 1});
    cases.push_back({"directional 1,0,1", std::nullopt, {slanted}});
    auto backwards = std::make_shared<DirectionalLight>();
    backwards->setDirection({0, 0, -1});
    cases.push_back({"directional 0,0,-1", std::nullopt, {backwards}});
    cases.push_back({"spot default at 200,150,-200", std::nullopt, {placed(std::make_shared<SpotLight>(), 200, 150, -200)}});
    for (const double falloff : {1.0, 2.0})
    {
        auto spot = placed(std::make_shared<SpotLight>(), 200, 150, -200);
        spot->setInnerAngle(10);
        spot->setOuterAngle(30);
        spot->setFalloff(falloff);
        cases.push_back({falloff == 1 ? "spot inner 10 outer 30 falloff 1" : "spot inner 10 outer 30 falloff 2", std::nullopt, {spot}});
    }
    cases.push_back({"ambient 0.3 + point at 0,150,-100", std::nullopt, {std::make_shared<AmbientLight>(Color::gray(0.3)), point(Color::WHITE, 0, -100)}});
    cases.push_back({"two points", std::nullopt, {point(Color::gray(0.5), 0, -100), point(Color::gray(0.5), 400, -100)}});
    cases.push_back({"point at 0,150,-100 white highlight", Color::WHITE, {point(Color::WHITE, 0, -100)}});
    cases.push_back({"point at 200,150,-300 white highlight", Color::WHITE, {point(Color::WHITE, 200, -300)}});
    cases.push_back({"ambient with highlight", Color::WHITE, {std::make_shared<AmbientLight>()}});
    auto scoped = point(Color::WHITE, 0, -100);
    scoped->getScope().add(std::make_shared<Group>());
    cases.push_back({"point scoped to nothing else", std::nullopt, {scoped}});
    int compared = 0;
    for (const Case& c : cases)
    {
        ASSERT_TRUE(measured.contains(c.name)) << c.name;
        auto box = wall();
        if (c.specular)
            std::static_pointer_cast<PhongMaterial>(box->getMaterial())->setSpecularColor(*c.specular);
        auto root = std::make_shared<Group>(box);
        for (const auto& l : c.lights)
            root->getChildren().add(l);
        Scene seen(root, 400, 300, true);
        seen.setFill(Color::BLACK);
        seen.setCamera(std::make_shared<PerspectiveCamera>());
        compareRow(seen.snapshot(), measured[c.name], 150, 3, compared);
    }
    EXPECT_EQ(compared, 25 * 12);
}

TEST_F(ShapesDrawn, WhichLightsReachAShapeLikeJavaFX)
{
    // LightScopeLab and LightCountLab: invisible lights light, three lights besides ambient ones, scopes, sub-scenes.
    const auto lines = labLines("LightScopeLab-fx.txt");
    ASSERT_EQ(lines.size(), 15U);
    const auto point = [](Color c, double x) { return placed(std::make_shared<PointLight>(c), x, 150, -300); };
    auto a = wall(80, 40), b = wall(80, 120), c = wall(80, 200), d = wall(80, 280), e = wall(80, 360);
    auto left = std::make_shared<Group>(a, b), right = std::make_shared<Group>(d, e);
    auto root = std::make_shared<Group>();
    Scene seen(root, 400, 300, true);
    seen.setFill(Color::BLACK);
    seen.setCamera(std::make_shared<PerspectiveCamera>());
    int compared = 0;
    const auto check = [&](std::size_t line) { compareRow(seen.snapshot(), lines[line], 150, 3, compared); };
    auto invisible = point(Color::WHITE, 200);
    invisible->setVisible(false);
    root->getChildren().setAll({left, c, right, invisible});
    check(0);
    const std::vector<Color> colours{Color::rgb(64, 0, 0), Color::rgb(0, 64, 0), Color::rgb(0, 0, 64), Color::rgb(64, 64, 0), Color::rgb(0, 64, 64),
                                     Color::rgb(64, 0, 64), Color::rgb(32, 32, 32), Color::rgb(16, 16, 16), Color::rgb(8, 8, 8), Color::rgb(4, 4, 4)};
    std::size_t line = 1;
    for (const int n : {1, 2, 3, 4, 5, 6, 8, 10})
    {
        auto lights = std::make_shared<Group>();
        for (int i = 0; i < n; ++i)
            lights->getChildren().add(point(colours[static_cast<std::size_t>(i)], 200));
        root->getChildren().setAll({left, c, right, lights});
        check(line++);
    }
    auto scoped = point(Color::WHITE, 200);
    scoped->getScope().addAll(left, c);
    root->getChildren().setAll({left, c, right, scoped});
    check(line++);
    scoped->getScope().clear();
    scoped->getExclusionScope().add(left);
    check(line++);
    scoped->getScope().add(a);
    check(line++);
    scoped->getExclusionScope().setAll(a);
    scoped->getScope().setAll(left);
    check(line++);
    scoped->getScope().clear();
    scoped->getExclusionScope().clear();
    scoped->setTranslateX(40);
    check(line++);
    auto sub = std::make_shared<SubScene>(std::make_shared<Group>(wall(80, 40), point(Color::WHITE, 200)), 400, 300, true, SceneAntialiasing::DISABLED);
    root->getChildren().setAll({sub, point(Color::rgb(0, 0, 255), 360)});
    check(line++);
    EXPECT_EQ(compared, 15 * 5);

    const auto counts = labLines("LightCountLab-fx.txt");
    ASSERT_EQ(counts.size(), 9U);
    const auto middle = [&](std::vector<NodePtr> lights, const std::string& expected) {
        auto box = wall();
        auto group = std::make_shared<Group>(box);
        for (const auto& l : lights)
            group->getChildren().add(l);
        Scene lit(group, 400, 300, true);
        lit.setFill(Color::BLACK);
        lit.setCamera(std::make_shared<PerspectiveCamera>());
        const std::string want = expected.substr(expected.rfind(' ') + 1);
        EXPECT_LE(channelDifference(rgbAt(lit.snapshot(), 200, 150), static_cast<std::uint32_t>(std::stoul(want, nullptr, 16))), 2) << expected;
    };
    middle({std::make_shared<AmbientLight>(Color::rgb(64, 0, 0)), point(Color::rgb(0, 64, 0), 200), point(Color::rgb(0, 0, 64), 200), point(Color::rgb(64, 64, 64), 200)}, counts[4]);
    middle({point(Color::rgb(0, 64, 0), 200), point(Color::rgb(0, 0, 64), 200), point(Color::rgb(64, 64, 64), 200), std::make_shared<AmbientLight>(Color::rgb(64, 0, 0))}, counts[5]);
    middle({std::make_shared<AmbientLight>(Color::rgb(64, 0, 0)), std::make_shared<AmbientLight>(Color::rgb(0, 64, 0)), point(Color::rgb(0, 0, 64), 200), point(Color::rgb(64, 64, 64), 200)},
           counts[6]);
    auto away = point(Color::rgb(64, 0, 0), 200);
    away->getScope().add(std::make_shared<Group>());
    middle({away, point(Color::rgb(0, 64, 0), 200), point(Color::rgb(0, 0, 64), 200), point(Color::rgb(64, 64, 64), 200)}, counts[7]);
    auto dark = point(Color::rgb(64, 0, 0), 200);
    dark->setLightOn(false);
    middle({dark, point(Color::rgb(0, 64, 0), 200), point(Color::rgb(0, 0, 64), 200), point(Color::rgb(64, 64, 64), 200)}, counts[8]);
}

TEST_F(ShapesDrawn, SpecularAndSelfIlluminationMapsLikeJavaFX)
{
    // MapLab: the self-illumination map is added; the specular map is the colour of the highlight, times the
    // specular colour if there is one, and raises its power by the brightness of the texel (SpecularMapLab).
    const auto lines = labLines("MapLab-fx.txt");
    ASSERT_EQ(lines.size(), 6U);
    const auto plain = [](Color c) {
        auto image = std::make_shared<image::WritableImage>(8, 8);
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x)
                image->getPixelWriter()->setColor(x, y, c);
        return image;
    };
    struct Case
    {
        Color diffuse;
        std::optional<Color> specular;
        std::shared_ptr<image::WritableImage> specularMap, glowMap;
    };
    const Case cases[] = {{Color::BLACK, std::nullopt, nullptr, plain(Color::gray(0.25))},
                          {Color::gray(0.5), std::nullopt, nullptr, plain(Color::rgb(64, 0, 0))},
                          {Color::BLACK, std::nullopt, plain(Color::RED), nullptr},
                          {Color::BLACK, Color::WHITE, plain(Color::RED), nullptr},
                          {Color::BLACK, Color::BLUE, plain(Color::gray(0.5)), nullptr},
                          {Color::BLACK, Color::WHITE, plain(Color::color(1, 1, 1, 0.5)), nullptr}};
    int compared = 0;
    for (std::size_t i = 0; i < std::size(cases); ++i)
    {
        auto box = wall();
        auto material = std::make_shared<PhongMaterial>(cases[i].diffuse);
        material->setSpecularColor(cases[i].specular);
        material->setSpecularMap(cases[i].specularMap);
        material->setSelfIlluminationMap(cases[i].glowMap);
        material->setSpecularPower(4);
        box->setMaterial(material);
        Scene seen(std::make_shared<Group>(box), 400, 300, true);
        seen.setFill(Color::BLACK);
        seen.setCamera(std::make_shared<PerspectiveCamera>());
        compareRow(seen.snapshot(), lines[i], 150, 3, compared);
    }
    EXPECT_EQ(compared, 6 * 7);
}

TEST_F(ShapesDrawn, DepthTestOfNodesLikeJavaFX)
{
    // DepthTestLab (the book's DepthTestCheck): a red square at z 400 added after a green one at z 300. DISABLE
    // neither tests nor writes depth, INHERIT takes the parent's, and ENABLE overrides it.
    const auto lines = labLines("DepthTestLab-fx.txt");
    ASSERT_EQ(lines.size(), 8U);
    int compared = 0;
    for (int k = 0; k < 6; ++k)
    {
        auto red = std::make_shared<shape::Rectangle>(100, 100);
        red->setFill(Color::RED);
        red->setTranslateX(100);
        red->setTranslateY(100);
        red->setTranslateZ(400);
        auto green = std::make_shared<shape::Rectangle>(100, 100);
        green->setFill(Color::GREEN);
        green->setTranslateX(150);
        green->setTranslateY(150);
        green->setTranslateZ(300);
        auto center = std::make_shared<Group>(green, red);
        if (k == 1)
        {
            red->setDepthTest(DepthTest::DISABLE);
            green->setDepthTest(DepthTest::DISABLE);
        }
        if (k == 2)
            red->setDepthTest(DepthTest::DISABLE);
        if (k == 3)
            green->setDepthTest(DepthTest::DISABLE);
        if (k >= 4)
            center->setDepthTest(DepthTest::DISABLE);
        if (k == 5)
            red->setDepthTest(DepthTest::ENABLE);
        Scene seen(std::make_shared<Group>(center), 400, 400, true);
        seen.setFill(Color::WHITE);
        seen.setCamera(std::make_shared<PerspectiveCamera>());
        compareRow(seen.snapshot(), lines[static_cast<std::size_t>(k)], 0, 3, compared);
    }
    EXPECT_EQ(compared, 6 * 5);
}

TEST_F(ShapesDrawn, RotateTransitionTurnsAboutItsAxisLikeJavaFX)
{
    // DepthTestLab: no axis by default; with one, the node takes it as its rotation axis.
    auto turned = std::make_shared<shape::Rectangle>(10, 10);
    show(std::make_shared<Group>(turned));
    cnaui::animation::RotateTransition rt(cnaui::util::Duration::millis(100), turned);
    EXPECT_FALSE(rt.getAxis());
    rt.setAxis(transform::Rotate::X_AXIS);
    rt.setToAngle(45);
    rt.play();
    for (int i = 0; i < 12; ++i)
        frame();
    EXPECT_EQ(turned->getRotationAxis(), transform::Rotate::X_AXIS);
    EXPECT_EQ(turned->getRotate(), 45);
}

TEST_F(ShapesDrawn, ACameraOutsideTheGraphRedrawsItsSceneWhenItMoves)
{
    // The book's CameraTest turns a camera that is in no scene graph; each turn is a new picture.
    auto box = std::make_shared<Box>(100, 100, 100);
    auto camera = std::make_shared<PerspectiveCamera>();
    auto sub = std::make_shared<SubScene>(std::make_shared<Group>(box), 200, 200, true, SceneAntialiasing::DISABLED);
    sub->setCamera(camera);
    auto other = std::make_shared<PerspectiveCamera>();
    show(std::make_shared<Group>(sub));
    scene->setCamera(other);
    frame();
    EXPECT_FALSE(scene->isFrameNeeded());
    camera->setTranslateX(30); // the camera of the sub-scene
    EXPECT_TRUE(scene->isFrameNeeded());
    frame();
    other->setRotate(10); // the camera of the scene
    EXPECT_TRUE(scene->isFrameNeeded());
    frame();
    other->setFieldOfView(40);
    EXPECT_TRUE(scene->isFrameNeeded());
    frame();
    scene->setCamera(nullptr);
    frame();
    other->setRotate(20); // no longer its camera
    EXPECT_FALSE(scene->isFrameNeeded());
}

TEST_F(ShapesDrawn, TwoSidedFacesAreNotSmoothedTogetherLikeJavaFX)
{
    // TwoSidedLab: the back of a face over the same points leaves the light of the front as it is.
    const auto lines = labLines("TwoSidedLab-fx.txt");
    ASSERT_EQ(lines.size(), 3U);
    int compared = 0;
    for (int k = 0; k < 3; ++k)
    {
        auto mesh = std::make_shared<TriangleMesh>();
        mesh->getPoints().addAll(100, 50, 0, 300, 100, 60, 150, 250, 0);
        mesh->getTexCoords().addAll(0, 0);
        mesh->getFaces().addAll(0, 0, 2, 0, 1, 0);
        if (k >= 1)
            mesh->getFaces().addAll(0, 0, 1, 0, 2, 0);
        if (k == 2)
            mesh->getFaceSmoothingGroups().addAll(1, 2);
        Scene seen(std::make_shared<Group>(std::make_shared<MeshView>(mesh), placed(std::make_shared<PointLight>(Color::RED), 200, 150, -300)), 400, 300, true);
        seen.setFill(Color::WHITE);
        seen.setCamera(std::make_shared<PerspectiveCamera>());
        compareRow(seen.snapshot(), lines[static_cast<std::size_t>(k)], 0, 3, compared);
    }
    EXPECT_EQ(compared, 9);
}

TEST_F(ShapesDrawn, TheBooksTetrahedronLikeJavaFX)
{
    // TetraLab: the tetrahedron of Learn JavaFX 17, scaled unevenly (10, 20, 10), two-sided or with front faces only,
    // with and without smoothing groups, lit by a red point light, sampled on a grid. JavaFX lights a shape that is
    // scaled unevenly otherwise than by its true normals (ScaledNormalLab; see differences.md), so only where the
    // shape is is compared here: every sample of JavaFX's that is red is red, every other one is the background.
    const auto lines = labLines("TetraLab-fx.txt");
    ASSERT_EQ(lines.size(), 4U);
    const std::vector<float> points{10, 10, 10, 20, 20, 0, 0, 20, 0, 10, 20, 20};
    const std::vector<float> tex{0.50f, 0.33f, 0.25f, 0.75f, 0.50f, 1.00f, 0.66f, 0.66f, 1.00f, 0.35f, 0.90f, 0.00f, 0.10f, 0.00f, 0.00f, 0.35f};
    const std::vector<int> front{0, 0, 2, 1, 1, 3, 0, 0, 1, 4, 3, 5, 0, 0, 3, 6, 2, 7, 1, 3, 3, 2, 2, 1};
    const std::vector<int> both{0, 0, 2, 1, 1, 3, 0, 0, 1, 3, 2, 1, 0, 0, 1, 4, 3, 5, 0, 0, 3, 5, 1, 4, 0, 0, 3, 6, 2, 7, 0, 0, 2, 7, 3, 6, 1, 3, 3, 2, 2, 1, 1, 3, 2, 1, 3, 2};
    int compared = 0;
    for (int k = 0; k < 4; ++k)
    {
        auto mesh = std::make_shared<TriangleMesh>();
        mesh->getPoints().addAll(std::span<const float>(points));
        mesh->getTexCoords().addAll(std::span<const float>(tex));
        const auto& faces = k % 2 == 0 ? both : front;
        mesh->getFaces().addAll(std::span<const int>(faces));
        if (k >= 2)
            for (std::size_t f = 0; f < faces.size() / 6; ++f)
                mesh->getFaceSmoothingGroups().addAll(1 << f);
        auto view = std::make_shared<MeshView>(mesh);
        view->setTranslateX(250);
        view->setTranslateY(50);
        view->setTranslateZ(400);
        view->setScaleX(10);
        view->setScaleY(20);
        view->setScaleZ(10);
        auto camera = std::make_shared<PerspectiveCamera>(false);
        camera->setTranslateX(100);
        camera->setTranslateZ(100);
        auto root = std::make_shared<Group>(view, placed(std::make_shared<PointLight>(Color::RED), 250, -100, 250));
        root->setRotationAxis(transform::Rotate::Y_AXIS);
        root->setRotate(45);
        Scene seen(root, 200, 150, true);
        seen.setCamera(camera);
        const auto image = seen.snapshot();
        const std::string& line = lines[static_cast<std::size_t>(k)];
        const std::regex sample(R"((\d+),(\d+):([0-9a-f]{6}))");
        for (std::sregex_iterator it(line.begin(), line.end(), sample), end; it != end; ++it)
        {
            const int x = std::stoi((*it)[1]), y = std::stoi((*it)[2]);
            const auto rgb = rgbAt(image, x, y);
            // red there: some red, no green or blue (the faces turned from the light are dark red or black)
            EXPECT_EQ(rgb & 0xffffU, 0U) << line.substr(0, line.find(':')) << " at " << x << "," << y << ": " << std::hex << rgb;
            ++compared;
        }
        // and the background where JavaFX has none of the shape: around the tetrahedron
        for (const auto& [x, y] : {std::pair(60, 20), std::pair(180, 20), std::pair(60, 140), std::pair(195, 140)})
            EXPECT_EQ(rgbAt(image, x, y), 0xffffffU) << x << "," << y;
    }
    EXPECT_GT(compared, 60);
}

TEST(Lights, ALightTakesABoxOfOneInItsParentLikeJavaFX)
{
    // TetraBoundsLab: the book's Tetrahedron and its light, which moves the middle the group turns around.
    auto mesh = std::make_shared<TriangleMesh>();
    mesh->getPoints().addAll(10, 10, 10, 20, 20, 0, 0, 20, 0, 10, 20, 20);
    mesh->getTexCoords().addAll(0, 0);
    mesh->getFaces().addAll(0, 0, 2, 0, 1, 0, 0, 0, 1, 0, 3, 0, 0, 0, 3, 0, 2, 0, 1, 0, 3, 0, 2, 0);
    auto view = std::make_shared<MeshView>(mesh);
    view->setTranslateX(250);
    view->setTranslateY(50);
    view->setTranslateZ(400);
    view->setScaleX(10);
    view->setScaleY(20);
    view->setScaleZ(10);
    auto light = placed(std::make_shared<PointLight>(Color::RED), 250, -100, 250);
    Group root(view, light);
    root.setRotationAxis(transform::Rotate::Y_AXIS);
    root.setRotate(45);
    EXPECT_TRUE(light->getBoundsInLocal().isEmpty());
    EXPECT_EQ(light->getBoundsInParent(), Bounds(249, -101, 249, 1, 1, 1));
    EXPECT_EQ(view->getBoundsInParent(), Bounds(160, -35, 310, 200, 200, 200));
    EXPECT_EQ(root.getLayoutBounds(), Bounds(160, -101, 249, 200, 266, 261));
    const auto m = root.getLocalToParentTransform();
    EXPECT_NEAR(m.getTx(), -192.1947865687971, 1e-9);
    EXPECT_NEAR(m.getTz(), 295.0007396482075, 1e-9);
}

// Equal shapes share one geometry, which a renderer uploads once and can draw as instances (decision 19).
TEST(Shapes3D, EqualShapesShareTheirGeometry)
{
    shape::Box a(10, 20, 30), b(10, 20, 30), c(10, 20, 31);
    EXPECT_EQ(a.meshGeometry(), b.meshGeometry());
    EXPECT_NE(a.meshGeometry(), c.meshGeometry());
    const auto* shared = a.meshGeometry();
    b.setDepth(31);
    EXPECT_EQ(b.meshGeometry(), c.meshGeometry());
    EXPECT_EQ(a.meshGeometry(), shared); // a keeps its own
    EXPECT_EQ(a.meshGeometry()->triangles.size(), 36U);
    shape::Sphere s(5, 12), t(5, 12), u(5, 16);
    EXPECT_EQ(s.meshGeometry(), t.meshGeometry());
    EXPECT_NE(s.meshGeometry(), u.meshGeometry());
    shape::Cylinder p(3, 7), q(3, 7);
    EXPECT_EQ(p.meshGeometry(), q.meshGeometry());
}
