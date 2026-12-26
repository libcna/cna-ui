// SPDX-License-Identifier: MIT
#include "Types.hpp"

#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/animation/Animation.hpp"
#include "CNAUI/animation/FadeTransition.hpp"
#include "CNAUI/animation/FillTransition.hpp"
#include "CNAUI/animation/ParallelTransition.hpp"
#include "CNAUI/animation/ParentAnimation.hpp"
#include "CNAUI/animation/PathTransition.hpp"
#include "CNAUI/animation/PauseTransition.hpp"
#include "CNAUI/animation/RotateTransition.hpp"
#include "CNAUI/animation/ScaleTransition.hpp"
#include "CNAUI/animation/SequentialTransition.hpp"
#include "CNAUI/animation/StrokeTransition.hpp"
#include "CNAUI/animation/Transition.hpp"
#include "CNAUI/animation/TranslateTransition.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/Parent.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/input/KeyCombination.hpp"
#include "CNAUI/scene/layout/AnchorPane.hpp"
#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/FlowPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/Region.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/TilePane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/LightBase.hpp"
#include "CNAUI/scene/ParallelCamera.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/SubScene.hpp"
#include "CNAUI/scene/paint/ImagePattern.hpp"
#include "CNAUI/scene/paint/PhongMaterial.hpp"
#include "CNAUI/scene/shape/Box.hpp"
#include "CNAUI/scene/shape/Cylinder.hpp"
#include "CNAUI/scene/shape/MeshView.hpp"
#include "CNAUI/scene/shape/Sphere.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/CubicCurve.hpp"
#include "CNAUI/scene/shape/Ellipse.hpp"
#include "CNAUI/scene/shape/Line.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Polygon.hpp"
#include "CNAUI/scene/shape/Polyline.hpp"
#include "CNAUI/scene/shape/QuadCurve.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/shape/SVGPath.hpp"
#include "CNAUI/scene/shape/Shape.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"
#include "CNAUI/scene/transform/Transform.hpp"
#include "CNAUI/stage/PopupWindow.hpp"
#include "CNAUI/stage/Stage.hpp"
#include "CNAUI/stage/Window.hpp"
#include "CNAUI/util/Duration.hpp"

#define P(name) .property(#name, [](auto& o) -> auto& { return o.name##Property(); })
#define L(name, Name) .list(#name, [](auto& o) -> auto& { return o.get##Name(); })

namespace cnaui::fxml
{
    using reflect::Arguments;
    using reflect::TypeRegistry;
    using geometry::Insets;
    using scene::Node;
    using scene::layout::Priority;

    namespace
    {
        void describeValues()
        {
            using namespace scene::paint;
            TypeRegistry::add<std::string>("java.lang.String").readable();
            TypeRegistry::add<bool>("java.lang.Boolean").readable();
            TypeRegistry::add<int>("java.lang.Integer").readable();
            TypeRegistry::add<double>("java.lang.Double").readable();
            struct Url
            {
            };
            TypeRegistry::add<Url>("java.net.URL").constructor({"value"}, [](const Arguments& a) { return a.get<std::string>("value"); });
            struct Lists
            {
            };
            TypeRegistry::add<Lists>("javafx.collections.FXCollections");
            TypeRegistry::add<Insets>("javafx.geometry.Insets").constant("EMPTY", Insets()).constructor({"top", "right", "bottom", "left", "topRightBottomLeft"}, [](const Arguments& a) {
                const auto all = a.get<double>("topRightBottomLeft");
                return Insets(a.get("top", all), a.get("right", all), a.get("bottom", all), a.get("left", all));
            });
            TypeRegistry::add<geometry::Point2D>("javafx.geometry.Point2D").constructor({"x", "y"}, [](const Arguments& a) { return geometry::Point2D(a.get<double>("x"), a.get<double>("y")); });
            TypeRegistry::add<geometry::Point3D>("javafx.geometry.Point3D").constant("ZERO", geometry::Point3D(0, 0, 0)).constructor({"x", "y", "z"}, [](const Arguments& a) {
                return geometry::Point3D(a.get<double>("x"), a.get<double>("y"), a.get<double>("z"));
            });
            TypeRegistry::add<geometry::Rectangle2D>("javafx.geometry.Rectangle2D").constructor({"minX", "minY", "width", "height"}, [](const Arguments& a) {
                return geometry::Rectangle2D(a.get<double>("minX"), a.get<double>("minY"), a.get<double>("width"), a.get<double>("height"));
            });
            TypeRegistry::add<util::Duration>("javafx.util.Duration").readable().constructor({"millis"}, [](const Arguments& a) { return util::Duration(a.get<double>("millis")); });
            auto color = TypeRegistry::add<Color>("javafx.scene.paint.Color"); // kept: the named colors follow
            color.readable().constructor({"red", "green", "blue", "opacity"}, [](const Arguments& a) {
                return Color(a.get<double>("red"), a.get<double>("green"), a.get<double>("blue"), a.get("opacity", 1.0));
            });
            // The named colors, for <Color fx:constant="RED"/>.
            color.constant("TRANSPARENT", Color::TRANSPARENT);
#define CNAUI_COLOR(name, value) color.constant(#name, Color::name);
#include "CNAUI/scene/paint/NamedColors.inc"
#undef CNAUI_COLOR
            TypeRegistry::add<Stop>("javafx.scene.paint.Stop").constructor({"offset", "color"}, [](const Arguments& a) { return Stop(a.get<double>("offset"), a.get("color", Color::BLACK)); });
            TypeRegistry::add<LinearGradient>("javafx.scene.paint.LinearGradient")
                .constructor(
                    {"startX", "startY", "endX", "endY", "proportional", "cycleMethod"},
                    [](const Arguments& a) {
                        return LinearGradient(a.get<double>("startX"), a.get<double>("startY"), a.get("endX", 1.0), a.get("endY", 1.0), a.get("proportional", true), a.get<CycleMethod>("cycleMethod"), a.list<Stop>("stops"));
                    },
                    {"stops"});
            TypeRegistry::add<RadialGradient>("javafx.scene.paint.RadialGradient")
                .constructor(
                    {"focusAngle", "focusDistance", "centerX", "centerY", "radius", "proportional", "cycleMethod"},
                    [](const Arguments& a) {
                        return RadialGradient(a.get<double>("focusAngle"), a.get<double>("focusDistance"), a.get<double>("centerX"), a.get<double>("centerY"), a.get("radius", 1.0), a.get("proportional", true),
                                              a.get<CycleMethod>("cycleMethod"), a.list<Stop>("stops"));
                    },
                    {"stops"});
            TypeRegistry::add<scene::text::Font>("javafx.scene.text.Font").constructor({"name", "size"}, [](const Arguments& a) {
                // The name is that of a font, such as "DejaVu Sans Bold", not only of a family.
                auto name = a.get<std::string>("name", "System");
                auto weight = scene::text::FontWeight::NORMAL;
                auto posture = scene::text::FontPosture::REGULAR;
                const auto ending = [&](std::string_view end) {
                    if (!name.ends_with(end))
                        return false;
                    name.resize(name.size() - end.size());
                    return true;
                };
                (void)ending(" Regular");
                if (ending(" Italic") || ending(" Oblique"))
                    posture = scene::text::FontPosture::ITALIC;
                if (ending(" Bold"))
                    weight = scene::text::FontWeight::BOLD;
                return scene::text::Font::font(name, weight, posture, a.get("size", scene::text::Font::getDefault().getSize()));
            });
            TypeRegistry::add<scene::image::Image>("javafx.scene.image.Image").constructor({"url", "requestedWidth", "requestedHeight", "preserveRatio", "smooth", "backgroundLoading"}, [](const Arguments& a) {
                return std::make_shared<scene::image::Image>(a.get<std::string>("url"), a.get<double>("requestedWidth"), a.get<double>("requestedHeight"), a.get<bool>("preserveRatio"),
                                                             a.get("smooth", true), a.get<bool>("backgroundLoading"));
            });
            TypeRegistry::add<scene::effect::Effect>("javafx.scene.effect.Effect");
            TypeRegistry::add<scene::effect::ShadowBase>("javafx.scene.effect.ShadowBase").base<scene::effect::Effect>() P(radius) P(width) P(height) P(blurType) P(color);
            TypeRegistry::add<scene::effect::Shadow>("javafx.scene.effect.Shadow").base<scene::effect::ShadowBase>() P(input);
            TypeRegistry::add<scene::effect::DropShadow>("javafx.scene.effect.DropShadow").base<scene::effect::ShadowBase>() P(input) P(offsetX) P(offsetY) P(spread);
            TypeRegistry::add<scene::effect::InnerShadow>("javafx.scene.effect.InnerShadow").base<scene::effect::ShadowBase>() P(input) P(offsetX) P(offsetY) P(choke);
            TypeRegistry::add<scene::effect::GaussianBlur>("javafx.scene.effect.GaussianBlur").base<scene::effect::Effect>() P(input) P(radius);
            TypeRegistry::add<scene::effect::BoxBlur>("javafx.scene.effect.BoxBlur").base<scene::effect::Effect>() P(input) P(width) P(height) P(iterations);
            TypeRegistry::add<scene::effect::MotionBlur>("javafx.scene.effect.MotionBlur").base<scene::effect::Effect>() P(input) P(angle) P(radius);
            TypeRegistry::add<scene::effect::Bloom>("javafx.scene.effect.Bloom").base<scene::effect::Effect>() P(input) P(threshold);
            TypeRegistry::add<scene::effect::Glow>("javafx.scene.effect.Glow").base<scene::effect::Effect>() P(input) P(level);
            TypeRegistry::add<scene::effect::ColorAdjust>("javafx.scene.effect.ColorAdjust").base<scene::effect::Effect>() P(input) P(hue) P(saturation) P(brightness) P(contrast);
            TypeRegistry::add<scene::effect::SepiaTone>("javafx.scene.effect.SepiaTone").base<scene::effect::Effect>() P(input) P(level);
            TypeRegistry::add<scene::effect::Reflection>("javafx.scene.effect.Reflection").base<scene::effect::Effect>() P(input) P(topOffset) P(fraction) P(topOpacity) P(bottomOpacity);
            TypeRegistry::add<scene::effect::Blend>("javafx.scene.effect.Blend").base<scene::effect::Effect>() P(bottomInput) P(topInput) P(mode) P(opacity);
            TypeRegistry::add<scene::effect::ColorInput>("javafx.scene.effect.ColorInput").base<scene::effect::Effect>() P(x) P(y) P(width) P(height) P(paint);
            TypeRegistry::add<scene::effect::ImageInput>("javafx.scene.effect.ImageInput").base<scene::effect::Effect>() P(source) P(x) P(y);
            TypeRegistry::add<scene::effect::PerspectiveTransform>("javafx.scene.effect.PerspectiveTransform").base<scene::effect::Effect>() P(input) P(ulx) P(uly) P(urx) P(ury) P(lrx) P(lry) P(llx) P(lly);
            TypeRegistry::add<scene::effect::Lighting>("javafx.scene.effect.Lighting").base<scene::effect::Effect>() P(light) P(bumpInput) P(contentInput) P(diffuseConstant) P(specularConstant) P(specularExponent) P(surfaceScale);
            TypeRegistry::add<scene::effect::Light>("javafx.scene.effect.Light") P(color);
            TypeRegistry::add<scene::effect::Light::Distant>("javafx.scene.effect.Light.Distant").base<scene::effect::Light>() P(azimuth) P(elevation);
            TypeRegistry::add<scene::effect::Light::Point>("javafx.scene.effect.Light.Point").base<scene::effect::Light>() P(x) P(y) P(z);
            TypeRegistry::add<scene::effect::Light::Spot>("javafx.scene.effect.Light.Spot").base<scene::effect::Light::Point>() P(pointsAtX) P(pointsAtY) P(pointsAtZ) P(specularExponent);
            const auto combination = [](const Arguments& a) {
                std::string text;
                for (const auto& [name, key] : {std::pair("shift", "Shift+"), std::pair("control", "Ctrl+"), std::pair("alt", "Alt+"), std::pair("meta", "Meta+"), std::pair("shortcut", "Shortcut+")})
                    if (const auto state = a.get<std::string>(name, "UP"); state == "DOWN")
                        text += key;
                return scene::input::KeyCombination::valueOf(text + a.get<std::string>("code"));
            };
            TypeRegistry::add<scene::input::KeyCombination>("javafx.scene.input.KeyCodeCombination").constructor({"code", "shift", "control", "alt", "meta", "shortcut"}, combination);

            using namespace scene::transform;
            TypeRegistry::add<Transform>("javafx.scene.transform.Transform") P(onTransformChanged);
            TypeRegistry::add<Translate>("javafx.scene.transform.Translate").base<Transform>().constructor({"x", "y", "z"}, [](const Arguments& a) { return std::make_shared<Translate>(a.get<double>("x"), a.get<double>("y")); });
            TypeRegistry::add<Rotate>("javafx.scene.transform.Rotate").base<Transform>()
                .property("axis", [](Rotate& o) -> auto& { return o.axisProperty(); })
                .constant("X_AXIS", Rotate::X_AXIS)
                .constant("Y_AXIS", Rotate::Y_AXIS)
                .constant("Z_AXIS", Rotate::Z_AXIS)
                .constructor({"angle", "pivotX", "pivotY", "pivotZ"}, [](const Arguments& a) {
                    return std::make_shared<Rotate>(a.get<double>("angle"), a.get<double>("pivotX"), a.get<double>("pivotY"), a.get<double>("pivotZ"));
                });
            TypeRegistry::add<Scale>("javafx.scene.transform.Scale").base<Transform>().constructor({"x", "y", "z", "pivotX", "pivotY", "pivotZ"}, [](const Arguments& a) {
                return std::make_shared<Scale>(a.get("x", 1.0), a.get("y", 1.0), a.get<double>("pivotX"), a.get<double>("pivotY"));
            });
            TypeRegistry::add<Shear>("javafx.scene.transform.Shear").base<Transform>().constructor({"x", "y", "pivotX", "pivotY"}, [](const Arguments& a) { return std::make_shared<Shear>(a.get<double>("x"), a.get<double>("y"), a.get<double>("pivotX"), a.get<double>("pivotY")); });
            TypeRegistry::add<Affine>("javafx.scene.transform.Affine").base<Transform>().constructor({"mxx", "mxy", "tx", "myx", "myy", "ty"}, [](const Arguments& a) {
                return std::make_shared<Affine>(a.get("mxx", 1.0), a.get<double>("mxy"), a.get<double>("tx"), a.get<double>("myx"), a.get("myy", 1.0), a.get<double>("ty"));
            });
        }
    }

    void describeJavaFXTypes()
    {
        describeValues();
        describeSceneTypes();
        describeControlTypes();
        describeChartTypes();
    }

    void describeSceneTypes()
    {
        TypeRegistry::add<scene::Node>("javafx.scene.Node") P(accessibleHelp) P(accessibleRole) P(accessibleRoleDescription) P(accessibleText) P(blendMode) P(cache) P(cacheHint)
            P(id) P(style) P(userData) P(visible) P(managed) P(opacity) P(cursor) P(effect) P(clip) P(viewOrder) P(layoutX) P(layoutY) P(translateX)
            P(translateY) P(scaleX) P(scaleY) P(rotate) P(disable) P(mouseTransparent) P(pickOnBounds) P(focusTraversable) P(onMouseClicked)
            P(onMousePressed) P(onMouseReleased) P(onMouseMoved) P(onMouseDragged) P(onMouseEntered) P(onMouseExited) P(onDragDetected)
            P(onDragEntered) P(onDragExited) P(onDragOver) P(onDragDropped) P(onDragDone) P(onMouseDragEntered) P(onMouseDragExited)
            P(onMouseDragOver) P(onMouseDragReleased) P(onScroll) P(onScrollStarted) P(onScrollFinished) P(onTouchPressed) P(onTouchMoved) P(onTouchReleased) P(onTouchStationary)
            P(onZoomStarted) P(onZoom) P(onZoomFinished) P(onRotationStarted) P(onRotate) P(onRotationFinished) P(onSwipeLeft) P(onSwipeRight)
            P(onSwipeUp) P(onSwipeDown) P(nodeOrientation)
            P(onContextMenuRequested) P(onKeyPressed) P(onKeyReleased) P(onKeyTyped)
            P(onInputMethodTextChanged) P(translateZ) P(scaleZ) P(rotationAxis) P(depthTest) L(styleClass, StyleClass) L(transforms, Transforms);
        TypeRegistry::add<scene::Parent>("javafx.scene.Parent").base<scene::Node>()
            L(stylesheets, Stylesheets);
        TypeRegistry::add<scene::Group>("javafx.scene.Group").base<scene::Parent>().defaultProperty("children")
            P(autoSizeChildren)
            L(children, Children);
        TypeRegistry::add<scene::Scene>("javafx.scene.Scene") P(userAgentStylesheet) P(userData).defaultProperty("root")
            P(root) P(fill) P(camera) P(cursor) P(onMouseClicked) P(onMousePressed) P(onMouseReleased) P(onMouseMoved) P(onMouseDragged) P(onMouseEntered)
            P(onMouseExited) P(onDragDetected) P(onDragEntered) P(onDragExited) P(onDragOver) P(onDragDropped) P(onDragDone) P(onMouseDragEntered)
            P(onMouseDragExited) P(onMouseDragOver) P(onMouseDragReleased) P(onScroll) P(onScrollStarted) P(onScrollFinished) P(onTouchPressed) P(onTouchMoved) P(onTouchReleased) P(onTouchStationary)
            P(onZoomStarted) P(onZoom) P(onZoomFinished) P(onRotationStarted) P(onRotate) P(onRotationFinished) P(onSwipeLeft) P(onSwipeRight)
            P(onSwipeUp) P(onSwipeDown) P(nodeOrientation)
            P(onContextMenuRequested) P(onInputMethodTextChanged)
            P(onKeyPressed) P(onKeyReleased) P(onKeyTyped) L(stylesheets, Stylesheets);
        TypeRegistry::add<scene::canvas::Canvas>("javafx.scene.canvas.Canvas").base<scene::Node>()
            P(width) P(height);
        TypeRegistry::add<scene::image::ImageView>("javafx.scene.image.ImageView").base<scene::Node>().defaultProperty("image")
            P(image) P(x) P(y) P(fitWidth) P(fitHeight) P(preserveRatio) P(smooth) P(viewport);
        TypeRegistry::add<scene::layout::Region>("javafx.scene.layout.Region") P(cacheShape) P(opaqueInsets).base<scene::Parent>()
            P(padding) P(background) P(border) P(minWidth) P(minHeight) P(prefWidth) P(prefHeight) P(maxWidth) P(maxHeight) P(snapToPixel) P(shape) P(scaleShape) P(centerShape)
            .constant("USE_PREF_SIZE", scene::layout::Region::USE_PREF_SIZE)
            .constant("USE_COMPUTED_SIZE", scene::layout::Region::USE_COMPUTED_SIZE);
        TypeRegistry::add<scene::layout::Pane>("javafx.scene.layout.Pane").base<scene::layout::Region>().defaultProperty("children")
            L(children, Children);
        TypeRegistry::add<scene::layout::AnchorPane>("javafx.scene.layout.AnchorPane").base<scene::layout::Pane>()
            .attached<Node, std::optional<double>>("topAnchor", [](const auto& node, auto value) { scene::layout::AnchorPane::setTopAnchor(node, value); })
            .attached<Node, std::optional<double>>("rightAnchor", [](const auto& node, auto value) { scene::layout::AnchorPane::setRightAnchor(node, value); })
            .attached<Node, std::optional<double>>("bottomAnchor", [](const auto& node, auto value) { scene::layout::AnchorPane::setBottomAnchor(node, value); })
            .attached<Node, std::optional<double>>("leftAnchor", [](const auto& node, auto value) { scene::layout::AnchorPane::setLeftAnchor(node, value); });
        TypeRegistry::add<scene::layout::BorderPane>("javafx.scene.layout.BorderPane").base<scene::layout::Pane>()
            P(center) P(top) P(right) P(bottom) P(left)
            .attached<Node, std::optional<geometry::Pos>>("alignment", [](const auto& node, auto value) { scene::layout::BorderPane::setAlignment(node, value); })
            .attached<Node, std::optional<Insets>>("margin", [](const auto& node, auto value) { scene::layout::BorderPane::setMargin(node, value); });
        TypeRegistry::add<scene::layout::FlowPane>("javafx.scene.layout.FlowPane").base<scene::layout::Pane>()
            P(orientation) P(hgap) P(vgap) P(prefWrapLength) P(alignment) P(columnHalignment) P(rowValignment)
            .attached<Node, std::optional<Insets>>("margin", [](const auto& node, auto value) { scene::layout::FlowPane::setMargin(node, value); });
        TypeRegistry::add<scene::layout::GridPane>("javafx.scene.layout.GridPane").base<scene::layout::Pane>()
            P(hgap) P(vgap) P(alignment) P(gridLinesVisible) L(columnConstraints, ColumnConstraints) L(rowConstraints, RowConstraints)
            .attached<Node, std::optional<int>>("columnIndex", [](const auto& node, auto value) { scene::layout::GridPane::setColumnIndex(node, value); })
            .attached<Node, std::optional<int>>("rowIndex", [](const auto& node, auto value) { scene::layout::GridPane::setRowIndex(node, value); })
            .attached<Node, std::optional<int>>("columnSpan", [](const auto& node, auto value) { scene::layout::GridPane::setColumnSpan(node, value); })
            .attached<Node, std::optional<int>>("rowSpan", [](const auto& node, auto value) { scene::layout::GridPane::setRowSpan(node, value); })
            .attached<Node, std::optional<Priority>>("hgrow", [](const auto& node, auto value) { scene::layout::GridPane::setHgrow(node, value); })
            .attached<Node, std::optional<Priority>>("vgrow", [](const auto& node, auto value) { scene::layout::GridPane::setVgrow(node, value); })
            .attached<Node, std::optional<geometry::HPos>>("halignment", [](const auto& node, auto value) { scene::layout::GridPane::setHalignment(node, value); })
            .attached<Node, std::optional<geometry::VPos>>("valignment", [](const auto& node, auto value) { scene::layout::GridPane::setValignment(node, value); })
            .attached<Node, std::optional<bool>>("fillWidth", [](const auto& node, auto value) { scene::layout::GridPane::setFillWidth(node, value); })
            .attached<Node, std::optional<bool>>("fillHeight", [](const auto& node, auto value) { scene::layout::GridPane::setFillHeight(node, value); })
            .attached<Node, std::optional<Insets>>("margin", [](const auto& node, auto value) { scene::layout::GridPane::setMargin(node, value); })
            .constant("REMAINING", scene::layout::GridPane::REMAINING);
        TypeRegistry::add<scene::layout::ColumnConstraints>("javafx.scene.layout.ColumnConstraints").base<scene::layout::ConstraintsBase>()
            P(minWidth) P(prefWidth) P(maxWidth) P(percentWidth) P(hgrow) P(halignment) P(fillWidth);
        TypeRegistry::add<scene::layout::RowConstraints>("javafx.scene.layout.RowConstraints").base<scene::layout::ConstraintsBase>()
            P(minHeight) P(prefHeight) P(maxHeight) P(percentHeight) P(vgrow) P(valignment) P(fillHeight);
        TypeRegistry::add<scene::layout::HBox>("javafx.scene.layout.HBox").base<scene::layout::Pane>()
            P(spacing) P(alignment) P(fillHeight)
            .attached<Node, std::optional<Priority>>("hgrow", [](const auto& node, auto value) { scene::layout::HBox::setHgrow(node, value); })
            .attached<Node, std::optional<Insets>>("margin", [](const auto& node, auto value) { scene::layout::HBox::setMargin(node, value); });
        TypeRegistry::add<scene::layout::VBox>("javafx.scene.layout.VBox").base<scene::layout::Pane>()
            P(spacing) P(alignment) P(fillWidth)
            .attached<Node, std::optional<Priority>>("vgrow", [](const auto& node, auto value) { scene::layout::VBox::setVgrow(node, value); })
            .attached<Node, std::optional<Insets>>("margin", [](const auto& node, auto value) { scene::layout::VBox::setMargin(node, value); });
        TypeRegistry::add<scene::layout::StackPane>("javafx.scene.layout.StackPane").base<scene::layout::Pane>()
            P(alignment)
            .attached<Node, std::optional<geometry::Pos>>("alignment", [](const auto& node, auto value) { scene::layout::StackPane::setAlignment(node, value); })
            .attached<Node, std::optional<Insets>>("margin", [](const auto& node, auto value) { scene::layout::StackPane::setMargin(node, value); });
        TypeRegistry::add<scene::layout::TilePane>("javafx.scene.layout.TilePane").base<scene::layout::Pane>()
            P(orientation) P(prefColumns) P(prefRows) P(prefTileWidth) P(prefTileHeight) P(hgap) P(vgap) P(alignment) P(tileAlignment)
            .attached<Node, std::optional<geometry::Pos>>("alignment", [](const auto& node, auto value) { scene::layout::TilePane::setAlignment(node, value); })
            .attached<Node, std::optional<Insets>>("margin", [](const auto& node, auto value) { scene::layout::TilePane::setMargin(node, value); });
        TypeRegistry::add<scene::shape::Shape>("javafx.scene.shape.Shape").base<scene::Node>()
            P(fill) P(stroke) P(strokeWidth) P(strokeType) P(strokeLineCap) P(strokeLineJoin) P(strokeMiterLimit) P(strokeDashOffset) P(smooth)
            L(strokeDashArray, StrokeDashArray);
        TypeRegistry::add<scene::shape::Arc>("javafx.scene.shape.Arc").base<scene::shape::Shape>()
            P(centerX) P(centerY) P(radiusX) P(radiusY) P(startAngle) P(length) P(type);
        TypeRegistry::add<scene::shape::Circle>("javafx.scene.shape.Circle").base<scene::shape::Shape>()
            P(centerX) P(centerY) P(radius);
        TypeRegistry::add<scene::shape::CubicCurve>("javafx.scene.shape.CubicCurve").base<scene::shape::Shape>()
            P(startX) P(startY) P(controlX1) P(controlY1) P(controlX2) P(controlY2) P(endX) P(endY);
        TypeRegistry::add<scene::shape::Ellipse>("javafx.scene.shape.Ellipse").base<scene::shape::Shape>()
            P(centerX) P(centerY) P(radiusX) P(radiusY);
        TypeRegistry::add<scene::shape::Line>("javafx.scene.shape.Line").base<scene::shape::Shape>()
            P(startX) P(startY) P(endX) P(endY);
        TypeRegistry::add<scene::shape::Path>("javafx.scene.shape.Path").base<scene::shape::Shape>()
            P(fillRule) L(elements, Elements);
        TypeRegistry::add<scene::shape::Polygon>("javafx.scene.shape.Polygon").base<scene::shape::Shape>()
            L(points, Points);
        TypeRegistry::add<scene::shape::Polyline>("javafx.scene.shape.Polyline").base<scene::shape::Shape>()
            L(points, Points);
        TypeRegistry::add<scene::shape::QuadCurve>("javafx.scene.shape.QuadCurve").base<scene::shape::Shape>()
            P(startX) P(startY) P(controlX) P(controlY) P(endX) P(endY);
        TypeRegistry::add<scene::shape::Rectangle>("javafx.scene.shape.Rectangle").base<scene::shape::Shape>()
            P(x) P(y) P(width) P(height) P(arcWidth) P(arcHeight);
        TypeRegistry::add<scene::shape::SVGPath>("javafx.scene.shape.SVGPath").base<scene::shape::Shape>()
            P(content) P(fillRule);
        // 3D (the audit of 2026-12-25: the main types were missing here).
        TypeRegistry::add<scene::paint::Material>("javafx.scene.paint.Material");
        TypeRegistry::add<scene::paint::PhongMaterial>("javafx.scene.paint.PhongMaterial").base<scene::paint::Material>()
            P(diffuseColor) P(specularColor) P(specularPower) P(diffuseMap) P(specularMap) P(bumpMap) P(selfIlluminationMap);
        TypeRegistry::add<scene::shape::Shape3D>("javafx.scene.shape.Shape3D").base<scene::Node>()
            P(material) P(drawMode) P(cullFace);
        TypeRegistry::add<scene::shape::Box>("javafx.scene.shape.Box").base<scene::shape::Shape3D>()
            P(width) P(height) P(depth);
        TypeRegistry::add<scene::shape::Sphere>("javafx.scene.shape.Sphere").base<scene::shape::Shape3D>()
            P(radius)
            .constructor({"radius", "divisions"}, [](const Arguments& a) {
                return std::make_shared<scene::shape::Sphere>(a.get("radius", 1.0), a.get("divisions", scene::shape::Sphere::DEFAULT_DIVISIONS));
            });
        TypeRegistry::add<scene::shape::Cylinder>("javafx.scene.shape.Cylinder").base<scene::shape::Shape3D>()
            P(radius) P(height)
            .constructor({"radius", "height", "divisions"}, [](const Arguments& a) {
                return std::make_shared<scene::shape::Cylinder>(a.get("radius", 1.0), a.get("height", 2.0), a.get("divisions", scene::shape::Cylinder::DEFAULT_DIVISIONS));
            });
        TypeRegistry::add<scene::shape::MeshView>("javafx.scene.shape.MeshView").base<scene::shape::Shape3D>()
            P(mesh);
        TypeRegistry::add<scene::LightBase>("javafx.scene.LightBase").base<scene::Node>()
            P(color) P(lightOn) L(scope, Scope) L(exclusionScope, ExclusionScope);
        TypeRegistry::add<scene::AmbientLight>("javafx.scene.AmbientLight").base<scene::LightBase>();
        TypeRegistry::add<scene::PointLight>("javafx.scene.PointLight").base<scene::LightBase>()
            P(maxRange) P(constantAttenuation) P(linearAttenuation) P(quadraticAttenuation);
        TypeRegistry::add<scene::SpotLight>("javafx.scene.SpotLight").base<scene::PointLight>()
            P(direction) P(innerAngle) P(outerAngle) P(falloff);
        TypeRegistry::add<scene::DirectionalLight>("javafx.scene.DirectionalLight").base<scene::LightBase>()
            P(direction);
        TypeRegistry::add<scene::Camera>("javafx.scene.Camera").base<scene::Node>()
            P(nearClip) P(farClip);
        TypeRegistry::add<scene::PerspectiveCamera>("javafx.scene.PerspectiveCamera").base<scene::Camera>()
            P(fieldOfView) P(verticalFieldOfView)
            .constructor({"fixedEyeAtCameraZero"}, [](const Arguments& a) { return std::make_shared<scene::PerspectiveCamera>(a.get("fixedEyeAtCameraZero", false)); });
        TypeRegistry::add<scene::ParallelCamera>("javafx.scene.ParallelCamera").base<scene::Camera>();
        TypeRegistry::add<scene::SubScene>("javafx.scene.SubScene").base<scene::Node>().defaultProperty("root")
            P(root) P(width) P(height) P(fill) P(camera)
            .constructor({"root", "width", "height", "depthBuffer", "antiAliasing"}, [](const Arguments& a) {
                return std::make_shared<scene::SubScene>(a.get<std::shared_ptr<scene::Parent>>("root"), a.get("width", 0.0), a.get("height", 0.0), a.get("depthBuffer", false),
                                                         a.get("antiAliasing", scene::SceneAntialiasing::DISABLED));
            });
        TypeRegistry::add<scene::shape::PathElement>("javafx.scene.shape.PathElement")
            P(absolute);
        TypeRegistry::add<scene::shape::MoveTo>("javafx.scene.shape.MoveTo").base<scene::shape::PathElement>()
            P(x) P(y);
        TypeRegistry::add<scene::shape::LineTo>("javafx.scene.shape.LineTo").base<scene::shape::PathElement>()
            P(x) P(y);
        TypeRegistry::add<scene::shape::HLineTo>("javafx.scene.shape.HLineTo").base<scene::shape::PathElement>()
            P(x);
        TypeRegistry::add<scene::shape::VLineTo>("javafx.scene.shape.VLineTo").base<scene::shape::PathElement>()
            P(y);
        TypeRegistry::add<scene::shape::QuadCurveTo>("javafx.scene.shape.QuadCurveTo").base<scene::shape::PathElement>()
            P(controlX) P(controlY) P(x) P(y);
        TypeRegistry::add<scene::shape::CubicCurveTo>("javafx.scene.shape.CubicCurveTo").base<scene::shape::PathElement>()
            P(controlX1) P(controlY1) P(controlX2) P(controlY2) P(x) P(y);
        TypeRegistry::add<scene::shape::ArcTo>("javafx.scene.shape.ArcTo").base<scene::shape::PathElement>()
            P(radiusX) P(radiusY) P(xAxisRotation) P(x) P(y) P(largeArcFlag) P(sweepFlag);
        TypeRegistry::add<scene::shape::ClosePath>("javafx.scene.shape.ClosePath").base<scene::shape::PathElement>();
        TypeRegistry::add<scene::text::Text>("javafx.scene.text.Text") P(boundsType) P(caretBias) P(caretPosition) P(fontSmoothingType) P(selectionEnd) P(selectionFill) P(selectionStart).base<scene::shape::Shape>().defaultProperty("text")
            P(text) P(font) P(x) P(y) P(textOrigin) P(wrappingWidth) P(textAlignment) P(lineSpacing) P(tabSize) P(underline) P(strikethrough);
        TypeRegistry::add<scene::text::TextFlow>("javafx.scene.text.TextFlow") P(tabSize).base<scene::layout::Pane>()
            P(textAlignment) P(lineSpacing);
        TypeRegistry::add<stage::Window>("javafx.stage.Window") P(userData)
            P(x) P(y) P(width) P(height) P(opacity) P(onShowing) P(onShown) P(onHiding) P(onHidden) P(onCloseRequest);
        TypeRegistry::add<stage::Stage>("javafx.stage.Stage") P(alwaysOnTop) P(fullScreenExitHint) P(maxHeight) P(maxWidth) L(icons, Icons).base<stage::Window>()
            P(scene) P(title) P(resizable) P(fullScreen) P(iconified) P(maximized) P(minWidth) P(minHeight);
        TypeRegistry::add<stage::PopupWindow>("javafx.stage.PopupWindow") P(anchorLocation) P(anchorX) P(anchorY) P(onAutoHide).base<stage::Window>()
            P(autoHide) P(hideOnEscape) P(autoFix) P(consumeAutoHidingEvents);
        TypeRegistry::add<stage::Popup>("javafx.stage.Popup").base<stage::PopupWindow>()
            L(content, Content);
        TypeRegistry::add<animation::Animation>("javafx.animation.Animation")
            P(rate) P(delay) P(cycleCount) P(autoReverse) P(onFinished);
        TypeRegistry::add<animation::Transition>("javafx.animation.Transition").base<animation::Animation>()
            P(interpolator);
        TypeRegistry::add<animation::FadeTransition>("javafx.animation.FadeTransition").base<animation::Transition>()
            P(node) P(duration) P(fromValue) P(toValue) P(byValue);
        TypeRegistry::add<animation::FillTransition>("javafx.animation.FillTransition").base<animation::Transition>()
            P(shape) P(duration) P(fromValue) P(toValue);
        TypeRegistry::add<animation::StrokeTransition>("javafx.animation.StrokeTransition").base<animation::Transition>()
            P(shape) P(duration) P(fromValue) P(toValue);
        TypeRegistry::add<animation::PathTransition>("javafx.animation.PathTransition").base<animation::Transition>()
            P(node) P(duration) P(path) P(orientation);
        TypeRegistry::add<animation::PauseTransition>("javafx.animation.PauseTransition").base<animation::Transition>()
            P(duration);
        TypeRegistry::add<animation::RotateTransition>("javafx.animation.RotateTransition").base<animation::Transition>()
            P(node) P(duration) P(fromAngle) P(toAngle) P(byAngle);
        TypeRegistry::add<animation::ScaleTransition>("javafx.animation.ScaleTransition").base<animation::Transition>()
            P(node) P(duration) P(fromX) P(fromY) P(toX) P(toY) P(byX) P(byY) P(fromZ) P(toZ) P(byZ);
        TypeRegistry::add<animation::TranslateTransition>("javafx.animation.TranslateTransition").base<animation::Transition>()
            P(node) P(duration) P(fromX) P(fromY) P(toX) P(toY) P(byX) P(byY) P(fromZ) P(toZ) P(byZ);
        TypeRegistry::add<animation::ParentAnimation>("javafx.animation.ParentAnimation").base<animation::Transition>()
            P(node) L(children, Children);
        TypeRegistry::add<animation::SequentialTransition>("javafx.animation.SequentialTransition").base<animation::ParentAnimation>();
        TypeRegistry::add<animation::ParallelTransition>("javafx.animation.ParallelTransition").base<animation::ParentAnimation>();
    }
}
