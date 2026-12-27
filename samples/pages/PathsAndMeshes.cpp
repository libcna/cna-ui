// SPDX-License-Identifier: MIT
// The parts of paths and meshes (javafx.scene.shape, javafx.scene.paint, javafx.scene): a Path of PathElements of every kind, read back one
// by one; and a TriangleMesh of its own VertexFormat whose faces are an ObservableFaceArray, shown by a MeshView with a CullFace, a
// Material and a Camera.
#include <format>

#include <CNAUI/scene/AmbientLight.hpp>
#include <CNAUI/scene/Camera.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/PerspectiveCamera.hpp>
#include <CNAUI/scene/PointLight.hpp>
#include <CNAUI/scene/SubScene.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/paint/Material.hpp>
#include <CNAUI/scene/paint/PhongMaterial.hpp>
#include <CNAUI/scene/shape/ArcTo.hpp>
#include <CNAUI/scene/shape/ClosePath.hpp>
#include <CNAUI/scene/shape/CubicCurveTo.hpp>
#include <CNAUI/scene/shape/CullFace.hpp>
#include <CNAUI/scene/shape/HLineTo.hpp>
#include <CNAUI/scene/shape/LineTo.hpp>
#include <CNAUI/scene/shape/Mesh.hpp>
#include <CNAUI/scene/shape/MeshView.hpp>
#include <CNAUI/scene/shape/MoveTo.hpp>
#include <CNAUI/scene/shape/ObservableFaceArray.hpp>
#include <CNAUI/scene/shape/Path.hpp>
#include <CNAUI/scene/shape/PathElement.hpp>
#include <CNAUI/scene/shape/QuadCurveTo.hpp>
#include <CNAUI/scene/shape/TriangleMesh.hpp>
#include <CNAUI/scene/shape/VLineTo.hpp>
#include <CNAUI/scene/shape/VertexFormat.hpp>
#include <CNAUI/scene/transform/Rotate.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using paint::Color;
using samples::button;
using samples::row;

CNAUI_SAMPLE("javafx.scene.shape", "PathElement",
             "A path of every kind of PathElement: MoveTo, LineTo, HLineTo, VLineTo, QuadCurveTo, CubicCurveTo, ArcTo and ClosePath. The "
             "path is read back element by element through PathElement; switching the elements to relative coordinates moves each from where "
             "the one before ended.",
             [](samples::Context& context) -> NodePtr {
                 auto path = std::make_shared<shape::Path>();
                 path->getElements().addAll(std::make_shared<shape::MoveTo>(20, 120), std::make_shared<shape::LineTo>(80, 40), std::make_shared<shape::HLineTo>(150),
                                            std::make_shared<shape::VLineTo>(100), std::make_shared<shape::QuadCurveTo>(190, 20, 230, 100),
                                            std::make_shared<shape::CubicCurveTo>(260, 20, 300, 180, 340, 100), std::make_shared<shape::ArcTo>(40, 40, 0, 420, 100, false, true),
                                            std::make_shared<shape::ClosePath>());
                 path->setStroke(Color::web("#1c7ed6"));
                 path->setStrokeWidth(3);
                 path->setFill(Color::web("#d0ebff"));
                 auto relative = std::make_shared<control::CheckBox>("relative coordinates");
                 relative->selectedProperty().addListener([path](const auto&, bool, bool on) {
                     for (const auto& element : path->getElements())
                         if (dynamic_cast<const shape::MoveTo*>(element.get()) == nullptr) // the first point stays where it is
                             element->setAbsolute(!on);
                 });
                 return std::make_shared<layout::VBox>(10, path, row({relative, button("read the elements", [path, &context] {
                                                                          for (const auto& element : path->getElements())
                                                                          {
                                                                              const shape::PathElement& each = *element;
                                                                              context.log(std::format("{}{}", each.toString(), each.isAbsolute() ? "" : " (relative)"));
                                                                          }
                                                                      })}));
             })

namespace
{
    /// A pyramid of four triangles, its vertices given as point, normal and texture coordinate (VertexFormat POINT_NORMAL_TEXCOORD).
    std::shared_ptr<shape::TriangleMesh> pyramid()
    {
        auto mesh = std::make_shared<shape::TriangleMesh>(shape::VertexFormat::POINT_NORMAL_TEXCOORD);
        mesh->getPoints().addAll(0.0F, -80.0F, 0.0F,      // the top
                                 -70.0F, 40.0F, -70.0F,   // the corners of the floor
                                 70.0F, 40.0F, -70.0F, 70.0F, 40.0F, 70.0F, -70.0F, 40.0F, 70.0F);
        mesh->getNormals().addAll(0.0F, -0.5F, -1.0F, 1.0F, -0.5F, 0.0F, 0.0F, -0.5F, 1.0F, -1.0F, -0.5F, 0.0F);
        mesh->getTexCoords().addAll(0.5F, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F);
        shape::ObservableFaceArray& faces = mesh->getFaces(); // each vertex: point, normal, texture coordinate
        faces.addAll(0, 0, 0, 1, 0, 1, 2, 0, 2,  // front
                     0, 1, 0, 2, 1, 1, 3, 1, 2,  // right
                     0, 2, 0, 3, 2, 1, 4, 2, 2,  // back
                     0, 3, 0, 4, 3, 1, 1, 3, 2); // left
        return mesh;
    }
    /// One function for every camera: PerspectiveCamera and ParallelCamera are Cameras.
    void clip(Camera& camera, double nearClip, double farClip)
    {
        camera.setNearClip(nearClip);
        camera.setFarClip(farClip);
    }
}

CNAUI_SAMPLE("javafx.scene.shape", "TriangleMesh",
             "A mesh of one's own: a TriangleMesh of the VertexFormat POINT_NORMAL_TEXCOORD whose faces are an ObservableFaceArray, shown by a "
             "MeshView. Choose which side is culled (CullFace) and the drawing; the Material is a PhongMaterial seen as a Material, and the "
             "Camera's clipping planes can cut the pyramid.",
             [](samples::Context& context) -> NodePtr {
                 auto mesh = pyramid();
                 auto view = std::make_shared<shape::MeshView>(mesh);
                 std::shared_ptr<paint::Material> material = std::make_shared<paint::PhongMaterial>(Color::web("#f08c00"));
                 view->setMaterial(material);
                 auto turn = std::make_shared<transform::Rotate>(30, transform::Rotate::Y_AXIS);
                 view->getTransforms().addAll(std::make_shared<transform::Rotate>(-20, transform::Rotate::X_AXIS), turn);
                 auto light = std::make_shared<PointLight>(Color::WHITE);
                 light->setTranslateX(-200);
                 light->setTranslateY(-200);
                 light->setTranslateZ(-300);
                 auto world = std::make_shared<Group>(view, light, std::make_shared<AmbientLight>(Color::rgb(60, 60, 60)));
                 auto camera = std::make_shared<PerspectiveCamera>(true);
                 camera->setTranslateZ(-400);
                 clip(*camera, 0.1, 2000);
                 auto sub = std::make_shared<SubScene>(world, 460, 240, true, SceneAntialiasing::BALANCED);
                 sub->setFill(Color::web("#212529"));
                 sub->setCamera(camera);
                 auto cull = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("CullFace.BACK", "CullFace.FRONT", "CullFace.NONE"));
                 cull->setValue("CullFace.BACK");
                 cull->valueProperty().addListener([view](const auto&, const auto&, const std::string& now) {
                     view->setCullFace(now == "CullFace.FRONT" ? shape::CullFace::FRONT : now == "CullFace.NONE" ? shape::CullFace::NONE : shape::CullFace::BACK);
                 });
                 auto lines = std::make_shared<control::CheckBox>("DrawMode.LINE");
                 lines->selectedProperty().addListener([view](const auto&, bool, bool on) { view->setDrawMode(on ? shape::DrawMode::LINE : shape::DrawMode::FILL); });
                 return std::make_shared<layout::VBox>(
                     10, sub, row({cull, lines, button("turn", [turn] { turn->setAngle(turn->getAngle() + 30); }), button("cut by the far clip", [camera] { clip(*camera, 0.1, 400); }),
                                   button("whole again", [camera] { clip(*camera, 0.1, 2000); })}),
                     button("describe the mesh", [mesh, &context] {
                         const shape::Mesh& seen = *mesh; // what a MeshView holds: any Mesh
                         context.log(std::format("{} points, {} faces of {} numbers each ({}), bounds {}", mesh->getPoints().size() / 3, mesh->getFaces().size() / mesh->getFaceElementSize(),
                                                 mesh->getFaceElementSize(), mesh->getVertexFormat().toString(), seen.bounds().toString()));
                     }));
             })
