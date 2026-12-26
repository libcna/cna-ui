// SPDX-License-Identifier: MIT
// An Affine changed step by step (javafx.scene.transform): appended and prepended transforms, its matrix as arrays of each MatrixType,
// its inverse, the NonInvertibleTransformException of a flat one, and the TransformChangedEvent it sends.
#include <format>

#include <CNAUI/scene/input/InputEvents.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/text/Text.hpp>
#include <CNAUI/scene/transform/Transform.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::transform;
using paint::Color;
using samples::button;
using samples::row;

namespace
{
    std::string numbers(const std::vector<double>& values)
    {
        std::string text;
        for (const double value : values)
            text += std::format("{}{:g}", text.empty() ? "" : ", ", std::abs(value) < 1e-12 ? 0.0 : value);
        return "[" + text + "]";
    }
}

CNAUI_SAMPLE("javafx.scene.transform", "Affine",
             "An Affine changed in steps: append turns, scales, shears and moves after what it does, prepend before it. Each change sends a "
             "TransformChangedEvent. toArray gives its matrix as 2x3, 3x3, 3x4 or 4x4; click the card to see a point taken back by "
             "inverseTransform. A scale of zero flattens the card, and its inverse is refused with a NonInvertibleTransformException.",
             [](samples::Context& context) -> NodePtr {
                 auto card = std::make_shared<shape::Rectangle>(120, 70, Color::web("#74c0fc"));
                 card->setStroke(Color::web("#1864ab"));
                 auto label = std::make_shared<text::Text>("card");
                 label->relocate(42, 26);
                 auto group = std::make_shared<layout::Pane>(card, label);
                 auto affine = std::make_shared<Affine>();
                 affine->appendTranslation(200, 80);
                 group->getTransforms().add(affine);
                 auto pane = std::make_shared<layout::Pane>(group);
                 pane->setPrefHeight(240);
                 pane->setStyle("-fx-background-color: white; -fx-border-color: #ced4da;");
                 pane->setClip(std::make_shared<shape::Rectangle>(0, 0, 2000, 240));
                 affine->setOnTransformChanged([affine, &context](TransformChangedEvent&) { context.log("changed: 2x3 " + numbers(affine->toArray(MatrixType::MT_2D_2x3))); });
                 card->setOnMouseClicked([affine, &context](input::MouseEvent& e) {
                     try
                     {
                         const auto back = affine->inverseTransform(affine->transform(e.getX(), e.getY()));
                         context.log(std::format("clicked at {:.1f}, {:.1f} of the card; in the pane {}; back by inverseTransform {:.1f}, {:.1f}", e.getX(), e.getY(),
                                                 affine->transform(e.getX(), e.getY()).toString(), back.getX(), back.getY()));
                     }
                     catch (const NonInvertibleTransformException& problem)
                     {
                         context.log(std::string("NonInvertibleTransformException: ") + problem.what());
                     }
                 });
                 auto steps = samples::flow({button("appendRotation(15, 60, 35)", [affine] { affine->appendRotation(15, 60, 35); }),
                                             button("appendScale(1.2, 1.2)", [affine] { affine->appendScale(1.2, 1.2); }),
                                             button("appendShear(0.3, 0)", [affine] { affine->appendShear(0.3, 0); }),
                                             button("prependTranslation(20, 0)", [affine] { affine->prependTranslation(20, 0); }),
                                             button("prependScale(0, 1) flat", [affine] { affine->prependScale(0, 1); }),
                                             button("invert", [affine, &context] {
                                                 try
                                                 {
                                                     affine->invert();
                                                 }
                                                 catch (const NonInvertibleTransformException& problem)
                                                 {
                                                     context.log(std::string("NonInvertibleTransformException: ") + problem.what());
                                                 }
                                             }),
                                             button("setToIdentity, then move", [affine] {
                                                 affine->setToIdentity();
                                                 affine->appendTranslation(200, 80);
                                             })});
                 auto arrays = button("toArray of each MatrixType", [affine, &context] {
                     for (const auto& [name, type] : {std::pair{"MT_2D_2x3", MatrixType::MT_2D_2x3}, std::pair{"MT_2D_3x3", MatrixType::MT_2D_3x3}, std::pair{"MT_3D_3x4", MatrixType::MT_3D_3x4},
                                                      std::pair{"MT_3D_4x4", MatrixType::MT_3D_4x4}})
                         context.log(std::format("{}: {}", name, numbers(affine->toArray(type))));
                     context.log(std::format("determinant {:g}, identity {}, row 0 {}", affine->determinant(), affine->isIdentity(), numbers(affine->row(MatrixType::MT_2D_3x3, 0))));
                 });
                 return std::make_shared<layout::VBox>(10, pane, steps, arrays);
             })
