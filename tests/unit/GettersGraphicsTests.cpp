// SPDX-License-Identifier: MIT
// Written by tools/gen_defaults_test.py from tests/data/javafx-defaults.txt: what the getters of new objects tell,
// next to JavaFX 21. Do not edit; the differences that are meant are in GettersSupport.hpp.
#include "GettersSupport.hpp"

#include "CNAUI/animation/FadeTransition.hpp"
#include "CNAUI/animation/FillTransition.hpp"
#include "CNAUI/animation/ParallelTransition.hpp"
#include "CNAUI/animation/PathTransition.hpp"
#include "CNAUI/animation/PauseTransition.hpp"
#include "CNAUI/animation/RotateTransition.hpp"
#include "CNAUI/animation/ScaleTransition.hpp"
#include "CNAUI/animation/SequentialTransition.hpp"
#include "CNAUI/animation/StrokeTransition.hpp"
#include "CNAUI/animation/Timeline.hpp"
#include "CNAUI/animation/TranslateTransition.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/ImageCursor.hpp"
#include "CNAUI/scene/SnapshotParameters.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/chart/CategoryAxis.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/effect/Blend.hpp"
#include "CNAUI/scene/effect/Bloom.hpp"
#include "CNAUI/scene/effect/BoxBlur.hpp"
#include "CNAUI/scene/effect/ColorAdjust.hpp"
#include "CNAUI/scene/effect/ColorInput.hpp"
#include "CNAUI/scene/effect/DisplacementMap.hpp"
#include "CNAUI/scene/effect/DropShadow.hpp"
#include "CNAUI/scene/effect/FloatMap.hpp"
#include "CNAUI/scene/effect/GaussianBlur.hpp"
#include "CNAUI/scene/effect/Glow.hpp"
#include "CNAUI/scene/effect/ImageInput.hpp"
#include "CNAUI/scene/effect/InnerShadow.hpp"
#include "CNAUI/scene/effect/Lighting.hpp"
#include "CNAUI/scene/effect/MotionBlur.hpp"
#include "CNAUI/scene/effect/PerspectiveTransform.hpp"
#include "CNAUI/scene/effect/Reflection.hpp"
#include "CNAUI/scene/effect/SepiaTone.hpp"
#include "CNAUI/scene/effect/Shadow.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/input/ClipboardContent.hpp"
#include "CNAUI/scene/layout/AnchorPane.hpp"
#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/ColumnConstraints.hpp"
#include "CNAUI/scene/layout/FlowPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/Region.hpp"
#include "CNAUI/scene/layout/RowConstraints.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/TilePane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/ArcTo.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/ClosePath.hpp"
#include "CNAUI/scene/shape/CubicCurve.hpp"
#include "CNAUI/scene/shape/CubicCurveTo.hpp"
#include "CNAUI/scene/shape/Ellipse.hpp"
#include "CNAUI/scene/shape/HLineTo.hpp"
#include "CNAUI/scene/shape/Line.hpp"
#include "CNAUI/scene/shape/LineTo.hpp"
#include "CNAUI/scene/shape/MoveTo.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Polygon.hpp"
#include "CNAUI/scene/shape/Polyline.hpp"
#include "CNAUI/scene/shape/QuadCurve.hpp"
#include "CNAUI/scene/shape/QuadCurveTo.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/shape/SVGPath.hpp"
#include "CNAUI/scene/shape/VLineTo.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"
#include "CNAUI/scene/transform/Affine.hpp"
#include "CNAUI/scene/transform/Rotate.hpp"
#include "CNAUI/scene/transform/Scale.hpp"
#include "CNAUI/scene/transform/Shear.hpp"
#include "CNAUI/scene/transform/TransformChangedEvent.hpp"
#include "CNAUI/scene/transform/Translate.hpp"
#include "CNAUI/stage/DirectoryChooser.hpp"
#include "CNAUI/stage/FileChooser.hpp"
#include "CNAUI/stage/Popup.hpp"
#include "CNAUI/stage/Stage.hpp"

TEST_F(GettersLikeJavaFX, Graphics)
{
    if (auto o = make<cnaui::animation::FadeTransition>())
    {
        CNAUI_GETTER("FadeTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("FadeTransition byValue", getByValue, isByValue, "0.0");
        CNAUI_GETTER("FadeTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("FadeTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("FadeTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("FadeTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("FadeTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("FadeTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("FadeTransition fromValue", getFromValue, isFromValue, "NaN");
        CNAUI_GETTER("FadeTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("FadeTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("FadeTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("FadeTransition toValue", getToValue, isToValue, "NaN");
        CNAUI_GETTER("FadeTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::animation::FillTransition>())
    {
        CNAUI_GETTER("FillTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("FillTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("FillTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("FillTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("FillTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("FillTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("FillTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("FillTransition fromValue", getFromValue, isFromValue, "null");
        CNAUI_GETTER("FillTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("FillTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("FillTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("FillTransition toValue", getToValue, isToValue, "null");
        CNAUI_GETTER("FillTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::animation::ParallelTransition>())
    {
        CNAUI_GETTER("ParallelTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("ParallelTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("ParallelTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("ParallelTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("ParallelTransition cycleDuration", getCycleDuration, isCycleDuration, "0.0 ms");
        CNAUI_GETTER("ParallelTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("ParallelTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("ParallelTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("ParallelTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("ParallelTransition totalDuration", getTotalDuration, isTotalDuration, "0.0 ms");
    }
    if (auto o = make<cnaui::animation::PathTransition>())
    {
        CNAUI_GETTER("PathTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("PathTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("PathTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("PathTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("PathTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("PathTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("PathTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("PathTransition orientation", getOrientation, isOrientation, "NONE");
        CNAUI_GETTER("PathTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("PathTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("PathTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("PathTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::animation::PauseTransition>())
    {
        CNAUI_GETTER("PauseTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("PauseTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("PauseTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("PauseTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("PauseTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("PauseTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("PauseTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("PauseTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("PauseTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("PauseTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("PauseTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::animation::RotateTransition>())
    {
        CNAUI_GETTER("RotateTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("RotateTransition axis", getAxis, isAxis, "null");
        CNAUI_GETTER("RotateTransition byAngle", getByAngle, isByAngle, "0.0");
        CNAUI_GETTER("RotateTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("RotateTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("RotateTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("RotateTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("RotateTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("RotateTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("RotateTransition fromAngle", getFromAngle, isFromAngle, "NaN");
        CNAUI_GETTER("RotateTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("RotateTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("RotateTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("RotateTransition toAngle", getToAngle, isToAngle, "NaN");
        CNAUI_GETTER("RotateTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::animation::ScaleTransition>())
    {
        CNAUI_GETTER("ScaleTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("ScaleTransition byX", getByX, isByX, "0.0");
        CNAUI_GETTER("ScaleTransition byY", getByY, isByY, "0.0");
        CNAUI_GETTER("ScaleTransition byZ", getByZ, isByZ, "0.0");
        CNAUI_GETTER("ScaleTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("ScaleTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("ScaleTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("ScaleTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("ScaleTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("ScaleTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("ScaleTransition fromX", getFromX, isFromX, "NaN");
        CNAUI_GETTER("ScaleTransition fromY", getFromY, isFromY, "NaN");
        CNAUI_GETTER("ScaleTransition fromZ", getFromZ, isFromZ, "NaN");
        CNAUI_GETTER("ScaleTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("ScaleTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("ScaleTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("ScaleTransition toX", getToX, isToX, "NaN");
        CNAUI_GETTER("ScaleTransition toY", getToY, isToY, "NaN");
        CNAUI_GETTER("ScaleTransition toZ", getToZ, isToZ, "NaN");
        CNAUI_GETTER("ScaleTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::animation::SequentialTransition>())
    {
        CNAUI_GETTER("SequentialTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("SequentialTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("SequentialTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("SequentialTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("SequentialTransition cycleDuration", getCycleDuration, isCycleDuration, "0.0 ms");
        CNAUI_GETTER("SequentialTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("SequentialTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("SequentialTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("SequentialTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("SequentialTransition totalDuration", getTotalDuration, isTotalDuration, "0.0 ms");
    }
    if (auto o = make<cnaui::animation::StrokeTransition>())
    {
        CNAUI_GETTER("StrokeTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("StrokeTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("StrokeTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("StrokeTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("StrokeTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("StrokeTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("StrokeTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("StrokeTransition fromValue", getFromValue, isFromValue, "null");
        CNAUI_GETTER("StrokeTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("StrokeTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("StrokeTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("StrokeTransition toValue", getToValue, isToValue, "null");
        CNAUI_GETTER("StrokeTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::animation::Timeline>())
    {
        CNAUI_GETTER("Timeline autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("Timeline currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("Timeline currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("Timeline cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("Timeline cycleDuration", getCycleDuration, isCycleDuration, "0.0 ms");
        CNAUI_GETTER("Timeline delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("Timeline rate", getRate, isRate, "1.0");
        CNAUI_GETTER("Timeline status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("Timeline targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("Timeline totalDuration", getTotalDuration, isTotalDuration, "0.0 ms");
    }
    if (auto o = make<cnaui::animation::TranslateTransition>())
    {
        CNAUI_GETTER("TranslateTransition autoReverse", getAutoReverse, isAutoReverse, "false");
        CNAUI_GETTER("TranslateTransition byX", getByX, isByX, "0.0");
        CNAUI_GETTER("TranslateTransition byY", getByY, isByY, "0.0");
        CNAUI_GETTER("TranslateTransition byZ", getByZ, isByZ, "0.0");
        CNAUI_GETTER("TranslateTransition currentRate", getCurrentRate, isCurrentRate, "0.0");
        CNAUI_GETTER("TranslateTransition currentTime", getCurrentTime, isCurrentTime, "0.0 ms");
        CNAUI_GETTER("TranslateTransition cycleCount", getCycleCount, isCycleCount, "1");
        CNAUI_GETTER("TranslateTransition cycleDuration", getCycleDuration, isCycleDuration, "400.0 ms");
        CNAUI_GETTER("TranslateTransition delay", getDelay, isDelay, "0.0 ms");
        CNAUI_GETTER("TranslateTransition duration", getDuration, isDuration, "400.0 ms");
        CNAUI_GETTER("TranslateTransition fromX", getFromX, isFromX, "NaN");
        CNAUI_GETTER("TranslateTransition fromY", getFromY, isFromY, "NaN");
        CNAUI_GETTER("TranslateTransition fromZ", getFromZ, isFromZ, "NaN");
        CNAUI_GETTER("TranslateTransition rate", getRate, isRate, "1.0");
        CNAUI_GETTER("TranslateTransition status", getStatus, isStatus, "STOPPED");
        CNAUI_GETTER("TranslateTransition targetFramerate", getTargetFramerate, isTargetFramerate, "60.0");
        CNAUI_GETTER("TranslateTransition toX", getToX, isToX, "NaN");
        CNAUI_GETTER("TranslateTransition toY", getToY, isToY, "NaN");
        CNAUI_GETTER("TranslateTransition toZ", getToZ, isToZ, "NaN");
        CNAUI_GETTER("TranslateTransition totalDuration", getTotalDuration, isTotalDuration, "400.0 ms");
    }
    if (auto o = make<cnaui::scene::Group>())
    {
        CNAUI_GETTER("Group accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("Group autoSizeChildren", getAutoSizeChildren, isAutoSizeChildren, "true");
        CNAUI_GETTER("Group baselineOffset", getBaselineOffset, isBaselineOffset, "-1.0");
        CNAUI_GETTER("Group pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Group resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Group typeSelector", getTypeSelector, isTypeSelector, "\"Group\"");
    }
    if (auto o = make<cnaui::scene::ImageCursor>())
    {
        CNAUI_GETTER("ImageCursor hotspotX", getHotspotX, isHotspotX, "0.0");
        CNAUI_GETTER("ImageCursor hotspotY", getHotspotY, isHotspotY, "0.0");
    }
    if (auto o = make<cnaui::scene::SnapshotParameters>())
    {
        CNAUI_GETTER("SnapshotParameters depthBuffer", getDepthBuffer, isDepthBuffer, "false");
        CNAUI_GETTER("SnapshotParameters fill", getFill, isFill, "null");
    }
    if (auto o = make<cnaui::scene::canvas::Canvas>())
    {
        CNAUI_GETTER("Canvas nodeOrientation", getNodeOrientation, isNodeOrientation, "LEFT_TO_RIGHT");
        CNAUI_GETTER("Canvas pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Canvas resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Canvas typeSelector", getTypeSelector, isTypeSelector, "\"Canvas\"");
    }
    if (auto o = make<cnaui::scene::chart::CategoryAxis>())
    {
        CNAUI_GETTER("CategoryAxis accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("CategoryAxis animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("CategoryAxis autoRanging", getAutoRanging, isAutoRanging, "true");
        CNAUI_GETTER("CategoryAxis categorySpacing", getCategorySpacing, isCategorySpacing, "1.0");
        CNAUI_GETTER("CategoryAxis endMargin", getEndMargin, isEndMargin, "5.0");
        CNAUI_GETTER("CategoryAxis gapStartAndEnd", getGapStartAndEnd, isGapStartAndEnd, "true");
        CNAUI_GETTER("CategoryAxis label", getLabel, isLabel, "null");
        CNAUI_GETTER("CategoryAxis side", getSide, isSide, "null");
        CNAUI_GETTER("CategoryAxis startMargin", getStartMargin, isStartMargin, "5.0");
        CNAUI_GETTER("CategoryAxis tickLabelFill", getTickLabelFill, isTickLabelFill, "0x000000ff");
        CNAUI_GETTER("CategoryAxis tickLabelGap", getTickLabelGap, isTickLabelGap, "3.0");
        CNAUI_GETTER("CategoryAxis tickLabelRotation", getTickLabelRotation, isTickLabelRotation, "0.0");
        CNAUI_GETTER("CategoryAxis tickLabelsVisible", getTickLabelsVisible, isTickLabelsVisible, "true");
        CNAUI_GETTER("CategoryAxis tickLength", getTickLength, isTickLength, "8.0");
        CNAUI_GETTER("CategoryAxis tickMarkVisible", getTickMarkVisible, isTickMarkVisible, "true");
        CNAUI_GETTER("CategoryAxis typeSelector", getTypeSelector, isTypeSelector, "\"CategoryAxis\"");
        CNAUI_GETTER("CategoryAxis zeroPosition", getZeroPosition, isZeroPosition, "NaN");
    }
    if (auto o = make<cnaui::scene::chart::NumberAxis>())
    {
        CNAUI_GETTER("NumberAxis accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("NumberAxis animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("NumberAxis autoRanging", getAutoRanging, isAutoRanging, "true");
        CNAUI_GETTER("NumberAxis forceZeroInRange", getForceZeroInRange, isForceZeroInRange, "true");
        CNAUI_GETTER("NumberAxis label", getLabel, isLabel, "null");
        CNAUI_GETTER("NumberAxis lowerBound", getLowerBound, isLowerBound, "0.0");
        CNAUI_GETTER("NumberAxis minorTickCount", getMinorTickCount, isMinorTickCount, "5");
        CNAUI_GETTER("NumberAxis minorTickLength", getMinorTickLength, isMinorTickLength, "5.0");
        CNAUI_GETTER("NumberAxis minorTickVisible", getMinorTickVisible, isMinorTickVisible, "true");
        CNAUI_GETTER("NumberAxis scale", getScale, isScale, "0.0");
        CNAUI_GETTER("NumberAxis side", getSide, isSide, "null");
        CNAUI_GETTER("NumberAxis tickLabelFill", getTickLabelFill, isTickLabelFill, "0x000000ff");
        CNAUI_GETTER("NumberAxis tickLabelGap", getTickLabelGap, isTickLabelGap, "3.0");
        CNAUI_GETTER("NumberAxis tickLabelRotation", getTickLabelRotation, isTickLabelRotation, "0.0");
        CNAUI_GETTER("NumberAxis tickLabelsVisible", getTickLabelsVisible, isTickLabelsVisible, "true");
        CNAUI_GETTER("NumberAxis tickLength", getTickLength, isTickLength, "8.0");
        CNAUI_GETTER("NumberAxis tickMarkVisible", getTickMarkVisible, isTickMarkVisible, "true");
        CNAUI_GETTER("NumberAxis tickUnit", getTickUnit, isTickUnit, "5.0");
        CNAUI_GETTER("NumberAxis typeSelector", getTypeSelector, isTypeSelector, "\"NumberAxis\"");
        CNAUI_GETTER("NumberAxis upperBound", getUpperBound, isUpperBound, "100.0");
        CNAUI_GETTER("NumberAxis zeroPosition", getZeroPosition, isZeroPosition, "0.0");
    }
    if (auto o = make<cnaui::scene::chart::PieChart>())
    {
        CNAUI_GETTER("PieChart accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("PieChart animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("PieChart clockwise", getClockwise, isClockwise, "true");
        CNAUI_GETTER("PieChart labelLineLength", getLabelLineLength, isLabelLineLength, "20.0");
        CNAUI_GETTER("PieChart labelsVisible", getLabelsVisible, isLabelsVisible, "true");
        CNAUI_GETTER("PieChart legendSide", getLegendSide, isLegendSide, "BOTTOM");
        CNAUI_GETTER("PieChart legendVisible", getLegendVisible, isLegendVisible, "true");
        CNAUI_GETTER("PieChart startAngle", getStartAngle, isStartAngle, "0.0");
        CNAUI_GETTER("PieChart title", getTitle, isTitle, "null");
        CNAUI_GETTER("PieChart titleSide", getTitleSide, isTitleSide, "TOP");
        CNAUI_GETTER("PieChart typeSelector", getTypeSelector, isTypeSelector, "\"PieChart\"");
    }
    if (auto o = make<cnaui::scene::effect::Blend>())
    {
        CNAUI_GETTER("Blend mode", getMode, isMode, "SRC_OVER");
    }
    if (auto o = make<cnaui::scene::effect::Bloom>())
    {
        CNAUI_GETTER("Bloom threshold", getThreshold, isThreshold, "0.3");
    }
    if (auto o = make<cnaui::scene::effect::BoxBlur>())
    {
        CNAUI_GETTER("BoxBlur height", getHeight, isHeight, "5.0");
        CNAUI_GETTER("BoxBlur iterations", getIterations, isIterations, "1");
        CNAUI_GETTER("BoxBlur width", getWidth, isWidth, "5.0");
    }
    if (auto o = make<cnaui::scene::effect::ColorAdjust>())
    {
        CNAUI_GETTER("ColorAdjust brightness", getBrightness, isBrightness, "0.0");
        CNAUI_GETTER("ColorAdjust contrast", getContrast, isContrast, "0.0");
        CNAUI_GETTER("ColorAdjust hue", getHue, isHue, "0.0");
        CNAUI_GETTER("ColorAdjust saturation", getSaturation, isSaturation, "0.0");
    }
    if (auto o = make<cnaui::scene::effect::ColorInput>())
    {
        CNAUI_GETTER("ColorInput paint", getPaint, isPaint, "0xff0000ff");
    }
    if (auto o = make<cnaui::scene::effect::DisplacementMap>())
    {
        CNAUI_GETTER("DisplacementMap offsetX", getOffsetX, isOffsetX, "0.0");
        CNAUI_GETTER("DisplacementMap offsetY", getOffsetY, isOffsetY, "0.0");
        CNAUI_GETTER("DisplacementMap wrap", getWrap, isWrap, "false");
    }
    if (auto o = make<cnaui::scene::effect::DropShadow>())
    {
        CNAUI_GETTER("DropShadow blurType", getBlurType, isBlurType, "THREE_PASS_BOX");
        CNAUI_GETTER("DropShadow color", getColor, isColor, "0x000000ff");
        CNAUI_GETTER("DropShadow height", getHeight, isHeight, "21.0");
        CNAUI_GETTER("DropShadow offsetX", getOffsetX, isOffsetX, "0.0");
        CNAUI_GETTER("DropShadow offsetY", getOffsetY, isOffsetY, "0.0");
        CNAUI_GETTER("DropShadow radius", getRadius, isRadius, "10.0");
        CNAUI_GETTER("DropShadow spread", getSpread, isSpread, "0.0");
        CNAUI_GETTER("DropShadow width", getWidth, isWidth, "21.0");
    }
    if (auto o = make<cnaui::scene::effect::FloatMap>())
    {
        CNAUI_GETTER("FloatMap height", getHeight, isHeight, "1");
        CNAUI_GETTER("FloatMap width", getWidth, isWidth, "1");
    }
    if (auto o = make<cnaui::scene::effect::GaussianBlur>())
    {
        CNAUI_GETTER("GaussianBlur radius", getRadius, isRadius, "10.0");
    }
    if (auto o = make<cnaui::scene::effect::Glow>())
    {
        CNAUI_GETTER("Glow level", getLevel, isLevel, "0.3");
    }
    if (auto o = make<cnaui::scene::effect::ImageInput>())
    {
    }
    if (auto o = make<cnaui::scene::effect::InnerShadow>())
    {
        CNAUI_GETTER("InnerShadow blurType", getBlurType, isBlurType, "THREE_PASS_BOX");
        CNAUI_GETTER("InnerShadow choke", getChoke, isChoke, "0.0");
        CNAUI_GETTER("InnerShadow color", getColor, isColor, "0x000000ff");
        CNAUI_GETTER("InnerShadow height", getHeight, isHeight, "21.0");
        CNAUI_GETTER("InnerShadow offsetX", getOffsetX, isOffsetX, "0.0");
        CNAUI_GETTER("InnerShadow offsetY", getOffsetY, isOffsetY, "0.0");
        CNAUI_GETTER("InnerShadow radius", getRadius, isRadius, "10.0");
        CNAUI_GETTER("InnerShadow width", getWidth, isWidth, "21.0");
    }
    if (auto o = make<cnaui::scene::effect::Lighting>())
    {
        CNAUI_GETTER("Lighting diffuseConstant", getDiffuseConstant, isDiffuseConstant, "1.0");
        CNAUI_GETTER("Lighting specularConstant", getSpecularConstant, isSpecularConstant, "0.3");
        CNAUI_GETTER("Lighting specularExponent", getSpecularExponent, isSpecularExponent, "20.0");
        CNAUI_GETTER("Lighting surfaceScale", getSurfaceScale, isSurfaceScale, "1.5");
    }
    if (auto o = make<cnaui::scene::effect::MotionBlur>())
    {
        CNAUI_GETTER("MotionBlur angle", getAngle, isAngle, "0.0");
        CNAUI_GETTER("MotionBlur radius", getRadius, isRadius, "10.0");
    }
    if (auto o = make<cnaui::scene::effect::PerspectiveTransform>())
    {
        CNAUI_GETTER("PerspectiveTransform llx", getLlx, isLlx, "0.0");
        CNAUI_GETTER("PerspectiveTransform lly", getLly, isLly, "0.0");
        CNAUI_GETTER("PerspectiveTransform lrx", getLrx, isLrx, "0.0");
        CNAUI_GETTER("PerspectiveTransform lry", getLry, isLry, "0.0");
        CNAUI_GETTER("PerspectiveTransform ulx", getUlx, isUlx, "0.0");
        CNAUI_GETTER("PerspectiveTransform uly", getUly, isUly, "0.0");
        CNAUI_GETTER("PerspectiveTransform urx", getUrx, isUrx, "0.0");
        CNAUI_GETTER("PerspectiveTransform ury", getUry, isUry, "0.0");
    }
    if (auto o = make<cnaui::scene::effect::Reflection>())
    {
        CNAUI_GETTER("Reflection bottomOpacity", getBottomOpacity, isBottomOpacity, "0.0");
        CNAUI_GETTER("Reflection fraction", getFraction, isFraction, "0.75");
        CNAUI_GETTER("Reflection topOffset", getTopOffset, isTopOffset, "0.0");
        CNAUI_GETTER("Reflection topOpacity", getTopOpacity, isTopOpacity, "0.5");
    }
    if (auto o = make<cnaui::scene::effect::SepiaTone>())
    {
        CNAUI_GETTER("SepiaTone level", getLevel, isLevel, "1.0");
    }
    if (auto o = make<cnaui::scene::effect::Shadow>())
    {
        CNAUI_GETTER("Shadow blurType", getBlurType, isBlurType, "THREE_PASS_BOX");
        CNAUI_GETTER("Shadow color", getColor, isColor, "0x000000ff");
        CNAUI_GETTER("Shadow height", getHeight, isHeight, "21.0");
        CNAUI_GETTER("Shadow radius", getRadius, isRadius, "10.0");
        CNAUI_GETTER("Shadow width", getWidth, isWidth, "21.0");
    }
    if (auto o = make<cnaui::scene::image::ImageView>())
    {
        CNAUI_GETTER("ImageView accessibleRole", getAccessibleRole, isAccessibleRole, "IMAGE_VIEW");
        CNAUI_GETTER("ImageView fitHeight", getFitHeight, isFitHeight, "0.0");
        CNAUI_GETTER("ImageView fitWidth", getFitWidth, isFitWidth, "0.0");
        CNAUI_GETTER("ImageView nodeOrientation", getNodeOrientation, isNodeOrientation, "LEFT_TO_RIGHT");
        CNAUI_GETTER("ImageView pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("ImageView preserveRatio", getPreserveRatio, isPreserveRatio, "false");
        CNAUI_GETTER("ImageView resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("ImageView smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("ImageView typeSelector", getTypeSelector, isTypeSelector, "\"ImageView\"");
    }
    if (auto o = make<cnaui::scene::input::ClipboardContent>())
    {
        CNAUI_GETTER("ClipboardContent html", getHtml, isHtml, "null");
        CNAUI_GETTER("ClipboardContent rtf", getRtf, isRtf, "null");
        CNAUI_GETTER("ClipboardContent string", getString, isString, "null");
        CNAUI_GETTER("ClipboardContent url", getUrl, isUrl, "null");
    }
    if (auto o = make<cnaui::scene::layout::AnchorPane>())
    {
        CNAUI_GETTER("AnchorPane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("AnchorPane baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("AnchorPane typeSelector", getTypeSelector, isTypeSelector, "\"AnchorPane\"");
    }
    if (auto o = make<cnaui::scene::layout::BorderPane>())
    {
        CNAUI_GETTER("BorderPane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("BorderPane baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("BorderPane typeSelector", getTypeSelector, isTypeSelector, "\"BorderPane\"");
    }
    if (auto o = make<cnaui::scene::layout::ColumnConstraints>())
    {
        CNAUI_GETTER("ColumnConstraints fillWidth", getFillWidth, isFillWidth, "true");
        CNAUI_GETTER("ColumnConstraints halignment", getHalignment, isHalignment, "null");
        CNAUI_GETTER("ColumnConstraints hgrow", getHgrow, isHgrow, "null");
        CNAUI_GETTER("ColumnConstraints percentWidth", getPercentWidth, isPercentWidth, "-1.0");
    }
    if (auto o = make<cnaui::scene::layout::FlowPane>())
    {
        CNAUI_GETTER("FlowPane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("FlowPane alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("FlowPane baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("FlowPane columnHalignment", getColumnHalignment, isColumnHalignment, "LEFT");
        CNAUI_GETTER("FlowPane contentBias", getContentBias, isContentBias, "HORIZONTAL");
        CNAUI_GETTER("FlowPane hgap", getHgap, isHgap, "0.0");
        CNAUI_GETTER("FlowPane orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("FlowPane prefWrapLength", getPrefWrapLength, isPrefWrapLength, "400.0");
        CNAUI_GETTER("FlowPane rowValignment", getRowValignment, isRowValignment, "CENTER");
        CNAUI_GETTER("FlowPane typeSelector", getTypeSelector, isTypeSelector, "\"FlowPane\"");
        CNAUI_GETTER("FlowPane vgap", getVgap, isVgap, "0.0");
    }
    if (auto o = make<cnaui::scene::layout::GridPane>())
    {
        CNAUI_GETTER("GridPane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("GridPane alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("GridPane baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("GridPane columnCount", getColumnCount, isColumnCount, "0");
        CNAUI_GETTER("GridPane gridLinesVisible", getGridLinesVisible, isGridLinesVisible, "false");
        CNAUI_GETTER("GridPane hgap", getHgap, isHgap, "0.0");
        CNAUI_GETTER("GridPane rowCount", getRowCount, isRowCount, "0");
        CNAUI_GETTER("GridPane typeSelector", getTypeSelector, isTypeSelector, "\"GridPane\"");
        CNAUI_GETTER("GridPane vgap", getVgap, isVgap, "0.0");
    }
    if (auto o = make<cnaui::scene::layout::HBox>())
    {
        CNAUI_GETTER("HBox accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("HBox alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("HBox baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("HBox fillHeight", getFillHeight, isFillHeight, "true");
        CNAUI_GETTER("HBox spacing", getSpacing, isSpacing, "0.0");
        CNAUI_GETTER("HBox typeSelector", getTypeSelector, isTypeSelector, "\"HBox\"");
    }
    if (auto o = make<cnaui::scene::layout::Pane>())
    {
        CNAUI_GETTER("Pane accessibleHelp", getAccessibleHelp, isAccessibleHelp, "null");
        CNAUI_GETTER("Pane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("Pane accessibleRoleDescription", getAccessibleRoleDescription, isAccessibleRoleDescription, "null");
        CNAUI_GETTER("Pane accessibleText", getAccessibleText, isAccessibleText, "null");
        CNAUI_GETTER("Pane baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("Pane blendMode", getBlendMode, isBlendMode, "null");
        CNAUI_GETTER("Pane cache", getCache, isCache, "false");
        CNAUI_GETTER("Pane cacheHint", getCacheHint, isCacheHint, "DEFAULT");
        CNAUI_GETTER("Pane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Pane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Pane contentBias", getContentBias, isContentBias, "null");
        CNAUI_GETTER("Pane depthTest", getDepthTest, isDepthTest, "INHERIT");
        CNAUI_GETTER("Pane disable", getDisable, isDisable, "false");
        CNAUI_GETTER("Pane disabled", getDisabled, isDisabled, "false");
        CNAUI_GETTER("Pane effectiveNodeOrientation", getEffectiveNodeOrientation, isEffectiveNodeOrientation, "LEFT_TO_RIGHT");
        CNAUI_GETTER("Pane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Pane focusVisible", getFocusVisible, isFocusVisible, "false");
        CNAUI_GETTER("Pane focusWithin", getFocusWithin, isFocusWithin, "false");
        CNAUI_GETTER("Pane focused", getFocused, isFocused, "false");
        CNAUI_GETTER("Pane height", getHeight, isHeight, "0.0");
        CNAUI_GETTER("Pane hover", getHover, isHover, "false");
        CNAUI_GETTER("Pane id", getId, isId, "null");
        CNAUI_GETTER("Pane insets", getInsets, isInsets, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Pane layoutX", getLayoutX, isLayoutX, "0.0");
        CNAUI_GETTER("Pane layoutY", getLayoutY, isLayoutY, "0.0");
        CNAUI_GETTER("Pane managed", getManaged, isManaged, "true");
        CNAUI_GETTER("Pane maxHeight", getMaxHeight, isMaxHeight, "-1.0");
        CNAUI_GETTER("Pane maxWidth", getMaxWidth, isMaxWidth, "-1.0");
        CNAUI_GETTER("Pane minHeight", getMinHeight, isMinHeight, "-1.0");
        CNAUI_GETTER("Pane minWidth", getMinWidth, isMinWidth, "-1.0");
        CNAUI_GETTER("Pane mouseTransparent", getMouseTransparent, isMouseTransparent, "false");
        CNAUI_GETTER("Pane needsLayout", getNeedsLayout, isNeedsLayout, "true");
        CNAUI_GETTER("Pane nodeOrientation", getNodeOrientation, isNodeOrientation, "INHERIT");
        CNAUI_GETTER("Pane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Pane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Pane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Pane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Pane prefHeight", getPrefHeight, isPrefHeight, "-1.0");
        CNAUI_GETTER("Pane prefWidth", getPrefWidth, isPrefWidth, "-1.0");
        CNAUI_GETTER("Pane pressed", getPressed, isPressed, "false");
        CNAUI_GETTER("Pane resizable", getResizable, isResizable, "true");
        CNAUI_GETTER("Pane rotate", getRotate, isRotate, "0.0");
        CNAUI_GETTER("Pane rotationAxis", getRotationAxis, isRotationAxis, "Point3D [x = 0.0, y = 0.0, z = 1.0]");
        CNAUI_GETTER("Pane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Pane scaleX", getScaleX, isScaleX, "1.0");
        CNAUI_GETTER("Pane scaleY", getScaleY, isScaleY, "1.0");
        CNAUI_GETTER("Pane scaleZ", getScaleZ, isScaleZ, "1.0");
        CNAUI_GETTER("Pane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("Pane style", getStyle, isStyle, "\"\"");
        CNAUI_GETTER("Pane translateX", getTranslateX, isTranslateX, "0.0");
        CNAUI_GETTER("Pane translateY", getTranslateY, isTranslateY, "0.0");
        CNAUI_GETTER("Pane translateZ", getTranslateZ, isTranslateZ, "0.0");
        CNAUI_GETTER("Pane typeSelector", getTypeSelector, isTypeSelector, "\"Pane\"");
        CNAUI_GETTER("Pane userAgentStylesheet", getUserAgentStylesheet, isUserAgentStylesheet, "null");
        CNAUI_GETTER("Pane viewOrder", getViewOrder, isViewOrder, "0.0");
        CNAUI_GETTER("Pane visible", getVisible, isVisible, "true");
        CNAUI_GETTER("Pane width", getWidth, isWidth, "0.0");
    }
    if (auto o = make<cnaui::scene::layout::Region>())
    {
        CNAUI_GETTER("Region accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("Region baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("Region typeSelector", getTypeSelector, isTypeSelector, "\"Region\"");
    }
    if (auto o = make<cnaui::scene::layout::RowConstraints>())
    {
        CNAUI_GETTER("RowConstraints fillHeight", getFillHeight, isFillHeight, "true");
        CNAUI_GETTER("RowConstraints percentHeight", getPercentHeight, isPercentHeight, "-1.0");
        CNAUI_GETTER("RowConstraints valignment", getValignment, isValignment, "null");
        CNAUI_GETTER("RowConstraints vgrow", getVgrow, isVgrow, "null");
    }
    if (auto o = make<cnaui::scene::layout::StackPane>())
    {
        CNAUI_GETTER("StackPane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("StackPane alignment", getAlignment, isAlignment, "CENTER");
        CNAUI_GETTER("StackPane baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("StackPane typeSelector", getTypeSelector, isTypeSelector, "\"StackPane\"");
    }
    if (auto o = make<cnaui::scene::layout::TilePane>())
    {
        CNAUI_GETTER("TilePane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("TilePane alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("TilePane baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("TilePane contentBias", getContentBias, isContentBias, "HORIZONTAL");
        CNAUI_GETTER("TilePane hgap", getHgap, isHgap, "0.0");
        CNAUI_GETTER("TilePane orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("TilePane prefColumns", getPrefColumns, isPrefColumns, "5");
        CNAUI_GETTER("TilePane prefRows", getPrefRows, isPrefRows, "5");
        CNAUI_GETTER("TilePane prefTileHeight", getPrefTileHeight, isPrefTileHeight, "-1.0");
        CNAUI_GETTER("TilePane prefTileWidth", getPrefTileWidth, isPrefTileWidth, "-1.0");
        CNAUI_GETTER("TilePane tileAlignment", getTileAlignment, isTileAlignment, "CENTER");
        CNAUI_GETTER("TilePane tileHeight", getTileHeight, isTileHeight, "-0.0");
        CNAUI_GETTER("TilePane tileWidth", getTileWidth, isTileWidth, "-0.0");
        CNAUI_GETTER("TilePane typeSelector", getTypeSelector, isTypeSelector, "\"TilePane\"");
        CNAUI_GETTER("TilePane vgap", getVgap, isVgap, "0.0");
    }
    if (auto o = make<cnaui::scene::layout::VBox>())
    {
        CNAUI_GETTER("VBox accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("VBox alignment", getAlignment, isAlignment, "TOP_LEFT");
        CNAUI_GETTER("VBox baselineOffset", getBaselineOffset, isBaselineOffset, "-Infinity");
        CNAUI_GETTER("VBox fillWidth", getFillWidth, isFillWidth, "true");
        CNAUI_GETTER("VBox spacing", getSpacing, isSpacing, "0.0");
        CNAUI_GETTER("VBox typeSelector", getTypeSelector, isTypeSelector, "\"VBox\"");
    }
    if (auto o = make<cnaui::scene::shape::Arc>())
    {
        CNAUI_GETTER("Arc centerX", getCenterX, isCenterX, "0.0");
        CNAUI_GETTER("Arc centerY", getCenterY, isCenterY, "0.0");
        CNAUI_GETTER("Arc fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Arc length", getLength, isLength, "0.0");
        CNAUI_GETTER("Arc pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Arc radiusX", getRadiusX, isRadiusX, "0.0");
        CNAUI_GETTER("Arc radiusY", getRadiusY, isRadiusY, "0.0");
        CNAUI_GETTER("Arc resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Arc smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Arc startAngle", getStartAngle, isStartAngle, "0.0");
        CNAUI_GETTER("Arc stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Arc strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Arc strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Arc strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Arc strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Arc strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Arc strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Arc type", getType, isType, "OPEN");
        CNAUI_GETTER("Arc typeSelector", getTypeSelector, isTypeSelector, "\"Arc\"");
    }
    if (auto o = make<cnaui::scene::shape::ArcTo>())
    {
        CNAUI_GETTER("ArcTo absolute", getAbsolute, isAbsolute, "true");
        CNAUI_GETTER("ArcTo largeArcFlag", getLargeArcFlag, isLargeArcFlag, "false");
        CNAUI_GETTER("ArcTo radiusX", getRadiusX, isRadiusX, "0.0");
        CNAUI_GETTER("ArcTo radiusY", getRadiusY, isRadiusY, "0.0");
        CNAUI_GETTER("ArcTo sweepFlag", getSweepFlag, isSweepFlag, "false");
        CNAUI_GETTER("ArcTo xAxisRotation", getXAxisRotation, isXAxisRotation, "0.0");
    }
    if (auto o = make<cnaui::scene::shape::Circle>())
    {
        CNAUI_GETTER("Circle centerX", getCenterX, isCenterX, "0.0");
        CNAUI_GETTER("Circle centerY", getCenterY, isCenterY, "0.0");
        CNAUI_GETTER("Circle fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Circle pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Circle radius", getRadius, isRadius, "0.0");
        CNAUI_GETTER("Circle resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Circle smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Circle stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Circle strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Circle strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Circle strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Circle strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Circle strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Circle strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Circle typeSelector", getTypeSelector, isTypeSelector, "\"Circle\"");
    }
    if (auto o = make<cnaui::scene::shape::ClosePath>())
    {
        CNAUI_GETTER("ClosePath absolute", getAbsolute, isAbsolute, "true");
    }
    if (auto o = make<cnaui::scene::shape::CubicCurve>())
    {
        CNAUI_GETTER("CubicCurve controlX1", getControlX1, isControlX1, "0.0");
        CNAUI_GETTER("CubicCurve controlX2", getControlX2, isControlX2, "0.0");
        CNAUI_GETTER("CubicCurve controlY1", getControlY1, isControlY1, "0.0");
        CNAUI_GETTER("CubicCurve controlY2", getControlY2, isControlY2, "0.0");
        CNAUI_GETTER("CubicCurve endX", getEndX, isEndX, "0.0");
        CNAUI_GETTER("CubicCurve endY", getEndY, isEndY, "0.0");
        CNAUI_GETTER("CubicCurve fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("CubicCurve pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("CubicCurve resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("CubicCurve smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("CubicCurve startX", getStartX, isStartX, "0.0");
        CNAUI_GETTER("CubicCurve startY", getStartY, isStartY, "0.0");
        CNAUI_GETTER("CubicCurve stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("CubicCurve strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("CubicCurve strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("CubicCurve strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("CubicCurve strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("CubicCurve strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("CubicCurve strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("CubicCurve typeSelector", getTypeSelector, isTypeSelector, "\"CubicCurve\"");
    }
    if (auto o = make<cnaui::scene::shape::CubicCurveTo>())
    {
        CNAUI_GETTER("CubicCurveTo absolute", getAbsolute, isAbsolute, "true");
        CNAUI_GETTER("CubicCurveTo controlX1", getControlX1, isControlX1, "0.0");
        CNAUI_GETTER("CubicCurveTo controlX2", getControlX2, isControlX2, "0.0");
        CNAUI_GETTER("CubicCurveTo controlY1", getControlY1, isControlY1, "0.0");
        CNAUI_GETTER("CubicCurveTo controlY2", getControlY2, isControlY2, "0.0");
    }
    if (auto o = make<cnaui::scene::shape::Ellipse>())
    {
        CNAUI_GETTER("Ellipse centerX", getCenterX, isCenterX, "0.0");
        CNAUI_GETTER("Ellipse centerY", getCenterY, isCenterY, "0.0");
        CNAUI_GETTER("Ellipse fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Ellipse pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Ellipse radiusX", getRadiusX, isRadiusX, "0.0");
        CNAUI_GETTER("Ellipse radiusY", getRadiusY, isRadiusY, "0.0");
        CNAUI_GETTER("Ellipse resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Ellipse smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Ellipse stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Ellipse strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Ellipse strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Ellipse strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Ellipse strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Ellipse strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Ellipse strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Ellipse typeSelector", getTypeSelector, isTypeSelector, "\"Ellipse\"");
    }
    if (auto o = make<cnaui::scene::shape::HLineTo>())
    {
        CNAUI_GETTER("HLineTo absolute", getAbsolute, isAbsolute, "true");
    }
    if (auto o = make<cnaui::scene::shape::Line>())
    {
        CNAUI_GETTER("Line baselineOffset", getBaselineOffset, isBaselineOffset, "1.4142135381698608");
        CNAUI_GETTER("Line endX", getEndX, isEndX, "0.0");
        CNAUI_GETTER("Line endY", getEndY, isEndY, "0.0");
        CNAUI_GETTER("Line fill", getFill, isFill, "null");
        CNAUI_GETTER("Line pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Line resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Line smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Line startX", getStartX, isStartX, "0.0");
        CNAUI_GETTER("Line startY", getStartY, isStartY, "0.0");
        CNAUI_GETTER("Line stroke", getStroke, isStroke, "0x000000ff");
        CNAUI_GETTER("Line strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Line strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Line strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Line strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Line strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Line strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Line typeSelector", getTypeSelector, isTypeSelector, "\"Line\"");
    }
    if (auto o = make<cnaui::scene::shape::LineTo>())
    {
        CNAUI_GETTER("LineTo absolute", getAbsolute, isAbsolute, "true");
    }
    if (auto o = make<cnaui::scene::shape::MoveTo>())
    {
        CNAUI_GETTER("MoveTo absolute", getAbsolute, isAbsolute, "true");
    }
    if (auto o = make<cnaui::scene::shape::Path>())
    {
        CNAUI_GETTER("Path baselineOffset", getBaselineOffset, isBaselineOffset, "-1.0");
        CNAUI_GETTER("Path fill", getFill, isFill, "null");
        CNAUI_GETTER("Path fillRule", getFillRule, isFillRule, "NON_ZERO");
        CNAUI_GETTER("Path pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Path resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Path smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Path stroke", getStroke, isStroke, "0x000000ff");
        CNAUI_GETTER("Path strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Path strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Path strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Path strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Path strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Path strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Path typeSelector", getTypeSelector, isTypeSelector, "\"Path\"");
    }
    if (auto o = make<cnaui::scene::shape::Polygon>())
    {
        CNAUI_GETTER("Polygon baselineOffset", getBaselineOffset, isBaselineOffset, "-1.0");
        CNAUI_GETTER("Polygon fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Polygon pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Polygon resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Polygon smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Polygon stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Polygon strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Polygon strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Polygon strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Polygon strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Polygon strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Polygon strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Polygon typeSelector", getTypeSelector, isTypeSelector, "\"Polygon\"");
    }
    if (auto o = make<cnaui::scene::shape::Polyline>())
    {
        CNAUI_GETTER("Polyline baselineOffset", getBaselineOffset, isBaselineOffset, "-1.0");
        CNAUI_GETTER("Polyline fill", getFill, isFill, "null");
        CNAUI_GETTER("Polyline pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Polyline resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Polyline smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Polyline stroke", getStroke, isStroke, "0x000000ff");
        CNAUI_GETTER("Polyline strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Polyline strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Polyline strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Polyline strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Polyline strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Polyline strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Polyline typeSelector", getTypeSelector, isTypeSelector, "\"Polyline\"");
    }
    if (auto o = make<cnaui::scene::shape::QuadCurve>())
    {
        CNAUI_GETTER("QuadCurve controlX", getControlX, isControlX, "0.0");
        CNAUI_GETTER("QuadCurve controlY", getControlY, isControlY, "0.0");
        CNAUI_GETTER("QuadCurve endX", getEndX, isEndX, "0.0");
        CNAUI_GETTER("QuadCurve endY", getEndY, isEndY, "0.0");
        CNAUI_GETTER("QuadCurve fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("QuadCurve pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("QuadCurve resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("QuadCurve smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("QuadCurve startX", getStartX, isStartX, "0.0");
        CNAUI_GETTER("QuadCurve startY", getStartY, isStartY, "0.0");
        CNAUI_GETTER("QuadCurve stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("QuadCurve strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("QuadCurve strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("QuadCurve strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("QuadCurve strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("QuadCurve strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("QuadCurve strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("QuadCurve typeSelector", getTypeSelector, isTypeSelector, "\"QuadCurve\"");
    }
    if (auto o = make<cnaui::scene::shape::QuadCurveTo>())
    {
        CNAUI_GETTER("QuadCurveTo absolute", getAbsolute, isAbsolute, "true");
        CNAUI_GETTER("QuadCurveTo controlX", getControlX, isControlX, "0.0");
        CNAUI_GETTER("QuadCurveTo controlY", getControlY, isControlY, "0.0");
    }
    if (auto o = make<cnaui::scene::shape::Rectangle>())
    {
        CNAUI_GETTER("Rectangle accessibleHelp", getAccessibleHelp, isAccessibleHelp, "null");
        CNAUI_GETTER("Rectangle accessibleRole", getAccessibleRole, isAccessibleRole, "NODE");
        CNAUI_GETTER("Rectangle accessibleRoleDescription", getAccessibleRoleDescription, isAccessibleRoleDescription, "null");
        CNAUI_GETTER("Rectangle accessibleText", getAccessibleText, isAccessibleText, "null");
        CNAUI_GETTER("Rectangle arcHeight", getArcHeight, isArcHeight, "0.0");
        CNAUI_GETTER("Rectangle arcWidth", getArcWidth, isArcWidth, "0.0");
        CNAUI_GETTER("Rectangle baselineOffset", getBaselineOffset, isBaselineOffset, "0.0");
        CNAUI_GETTER("Rectangle blendMode", getBlendMode, isBlendMode, "null");
        CNAUI_GETTER("Rectangle cache", getCache, isCache, "false");
        CNAUI_GETTER("Rectangle cacheHint", getCacheHint, isCacheHint, "DEFAULT");
        CNAUI_GETTER("Rectangle contentBias", getContentBias, isContentBias, "null");
        CNAUI_GETTER("Rectangle depthTest", getDepthTest, isDepthTest, "INHERIT");
        CNAUI_GETTER("Rectangle disable", getDisable, isDisable, "false");
        CNAUI_GETTER("Rectangle disabled", getDisabled, isDisabled, "false");
        CNAUI_GETTER("Rectangle effectiveNodeOrientation", getEffectiveNodeOrientation, isEffectiveNodeOrientation, "LEFT_TO_RIGHT");
        CNAUI_GETTER("Rectangle fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Rectangle focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Rectangle focusVisible", getFocusVisible, isFocusVisible, "false");
        CNAUI_GETTER("Rectangle focusWithin", getFocusWithin, isFocusWithin, "false");
        CNAUI_GETTER("Rectangle focused", getFocused, isFocused, "false");
        CNAUI_GETTER("Rectangle height", getHeight, isHeight, "0.0");
        CNAUI_GETTER("Rectangle hover", getHover, isHover, "false");
        CNAUI_GETTER("Rectangle id", getId, isId, "null");
        CNAUI_GETTER("Rectangle layoutX", getLayoutX, isLayoutX, "0.0");
        CNAUI_GETTER("Rectangle layoutY", getLayoutY, isLayoutY, "0.0");
        CNAUI_GETTER("Rectangle managed", getManaged, isManaged, "true");
        CNAUI_GETTER("Rectangle mouseTransparent", getMouseTransparent, isMouseTransparent, "false");
        CNAUI_GETTER("Rectangle nodeOrientation", getNodeOrientation, isNodeOrientation, "INHERIT");
        CNAUI_GETTER("Rectangle opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Rectangle pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("Rectangle pressed", getPressed, isPressed, "false");
        CNAUI_GETTER("Rectangle resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Rectangle rotate", getRotate, isRotate, "0.0");
        CNAUI_GETTER("Rectangle rotationAxis", getRotationAxis, isRotationAxis, "Point3D [x = 0.0, y = 0.0, z = 1.0]");
        CNAUI_GETTER("Rectangle scaleX", getScaleX, isScaleX, "1.0");
        CNAUI_GETTER("Rectangle scaleY", getScaleY, isScaleY, "1.0");
        CNAUI_GETTER("Rectangle scaleZ", getScaleZ, isScaleZ, "1.0");
        CNAUI_GETTER("Rectangle smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Rectangle stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Rectangle strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Rectangle strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Rectangle strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Rectangle strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Rectangle strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Rectangle strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Rectangle style", getStyle, isStyle, "\"\"");
        CNAUI_GETTER("Rectangle translateX", getTranslateX, isTranslateX, "0.0");
        CNAUI_GETTER("Rectangle translateY", getTranslateY, isTranslateY, "0.0");
        CNAUI_GETTER("Rectangle translateZ", getTranslateZ, isTranslateZ, "0.0");
        CNAUI_GETTER("Rectangle typeSelector", getTypeSelector, isTypeSelector, "\"Rectangle\"");
        CNAUI_GETTER("Rectangle viewOrder", getViewOrder, isViewOrder, "0.0");
        CNAUI_GETTER("Rectangle visible", getVisible, isVisible, "true");
        CNAUI_GETTER("Rectangle width", getWidth, isWidth, "0.0");
        CNAUI_GETTER("Rectangle x", getX, isX, "0.0");
        CNAUI_GETTER("Rectangle y", getY, isY, "0.0");
    }
    if (auto o = make<cnaui::scene::shape::SVGPath>())
    {
        CNAUI_GETTER("SVGPath baselineOffset", getBaselineOffset, isBaselineOffset, "-1.0");
        CNAUI_GETTER("SVGPath content", getContent, isContent, "\"\"");
        CNAUI_GETTER("SVGPath fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("SVGPath fillRule", getFillRule, isFillRule, "NON_ZERO");
        CNAUI_GETTER("SVGPath pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("SVGPath resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("SVGPath smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("SVGPath stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("SVGPath strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("SVGPath strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("SVGPath strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("SVGPath strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("SVGPath strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("SVGPath strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("SVGPath typeSelector", getTypeSelector, isTypeSelector, "\"SVGPath\"");
    }
    if (auto o = make<cnaui::scene::shape::VLineTo>())
    {
        CNAUI_GETTER("VLineTo absolute", getAbsolute, isAbsolute, "true");
    }
    if (auto o = make<cnaui::scene::text::Text>())
    {
        CNAUI_GETTER("Text accessibleHelp", getAccessibleHelp, isAccessibleHelp, "null");
        CNAUI_GETTER("Text accessibleRole", getAccessibleRole, isAccessibleRole, "TEXT");
        CNAUI_GETTER("Text accessibleRoleDescription", getAccessibleRoleDescription, isAccessibleRoleDescription, "null");
        CNAUI_GETTER("Text accessibleText", getAccessibleText, isAccessibleText, "null");
        CNAUI_GETTER("Text baselineOffset", getBaselineOffset, isBaselineOffset, "13.897000312805176");
        CNAUI_GETTER("Text blendMode", getBlendMode, isBlendMode, "null");
        CNAUI_GETTER("Text boundsType", getBoundsType, isBoundsType, "LOGICAL");
        CNAUI_GETTER("Text cache", getCache, isCache, "false");
        CNAUI_GETTER("Text cacheHint", getCacheHint, isCacheHint, "DEFAULT");
        CNAUI_GETTER("Text caretBias", getCaretBias, isCaretBias, "true");
        CNAUI_GETTER("Text caretPosition", getCaretPosition, isCaretPosition, "-1");
        CNAUI_GETTER("Text contentBias", getContentBias, isContentBias, "null");
        CNAUI_GETTER("Text depthTest", getDepthTest, isDepthTest, "INHERIT");
        CNAUI_GETTER("Text disable", getDisable, isDisable, "false");
        CNAUI_GETTER("Text disabled", getDisabled, isDisabled, "false");
        CNAUI_GETTER("Text effectiveNodeOrientation", getEffectiveNodeOrientation, isEffectiveNodeOrientation, "LEFT_TO_RIGHT");
        CNAUI_GETTER("Text fill", getFill, isFill, "0x000000ff");
        CNAUI_GETTER("Text focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Text focusVisible", getFocusVisible, isFocusVisible, "false");
        CNAUI_GETTER("Text focusWithin", getFocusWithin, isFocusWithin, "false");
        CNAUI_GETTER("Text focused", getFocused, isFocused, "false");
        CNAUI_GETTER("Text fontSmoothingType", getFontSmoothingType, isFontSmoothingType, "GRAY");
        CNAUI_GETTER("Text hover", getHover, isHover, "false");
        CNAUI_GETTER("Text id", getId, isId, "null");
        CNAUI_GETTER("Text layoutX", getLayoutX, isLayoutX, "0.0");
        CNAUI_GETTER("Text layoutY", getLayoutY, isLayoutY, "0.0");
        CNAUI_GETTER("Text lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("Text managed", getManaged, isManaged, "true");
        CNAUI_GETTER("Text mouseTransparent", getMouseTransparent, isMouseTransparent, "false");
        CNAUI_GETTER("Text nodeOrientation", getNodeOrientation, isNodeOrientation, "INHERIT");
        CNAUI_GETTER("Text opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Text pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Text pressed", getPressed, isPressed, "false");
        CNAUI_GETTER("Text resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Text rotate", getRotate, isRotate, "0.0");
        CNAUI_GETTER("Text rotationAxis", getRotationAxis, isRotationAxis, "Point3D [x = 0.0, y = 0.0, z = 1.0]");
        CNAUI_GETTER("Text scaleX", getScaleX, isScaleX, "1.0");
        CNAUI_GETTER("Text scaleY", getScaleY, isScaleY, "1.0");
        CNAUI_GETTER("Text scaleZ", getScaleZ, isScaleZ, "1.0");
        CNAUI_GETTER("Text selectionEnd", getSelectionEnd, isSelectionEnd, "-1");
        CNAUI_GETTER("Text selectionFill", getSelectionFill, isSelectionFill, "0xffffffff");
        CNAUI_GETTER("Text selectionStart", getSelectionStart, isSelectionStart, "-1");
        CNAUI_GETTER("Text smooth", getSmooth, isSmooth, "true");
        CNAUI_GETTER("Text strikethrough", getStrikethrough, isStrikethrough, "false");
        CNAUI_GETTER("Text stroke", getStroke, isStroke, "null");
        CNAUI_GETTER("Text strokeDashOffset", getStrokeDashOffset, isStrokeDashOffset, "0.0");
        CNAUI_GETTER("Text strokeLineCap", getStrokeLineCap, isStrokeLineCap, "SQUARE");
        CNAUI_GETTER("Text strokeLineJoin", getStrokeLineJoin, isStrokeLineJoin, "MITER");
        CNAUI_GETTER("Text strokeMiterLimit", getStrokeMiterLimit, isStrokeMiterLimit, "10.0");
        CNAUI_GETTER("Text strokeType", getStrokeType, isStrokeType, "CENTERED");
        CNAUI_GETTER("Text strokeWidth", getStrokeWidth, isStrokeWidth, "1.0");
        CNAUI_GETTER("Text style", getStyle, isStyle, "\"\"");
        CNAUI_GETTER("Text tabSize", getTabSize, isTabSize, "8");
        CNAUI_GETTER("Text text", getText, isText, "\"\"");
        CNAUI_GETTER("Text textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("Text textOrigin", getTextOrigin, isTextOrigin, "BASELINE");
        CNAUI_GETTER("Text translateX", getTranslateX, isTranslateX, "0.0");
        CNAUI_GETTER("Text translateY", getTranslateY, isTranslateY, "0.0");
        CNAUI_GETTER("Text translateZ", getTranslateZ, isTranslateZ, "0.0");
        CNAUI_GETTER("Text typeSelector", getTypeSelector, isTypeSelector, "\"Text\"");
        CNAUI_GETTER("Text underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("Text viewOrder", getViewOrder, isViewOrder, "0.0");
        CNAUI_GETTER("Text visible", getVisible, isVisible, "true");
        CNAUI_GETTER("Text wrappingWidth", getWrappingWidth, isWrappingWidth, "0.0");
        CNAUI_GETTER("Text x", getX, isX, "0.0");
        CNAUI_GETTER("Text y", getY, isY, "0.0");
    }
    if (auto o = make<cnaui::scene::text::TextFlow>())
    {
        CNAUI_GETTER("TextFlow accessibleRole", getAccessibleRole, isAccessibleRole, "TEXT");
        CNAUI_GETTER("TextFlow contentBias", getContentBias, isContentBias, "HORIZONTAL");
        CNAUI_GETTER("TextFlow tabSize", getTabSize, isTabSize, "8");
        CNAUI_GETTER("TextFlow typeSelector", getTypeSelector, isTypeSelector, "\"TextFlow\"");
    }
    if (auto o = make<cnaui::scene::transform::Affine>())
    {
        CNAUI_GETTER("Affine identity", getIdentity, isIdentity, "true");
        CNAUI_GETTER("Affine mxx", getMxx, isMxx, "1.0");
        CNAUI_GETTER("Affine mxy", getMxy, isMxy, "0.0");
        CNAUI_GETTER("Affine mxz", getMxz, isMxz, "0.0");
        CNAUI_GETTER("Affine myx", getMyx, isMyx, "0.0");
        CNAUI_GETTER("Affine myy", getMyy, isMyy, "1.0");
        CNAUI_GETTER("Affine myz", getMyz, isMyz, "0.0");
        CNAUI_GETTER("Affine mzx", getMzx, isMzx, "0.0");
        CNAUI_GETTER("Affine mzy", getMzy, isMzy, "0.0");
        CNAUI_GETTER("Affine mzz", getMzz, isMzz, "1.0");
        CNAUI_GETTER("Affine tx", getTx, isTx, "0.0");
        CNAUI_GETTER("Affine ty", getTy, isTy, "0.0");
        CNAUI_GETTER("Affine type2D", getType2D, isType2D, "true");
        CNAUI_GETTER("Affine tz", getTz, isTz, "0.0");
    }
    if (auto o = make<cnaui::scene::transform::Rotate>())
    {
        CNAUI_GETTER("Rotate angle", getAngle, isAngle, "0.0");
        CNAUI_GETTER("Rotate axis", getAxis, isAxis, "Point3D [x = 0.0, y = 0.0, z = 1.0]");
        CNAUI_GETTER("Rotate identity", getIdentity, isIdentity, "true");
        CNAUI_GETTER("Rotate mxx", getMxx, isMxx, "1.0");
        CNAUI_GETTER("Rotate mxy", getMxy, isMxy, "-0.0");
        CNAUI_GETTER("Rotate mxz", getMxz, isMxz, "0.0");
        CNAUI_GETTER("Rotate myx", getMyx, isMyx, "0.0");
        CNAUI_GETTER("Rotate myy", getMyy, isMyy, "1.0");
        CNAUI_GETTER("Rotate myz", getMyz, isMyz, "0.0");
        CNAUI_GETTER("Rotate mzx", getMzx, isMzx, "0.0");
        CNAUI_GETTER("Rotate mzy", getMzy, isMzy, "0.0");
        CNAUI_GETTER("Rotate mzz", getMzz, isMzz, "1.0");
        CNAUI_GETTER("Rotate pivotX", getPivotX, isPivotX, "0.0");
        CNAUI_GETTER("Rotate pivotY", getPivotY, isPivotY, "0.0");
        CNAUI_GETTER("Rotate pivotZ", getPivotZ, isPivotZ, "0.0");
        CNAUI_GETTER("Rotate tx", getTx, isTx, "0.0");
        CNAUI_GETTER("Rotate ty", getTy, isTy, "0.0");
        CNAUI_GETTER("Rotate type2D", getType2D, isType2D, "true");
        CNAUI_GETTER("Rotate tz", getTz, isTz, "0.0");
    }
    if (auto o = make<cnaui::scene::transform::Scale>())
    {
        CNAUI_GETTER("Scale identity", getIdentity, isIdentity, "true");
        CNAUI_GETTER("Scale mxx", getMxx, isMxx, "1.0");
        CNAUI_GETTER("Scale mxy", getMxy, isMxy, "0.0");
        CNAUI_GETTER("Scale mxz", getMxz, isMxz, "0.0");
        CNAUI_GETTER("Scale myx", getMyx, isMyx, "0.0");
        CNAUI_GETTER("Scale myy", getMyy, isMyy, "1.0");
        CNAUI_GETTER("Scale myz", getMyz, isMyz, "0.0");
        CNAUI_GETTER("Scale mzx", getMzx, isMzx, "0.0");
        CNAUI_GETTER("Scale mzy", getMzy, isMzy, "0.0");
        CNAUI_GETTER("Scale mzz", getMzz, isMzz, "1.0");
        CNAUI_GETTER("Scale pivotX", getPivotX, isPivotX, "0.0");
        CNAUI_GETTER("Scale pivotY", getPivotY, isPivotY, "0.0");
        CNAUI_GETTER("Scale pivotZ", getPivotZ, isPivotZ, "0.0");
        CNAUI_GETTER("Scale tx", getTx, isTx, "0.0");
        CNAUI_GETTER("Scale ty", getTy, isTy, "0.0");
        CNAUI_GETTER("Scale type2D", getType2D, isType2D, "true");
        CNAUI_GETTER("Scale tz", getTz, isTz, "0.0");
        CNAUI_GETTER("Scale x", getX, isX, "1.0");
        CNAUI_GETTER("Scale y", getY, isY, "1.0");
        CNAUI_GETTER("Scale z", getZ, isZ, "1.0");
    }
    if (auto o = make<cnaui::scene::transform::Shear>())
    {
        CNAUI_GETTER("Shear identity", getIdentity, isIdentity, "true");
        CNAUI_GETTER("Shear mxx", getMxx, isMxx, "1.0");
        CNAUI_GETTER("Shear mxy", getMxy, isMxy, "0.0");
        CNAUI_GETTER("Shear mxz", getMxz, isMxz, "0.0");
        CNAUI_GETTER("Shear myx", getMyx, isMyx, "0.0");
        CNAUI_GETTER("Shear myy", getMyy, isMyy, "1.0");
        CNAUI_GETTER("Shear myz", getMyz, isMyz, "0.0");
        CNAUI_GETTER("Shear mzx", getMzx, isMzx, "0.0");
        CNAUI_GETTER("Shear mzy", getMzy, isMzy, "0.0");
        CNAUI_GETTER("Shear mzz", getMzz, isMzz, "1.0");
        CNAUI_GETTER("Shear pivotX", getPivotX, isPivotX, "0.0");
        CNAUI_GETTER("Shear pivotY", getPivotY, isPivotY, "0.0");
        CNAUI_GETTER("Shear tx", getTx, isTx, "-0.0");
        CNAUI_GETTER("Shear ty", getTy, isTy, "-0.0");
        CNAUI_GETTER("Shear type2D", getType2D, isType2D, "true");
        CNAUI_GETTER("Shear tz", getTz, isTz, "0.0");
    }
    if (auto o = make<cnaui::scene::transform::TransformChangedEvent>())
    {
        CNAUI_GETTER("TransformChangedEvent consumed", getConsumed, isConsumed, "false");
    }
    if (auto o = make<cnaui::scene::transform::Translate>())
    {
        CNAUI_GETTER("Translate identity", getIdentity, isIdentity, "true");
        CNAUI_GETTER("Translate mxx", getMxx, isMxx, "1.0");
        CNAUI_GETTER("Translate mxy", getMxy, isMxy, "0.0");
        CNAUI_GETTER("Translate mxz", getMxz, isMxz, "0.0");
        CNAUI_GETTER("Translate myx", getMyx, isMyx, "0.0");
        CNAUI_GETTER("Translate myy", getMyy, isMyy, "1.0");
        CNAUI_GETTER("Translate myz", getMyz, isMyz, "0.0");
        CNAUI_GETTER("Translate mzx", getMzx, isMzx, "0.0");
        CNAUI_GETTER("Translate mzy", getMzy, isMzy, "0.0");
        CNAUI_GETTER("Translate mzz", getMzz, isMzz, "1.0");
        CNAUI_GETTER("Translate tx", getTx, isTx, "0.0");
        CNAUI_GETTER("Translate ty", getTy, isTy, "0.0");
        CNAUI_GETTER("Translate type2D", getType2D, isType2D, "true");
        CNAUI_GETTER("Translate tz", getTz, isTz, "0.0");
        CNAUI_GETTER("Translate z", getZ, isZ, "0.0");
    }
    if (auto o = make<cnaui::stage::DirectoryChooser>())
    {
        CNAUI_GETTER("DirectoryChooser title", getTitle, isTitle, "null");
    }
    if (auto o = make<cnaui::stage::FileChooser>())
    {
        CNAUI_GETTER("FileChooser initialFileName", getInitialFileName, isInitialFileName, "null");
        CNAUI_GETTER("FileChooser title", getTitle, isTitle, "null");
    }
    if (auto o = make<cnaui::stage::Popup>())
    {
        CNAUI_GETTER("Popup anchorLocation", getAnchorLocation, isAnchorLocation, "WINDOW_TOP_LEFT");
        CNAUI_GETTER("Popup anchorX", getAnchorX, isAnchorX, "NaN");
        CNAUI_GETTER("Popup anchorY", getAnchorY, isAnchorY, "NaN");
        CNAUI_GETTER("Popup autoFix", getAutoFix, isAutoFix, "true");
        CNAUI_GETTER("Popup autoHide", getAutoHide, isAutoHide, "false");
        CNAUI_GETTER("Popup consumeAutoHidingEvents", getConsumeAutoHidingEvents, isConsumeAutoHidingEvents, "true");
        CNAUI_GETTER("Popup forceIntegerRenderScale", getForceIntegerRenderScale, isForceIntegerRenderScale, "false");
        CNAUI_GETTER("Popup height", getHeight, isHeight, "NaN");
        CNAUI_GETTER("Popup hideOnEscape", getHideOnEscape, isHideOnEscape, "true");
        CNAUI_GETTER("Popup outputScaleX", getOutputScaleX, isOutputScaleX, "1.0");
        CNAUI_GETTER("Popup outputScaleY", getOutputScaleY, isOutputScaleY, "1.0");
        CNAUI_GETTER("Popup renderScaleX", getRenderScaleX, isRenderScaleX, "1.0");
        CNAUI_GETTER("Popup renderScaleY", getRenderScaleY, isRenderScaleY, "1.0");
        CNAUI_GETTER("Popup showing", getShowing, isShowing, "false");
        CNAUI_GETTER("Popup width", getWidth, isWidth, "NaN");
        CNAUI_GETTER("Popup x", getX, isX, "NaN");
        CNAUI_GETTER("Popup y", getY, isY, "NaN");
    }
    if (auto o = make<cnaui::stage::Stage>())
    {
        CNAUI_GETTER("Stage alwaysOnTop", getAlwaysOnTop, isAlwaysOnTop, "false");
        CNAUI_GETTER("Stage focused", getFocused, isFocused, "false");
        CNAUI_GETTER("Stage forceIntegerRenderScale", getForceIntegerRenderScale, isForceIntegerRenderScale, "false");
        CNAUI_GETTER("Stage fullScreen", getFullScreen, isFullScreen, "false");
        CNAUI_GETTER("Stage fullScreenExitHint", getFullScreenExitHint, isFullScreenExitHint, "null");
        CNAUI_GETTER("Stage height", getHeight, isHeight, "NaN");
        CNAUI_GETTER("Stage iconified", getIconified, isIconified, "false");
        CNAUI_GETTER("Stage maxHeight", getMaxHeight, isMaxHeight, "1.7976931348623157E308");
        CNAUI_GETTER("Stage maxWidth", getMaxWidth, isMaxWidth, "1.7976931348623157E308");
        CNAUI_GETTER("Stage maximized", getMaximized, isMaximized, "false");
        CNAUI_GETTER("Stage minHeight", getMinHeight, isMinHeight, "0.0");
        CNAUI_GETTER("Stage minWidth", getMinWidth, isMinWidth, "0.0");
        CNAUI_GETTER("Stage modality", getModality, isModality, "NONE");
        CNAUI_GETTER("Stage opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Stage outputScaleX", getOutputScaleX, isOutputScaleX, "1.0");
        CNAUI_GETTER("Stage outputScaleY", getOutputScaleY, isOutputScaleY, "1.0");
        CNAUI_GETTER("Stage renderScaleX", getRenderScaleX, isRenderScaleX, "1.0");
        CNAUI_GETTER("Stage renderScaleY", getRenderScaleY, isRenderScaleY, "1.0");
        CNAUI_GETTER("Stage resizable", getResizable, isResizable, "true");
        CNAUI_GETTER("Stage showing", getShowing, isShowing, "false");
        CNAUI_GETTER("Stage style", getStyle, isStyle, "DECORATED");
        CNAUI_GETTER("Stage title", getTitle, isTitle, "null");
        CNAUI_GETTER("Stage width", getWidth, isWidth, "NaN");
        CNAUI_GETTER("Stage x", getX, isX, "NaN");
        CNAUI_GETTER("Stage y", getY, isY, "NaN");
    }
    finish();
}
