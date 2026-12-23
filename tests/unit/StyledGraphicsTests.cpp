// SPDX-License-Identifier: MIT
// Written by tools/gen_defaults_test.py from tests/data/javafx-styled.txt: what nodes tell once they are in a scene and styled,
// next to JavaFX 21. Do not edit; the differences that are meant are in StyledKnown.cpp.
#include "GettersSupport.hpp"

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/chart/CategoryAxis.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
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
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"

TEST_F(StyledLikeJavaFX, Graphics)
{
    if (auto o = shown<cnaui::scene::Group>())
    {
        CNAUI_GETTER("Group focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Group opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Group pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
    }
    if (auto o = shown<cnaui::scene::canvas::Canvas>())
    {
        CNAUI_GETTER("Canvas focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Canvas opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Canvas pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
    }
    if (auto o = shown<cnaui::scene::chart::CategoryAxis>())
    {
        CNAUI_GETTER("CategoryAxis animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("CategoryAxis cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("CategoryAxis centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("CategoryAxis focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("CategoryAxis opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("CategoryAxis opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("CategoryAxis padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("CategoryAxis pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("CategoryAxis scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("CategoryAxis side", getSide, isSide, "null");
        CNAUI_GETTER("CategoryAxis snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("CategoryAxis tickLabelFill", getTickLabelFill, isTickLabelFill, "0x585858ff");
        CNAUI_GETTER("CategoryAxis tickLabelGap", getTickLabelGap, isTickLabelGap, "3.0");
        CNAUI_GETTER("CategoryAxis tickLabelRotation", getTickLabelRotation, isTickLabelRotation, "0.0");
        CNAUI_GETTER("CategoryAxis tickLabelsVisible", getTickLabelsVisible, isTickLabelsVisible, "true");
        CNAUI_GETTER("CategoryAxis tickLength", getTickLength, isTickLength, "8.0");
        CNAUI_GETTER("CategoryAxis tickMarkVisible", getTickMarkVisible, isTickMarkVisible, "true");
    }
    if (auto o = shown<cnaui::scene::chart::NumberAxis>())
    {
        CNAUI_GETTER("NumberAxis animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("NumberAxis cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("NumberAxis centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("NumberAxis focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("NumberAxis minorTickCount", getMinorTickCount, isMinorTickCount, "5");
        CNAUI_GETTER("NumberAxis opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("NumberAxis opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("NumberAxis padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("NumberAxis pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("NumberAxis scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("NumberAxis side", getSide, isSide, "null");
        CNAUI_GETTER("NumberAxis snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("NumberAxis tickLabelFill", getTickLabelFill, isTickLabelFill, "0x585858ff");
        CNAUI_GETTER("NumberAxis tickLabelGap", getTickLabelGap, isTickLabelGap, "3.0");
        CNAUI_GETTER("NumberAxis tickLabelRotation", getTickLabelRotation, isTickLabelRotation, "0.0");
        CNAUI_GETTER("NumberAxis tickLabelsVisible", getTickLabelsVisible, isTickLabelsVisible, "true");
        CNAUI_GETTER("NumberAxis tickLength", getTickLength, isTickLength, "8.0");
        CNAUI_GETTER("NumberAxis tickMarkVisible", getTickMarkVisible, isTickMarkVisible, "true");
    }
    if (auto o = shown<cnaui::scene::chart::PieChart>())
    {
        CNAUI_GETTER("PieChart animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("PieChart cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("PieChart centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("PieChart clockwise", getClockwise, isClockwise, "true");
        CNAUI_GETTER("PieChart focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("PieChart labelLineLength", getLabelLineLength, isLabelLineLength, "20.0");
        CNAUI_GETTER("PieChart labelsVisible", getLabelsVisible, isLabelsVisible, "true");
        CNAUI_GETTER("PieChart legendSide", getLegendSide, isLegendSide, "BOTTOM");
        CNAUI_GETTER("PieChart legendVisible", getLegendVisible, isLegendVisible, "true");
        CNAUI_GETTER("PieChart opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("PieChart opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("PieChart padding", getPadding, isPadding, "Insets [top=5.0, right=5.0, bottom=5.0, left=5.0]");
        CNAUI_GETTER("PieChart pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("PieChart scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("PieChart snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("PieChart startAngle", getStartAngle, isStartAngle, "0.0");
        CNAUI_GETTER("PieChart titleSide", getTitleSide, isTitleSide, "TOP");
    }
    if (auto o = shown<cnaui::scene::image::ImageView>())
    {
        CNAUI_GETTER("ImageView focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ImageView opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ImageView pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("ImageView smooth", getSmooth, isSmooth, "true");
    }
    if (auto o = shown<cnaui::scene::layout::AnchorPane>())
    {
        CNAUI_GETTER("AnchorPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("AnchorPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("AnchorPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("AnchorPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("AnchorPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("AnchorPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("AnchorPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("AnchorPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("AnchorPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::layout::BorderPane>())
    {
        CNAUI_GETTER("BorderPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("BorderPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("BorderPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("BorderPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("BorderPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("BorderPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("BorderPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("BorderPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("BorderPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::layout::FlowPane>())
    {
        CNAUI_GETTER("FlowPane alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("FlowPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("FlowPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("FlowPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("FlowPane hgap", getHgap, isHgap, "0.0");
        CNAUI_GETTER("FlowPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("FlowPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("FlowPane orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("FlowPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("FlowPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("FlowPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("FlowPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("FlowPane vgap", getVgap, isVgap, "0.0");
    }
    if (auto o = shown<cnaui::scene::layout::GridPane>())
    {
        CNAUI_GETTER("GridPane alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("GridPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("GridPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("GridPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("GridPane hgap", getHgap, isHgap, "0.0");
        CNAUI_GETTER("GridPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("GridPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("GridPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("GridPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("GridPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("GridPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("GridPane vgap", getVgap, isVgap, "0.0");
    }
    if (auto o = shown<cnaui::scene::layout::HBox>())
    {
        CNAUI_GETTER("HBox alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("HBox cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("HBox centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("HBox fillHeight", getFillHeight, isFillHeight, "true");
        CNAUI_GETTER("HBox focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("HBox opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("HBox opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("HBox padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("HBox pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("HBox scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("HBox snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("HBox spacing", getSpacing, isSpacing, "0.0");
    }
    if (auto o = shown<cnaui::scene::layout::Pane>())
    {
        CNAUI_GETTER("Pane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Pane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Pane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Pane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Pane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Pane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Pane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Pane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Pane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::layout::Region>())
    {
        CNAUI_GETTER("Region cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Region centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Region focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Region opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Region opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Region padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Region pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Region scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Region snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::layout::StackPane>())
    {
        CNAUI_GETTER("StackPane alignment", getAlignment, isAlignment, "CENTER");
        CNAUI_GETTER("StackPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("StackPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("StackPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("StackPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("StackPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("StackPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("StackPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("StackPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("StackPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::layout::TilePane>())
    {
        CNAUI_GETTER("TilePane alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("TilePane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TilePane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TilePane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TilePane hgap", getHgap, isHgap, "0.0");
        CNAUI_GETTER("TilePane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TilePane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TilePane orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("TilePane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TilePane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TilePane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TilePane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TilePane vgap", getVgap, isVgap, "0.0");
    }
    if (auto o = shown<cnaui::scene::layout::VBox>())
    {
        CNAUI_GETTER("VBox alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("VBox cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("VBox centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("VBox fillWidth", getFillWidth, isFillWidth, "true");
        CNAUI_GETTER("VBox focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("VBox opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("VBox opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("VBox padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("VBox pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("VBox scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("VBox snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("VBox spacing", getSpacing, isSpacing, "0.0");
    }
    if (auto o = shown<cnaui::scene::shape::Arc>())
    {
        CNAUI_GETTER("Arc fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Arc focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Arc opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Arc pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Arc smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Arc startAngle", getStartAngle, isStartAngle, "0.0");
        CNAUI_GETTER("Arc stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Arc strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Arc strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Arc strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Arc strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Arc strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Arc strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::Circle>())
    {
        CNAUI_GETTER("Circle fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Circle focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Circle opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Circle pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Circle smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Circle stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Circle strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Circle strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Circle strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Circle strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Circle strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Circle strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::CubicCurve>())
    {
        CNAUI_GETTER("CubicCurve fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("CubicCurve focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("CubicCurve opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("CubicCurve pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("CubicCurve smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("CubicCurve stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("CubicCurve strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("CubicCurve strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("CubicCurve strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("CubicCurve strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("CubicCurve strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("CubicCurve strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::Ellipse>())
    {
        CNAUI_GETTER("Ellipse fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Ellipse focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Ellipse opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Ellipse pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Ellipse smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Ellipse stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Ellipse strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Ellipse strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Ellipse strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Ellipse strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Ellipse strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Ellipse strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::Line>())
    {
        CNAUI_GETTER("Line fill", getFill, isFill, "null");
        CNAUI_GETTER("Line focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Line opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Line pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Line smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Line stroke", getStroke, isStroke, "0x000000ff");
        CNAUI_GETTER("Line strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Line strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Line strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Line strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Line strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Line strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::Path>())
    {
        CNAUI_GETTER("Path fill", getFill, isFill, "null");
        CNAUI_GETTER("Path focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Path opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Path pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Path smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Path stroke", getStroke, isStroke, "0x000000ff");
        CNAUI_GETTER("Path strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Path strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Path strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Path strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Path strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Path strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::Polygon>())
    {
        CNAUI_GETTER("Polygon fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Polygon focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Polygon opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Polygon pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Polygon smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Polygon stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Polygon strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Polygon strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Polygon strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Polygon strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Polygon strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Polygon strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::Polyline>())
    {
        CNAUI_GETTER("Polyline fill", getFill, isFill, "null");
        CNAUI_GETTER("Polyline focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Polyline opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Polyline pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Polyline smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Polyline stroke", getStroke, isStroke, "0x000000ff");
        CNAUI_GETTER("Polyline strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Polyline strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Polyline strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Polyline strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Polyline strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Polyline strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::QuadCurve>())
    {
        CNAUI_GETTER("QuadCurve fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("QuadCurve focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("QuadCurve opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("QuadCurve pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("QuadCurve smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("QuadCurve stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("QuadCurve strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("QuadCurve strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("QuadCurve strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("QuadCurve strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("QuadCurve strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("QuadCurve strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::Rectangle>())
    {
        CNAUI_GETTER("Rectangle fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Rectangle focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Rectangle opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Rectangle pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Rectangle smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Rectangle stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Rectangle strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Rectangle strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Rectangle strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Rectangle strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Rectangle strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Rectangle strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::shape::SVGPath>())
    {
        CNAUI_GETTER("SVGPath fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("SVGPath focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("SVGPath opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("SVGPath pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("SVGPath smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("SVGPath stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("SVGPath strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("SVGPath strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("SVGPath strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("SVGPath strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("SVGPath strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("SVGPath strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
    }
    if (auto o = shown<cnaui::scene::text::Text>())
    {
        CNAUI_GETTER("Text fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Text focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Text lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("Text opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Text pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Text smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Text stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Text strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Text strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Text strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Text strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Text strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Text strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Text textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("Text underline", getUnderline, isUnderline, "false");
    }
    if (auto o = shown<cnaui::scene::text::TextFlow>())
    {
        CNAUI_GETTER("TextFlow cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TextFlow centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TextFlow focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TextFlow lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TextFlow opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TextFlow opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TextFlow padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TextFlow pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TextFlow scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TextFlow snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TextFlow textAlignment", getTextAlignment, isTextAlignment, "LEFT");
    }
    finish();
}
