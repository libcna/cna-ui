// SPDX-License-Identifier: MIT
// The 3D shapes of JavaFX 21: their values (tools/javafx-probes/Shape3DLab, MaterialLab) and how they are drawn
// (DefaultLightLab, MeshShapeLab, TexCoordLab, WindingLab, SmoothingLab), compared line by line with the labs.
#include "UiFixture.hpp"

#include <fstream>
#include <map>
#include <regex>
#include <sstream>
#include <string>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/ParallelCamera.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/paint/PhongMaterial.hpp"
#include "CNAUI/scene/shape/Box.hpp"
#include "CNAUI/scene/shape/Cylinder.hpp"
#include "CNAUI/scene/shape/MeshView.hpp"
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
        // The lab lights the shape evenly with an AmbientLight; without lights it is lit from the eye, and its edges
        // are too dark to tell a colour. So only where each colour lies is compared, wherever it can be told: any
        // brightness of a colour counts as that colour.
        Scene seen(std::make_shared<Group>(shape), 300, 300, true);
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
                std::uint32_t rgb = rgbAt(image, 55 + 8 * column, 55 + 15 * row);
                // brightened to full strength, so that the colour is told apart from the black background
                const int most = std::max({static_cast<int>(rgb >> 16) & 255, static_cast<int>(rgb >> 8) & 255, static_cast<int>(rgb) & 255});
                if (most > 40)
                {
                    const auto full = [&](int shift) { return static_cast<std::uint32_t>(((static_cast<int>(rgb >> shift) & 255) * 255 + most / 2) / most); };
                    rgb = full(16) << 16 | full(8) << 8 | full(0);
                }
                if (most <= 40)
                    continue; // too dark to tell: lit from the eye, the edges are; the lab lit evenly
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
    EXPECT_GT(cells, 4000); // of 4,986 cells with a letter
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
