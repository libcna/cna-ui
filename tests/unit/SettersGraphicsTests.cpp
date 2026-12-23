// SPDX-License-Identifier: MIT
// Written by tools/gen_setters_test.py from tests/data/javafx-setters.txt: what a getter tells after its setter was
// given a number, next to JavaFX 21. Do not edit; the differences that are meant are in SettersKnown.cpp.
#include "GettersSupport.hpp"

#include <limits>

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
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/chart/CategoryAxis.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/effect/Bloom.hpp"
#include "CNAUI/scene/effect/BoxBlur.hpp"
#include "CNAUI/scene/effect/ColorAdjust.hpp"
#include "CNAUI/scene/effect/ColorInput.hpp"
#include "CNAUI/scene/effect/DisplacementMap.hpp"
#include "CNAUI/scene/effect/DropShadow.hpp"
#include "CNAUI/scene/effect/FloatMap.hpp"
#include "CNAUI/scene/effect/GaussianBlur.hpp"
#include "CNAUI/scene/effect/Glow.hpp"
#include "CNAUI/scene/effect/InnerShadow.hpp"
#include "CNAUI/scene/effect/Lighting.hpp"
#include "CNAUI/scene/effect/MotionBlur.hpp"
#include "CNAUI/scene/effect/PerspectiveTransform.hpp"
#include "CNAUI/scene/effect/Reflection.hpp"
#include "CNAUI/scene/effect/SepiaTone.hpp"
#include "CNAUI/scene/effect/Shadow.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/layout/ColumnConstraints.hpp"
#include "CNAUI/scene/layout/FlowPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/RowConstraints.hpp"
#include "CNAUI/scene/layout/TilePane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"
#include "CNAUI/scene/transform/Affine.hpp"
#include "CNAUI/scene/transform/Rotate.hpp"
#include "CNAUI/scene/transform/Scale.hpp"
#include "CNAUI/scene/transform/Shear.hpp"
#include "CNAUI/scene/transform/Translate.hpp"
#include "CNAUI/stage/Popup.hpp"
#include "CNAUI/stage/Stage.hpp"

TEST_F(SettersLikeJavaFX, Graphics)
{
    {
        using T = cnaui::animation::FadeTransition;
        CNAUI_SETTER("FadeTransition byValue -5.0", setByValue, getByValue, -5.0, "-5.0");
        CNAUI_SETTER("FadeTransition byValue 0.0", setByValue, getByValue, 0.0, "0.0");
        CNAUI_SETTER("FadeTransition byValue 0.5", setByValue, getByValue, 0.5, "0.5");
        CNAUI_SETTER("FadeTransition byValue 2.0", setByValue, getByValue, 2.0, "2.0");
        CNAUI_SETTER("FadeTransition byValue 150.0", setByValue, getByValue, 150.0, "150.0");
        CNAUI_SETTER("FadeTransition byValue NaN", setByValue, getByValue, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("FadeTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("FadeTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("FadeTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("FadeTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("FadeTransition fromValue -5.0", setFromValue, getFromValue, -5.0, "-5.0");
        CNAUI_SETTER("FadeTransition fromValue 0.0", setFromValue, getFromValue, 0.0, "0.0");
        CNAUI_SETTER("FadeTransition fromValue 0.5", setFromValue, getFromValue, 0.5, "0.5");
        CNAUI_SETTER("FadeTransition fromValue 2.0", setFromValue, getFromValue, 2.0, "2.0");
        CNAUI_SETTER("FadeTransition fromValue 150.0", setFromValue, getFromValue, 150.0, "150.0");
        CNAUI_SETTER("FadeTransition fromValue NaN", setFromValue, getFromValue, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("FadeTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("FadeTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("FadeTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("FadeTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("FadeTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("FadeTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("FadeTransition toValue -5.0", setToValue, getToValue, -5.0, "-5.0");
        CNAUI_SETTER("FadeTransition toValue 0.0", setToValue, getToValue, 0.0, "0.0");
        CNAUI_SETTER("FadeTransition toValue 0.5", setToValue, getToValue, 0.5, "0.5");
        CNAUI_SETTER("FadeTransition toValue 2.0", setToValue, getToValue, 2.0, "2.0");
        CNAUI_SETTER("FadeTransition toValue 150.0", setToValue, getToValue, 150.0, "150.0");
        CNAUI_SETTER("FadeTransition toValue NaN", setToValue, getToValue, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::FillTransition;
        CNAUI_SETTER("FillTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("FillTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("FillTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("FillTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("FillTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("FillTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("FillTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("FillTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("FillTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("FillTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::ParallelTransition;
        CNAUI_SETTER("ParallelTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("ParallelTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("ParallelTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("ParallelTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("ParallelTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("ParallelTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("ParallelTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("ParallelTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("ParallelTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("ParallelTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::PathTransition;
        CNAUI_SETTER("PathTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("PathTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("PathTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("PathTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("PathTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("PathTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("PathTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("PathTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("PathTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("PathTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::PauseTransition;
        CNAUI_SETTER("PauseTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("PauseTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("PauseTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("PauseTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("PauseTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("PauseTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("PauseTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("PauseTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("PauseTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("PauseTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::RotateTransition;
        CNAUI_SETTER("RotateTransition byAngle -5.0", setByAngle, getByAngle, -5.0, "-5.0");
        CNAUI_SETTER("RotateTransition byAngle 0.0", setByAngle, getByAngle, 0.0, "0.0");
        CNAUI_SETTER("RotateTransition byAngle 0.5", setByAngle, getByAngle, 0.5, "0.5");
        CNAUI_SETTER("RotateTransition byAngle 2.0", setByAngle, getByAngle, 2.0, "2.0");
        CNAUI_SETTER("RotateTransition byAngle 150.0", setByAngle, getByAngle, 150.0, "150.0");
        CNAUI_SETTER("RotateTransition byAngle NaN", setByAngle, getByAngle, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("RotateTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("RotateTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("RotateTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("RotateTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("RotateTransition fromAngle -5.0", setFromAngle, getFromAngle, -5.0, "-5.0");
        CNAUI_SETTER("RotateTransition fromAngle 0.0", setFromAngle, getFromAngle, 0.0, "0.0");
        CNAUI_SETTER("RotateTransition fromAngle 0.5", setFromAngle, getFromAngle, 0.5, "0.5");
        CNAUI_SETTER("RotateTransition fromAngle 2.0", setFromAngle, getFromAngle, 2.0, "2.0");
        CNAUI_SETTER("RotateTransition fromAngle 150.0", setFromAngle, getFromAngle, 150.0, "150.0");
        CNAUI_SETTER("RotateTransition fromAngle NaN", setFromAngle, getFromAngle, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("RotateTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("RotateTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("RotateTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("RotateTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("RotateTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("RotateTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("RotateTransition toAngle -5.0", setToAngle, getToAngle, -5.0, "-5.0");
        CNAUI_SETTER("RotateTransition toAngle 0.0", setToAngle, getToAngle, 0.0, "0.0");
        CNAUI_SETTER("RotateTransition toAngle 0.5", setToAngle, getToAngle, 0.5, "0.5");
        CNAUI_SETTER("RotateTransition toAngle 2.0", setToAngle, getToAngle, 2.0, "2.0");
        CNAUI_SETTER("RotateTransition toAngle 150.0", setToAngle, getToAngle, 150.0, "150.0");
        CNAUI_SETTER("RotateTransition toAngle NaN", setToAngle, getToAngle, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::ScaleTransition;
        CNAUI_SETTER("ScaleTransition byX -5.0", setByX, getByX, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition byX 0.0", setByX, getByX, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition byX 0.5", setByX, getByX, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition byX 2.0", setByX, getByX, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition byX 150.0", setByX, getByX, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition byX NaN", setByX, getByX, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("ScaleTransition byY -5.0", setByY, getByY, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition byY 0.0", setByY, getByY, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition byY 0.5", setByY, getByY, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition byY 2.0", setByY, getByY, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition byY 150.0", setByY, getByY, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition byY NaN", setByY, getByY, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("ScaleTransition byZ -5.0", setByZ, getByZ, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition byZ 0.0", setByZ, getByZ, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition byZ 0.5", setByZ, getByZ, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition byZ 2.0", setByZ, getByZ, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition byZ 150.0", setByZ, getByZ, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition byZ NaN", setByZ, getByZ, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("ScaleTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("ScaleTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("ScaleTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("ScaleTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("ScaleTransition fromX -5.0", setFromX, getFromX, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition fromX 0.0", setFromX, getFromX, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition fromX 0.5", setFromX, getFromX, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition fromX 2.0", setFromX, getFromX, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition fromX 150.0", setFromX, getFromX, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition fromX NaN", setFromX, getFromX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScaleTransition fromY -5.0", setFromY, getFromY, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition fromY 0.0", setFromY, getFromY, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition fromY 0.5", setFromY, getFromY, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition fromY 2.0", setFromY, getFromY, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition fromY 150.0", setFromY, getFromY, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition fromY NaN", setFromY, getFromY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScaleTransition fromZ -5.0", setFromZ, getFromZ, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition fromZ 0.0", setFromZ, getFromZ, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition fromZ 0.5", setFromZ, getFromZ, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition fromZ 2.0", setFromZ, getFromZ, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition fromZ 150.0", setFromZ, getFromZ, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition fromZ NaN", setFromZ, getFromZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScaleTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScaleTransition toX -5.0", setToX, getToX, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition toX 0.0", setToX, getToX, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition toX 0.5", setToX, getToX, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition toX 2.0", setToX, getToX, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition toX 150.0", setToX, getToX, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition toX NaN", setToX, getToX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScaleTransition toY -5.0", setToY, getToY, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition toY 0.0", setToY, getToY, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition toY 0.5", setToY, getToY, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition toY 2.0", setToY, getToY, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition toY 150.0", setToY, getToY, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition toY NaN", setToY, getToY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScaleTransition toZ -5.0", setToZ, getToZ, -5.0, "-5.0");
        CNAUI_SETTER("ScaleTransition toZ 0.0", setToZ, getToZ, 0.0, "0.0");
        CNAUI_SETTER("ScaleTransition toZ 0.5", setToZ, getToZ, 0.5, "0.5");
        CNAUI_SETTER("ScaleTransition toZ 2.0", setToZ, getToZ, 2.0, "2.0");
        CNAUI_SETTER("ScaleTransition toZ 150.0", setToZ, getToZ, 150.0, "150.0");
        CNAUI_SETTER("ScaleTransition toZ NaN", setToZ, getToZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::SequentialTransition;
        CNAUI_SETTER("SequentialTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("SequentialTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("SequentialTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("SequentialTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("SequentialTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("SequentialTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("SequentialTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("SequentialTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("SequentialTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("SequentialTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::StrokeTransition;
        CNAUI_SETTER("StrokeTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("StrokeTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("StrokeTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("StrokeTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("StrokeTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("StrokeTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("StrokeTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("StrokeTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("StrokeTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("StrokeTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::Timeline;
        CNAUI_SETTER("Timeline cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("Timeline cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("Timeline cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("Timeline cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("Timeline rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("Timeline rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("Timeline rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("Timeline rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("Timeline rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("Timeline rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::animation::TranslateTransition;
        CNAUI_SETTER("TranslateTransition byX -5.0", setByX, getByX, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition byX 0.0", setByX, getByX, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition byX 0.5", setByX, getByX, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition byX 2.0", setByX, getByX, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition byX 150.0", setByX, getByX, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition byX NaN", setByX, getByX, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("TranslateTransition byY -5.0", setByY, getByY, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition byY 0.0", setByY, getByY, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition byY 0.5", setByY, getByY, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition byY 2.0", setByY, getByY, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition byY 150.0", setByY, getByY, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition byY NaN", setByY, getByY, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("TranslateTransition byZ -5.0", setByZ, getByZ, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition byZ 0.0", setByZ, getByZ, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition byZ 0.5", setByZ, getByZ, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition byZ 2.0", setByZ, getByZ, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition byZ 150.0", setByZ, getByZ, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition byZ NaN", setByZ, getByZ, std::numeric_limits<double>::quiet_NaN(), "0.0");
        CNAUI_SETTER("TranslateTransition cycleCount -5", setCycleCount, getCycleCount, -5, "-5");
        CNAUI_SETTER("TranslateTransition cycleCount 0", setCycleCount, getCycleCount, 0, "0");
        CNAUI_SETTER("TranslateTransition cycleCount 3", setCycleCount, getCycleCount, 3, "3");
        CNAUI_SETTER("TranslateTransition cycleCount 150", setCycleCount, getCycleCount, 150, "150");
        CNAUI_SETTER("TranslateTransition fromX -5.0", setFromX, getFromX, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition fromX 0.0", setFromX, getFromX, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition fromX 0.5", setFromX, getFromX, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition fromX 2.0", setFromX, getFromX, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition fromX 150.0", setFromX, getFromX, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition fromX NaN", setFromX, getFromX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TranslateTransition fromY -5.0", setFromY, getFromY, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition fromY 0.0", setFromY, getFromY, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition fromY 0.5", setFromY, getFromY, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition fromY 2.0", setFromY, getFromY, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition fromY 150.0", setFromY, getFromY, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition fromY NaN", setFromY, getFromY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TranslateTransition fromZ -5.0", setFromZ, getFromZ, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition fromZ 0.0", setFromZ, getFromZ, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition fromZ 0.5", setFromZ, getFromZ, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition fromZ 2.0", setFromZ, getFromZ, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition fromZ 150.0", setFromZ, getFromZ, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition fromZ NaN", setFromZ, getFromZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TranslateTransition rate -5.0", setRate, getRate, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition rate 0.0", setRate, getRate, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition rate 0.5", setRate, getRate, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition rate 2.0", setRate, getRate, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition rate 150.0", setRate, getRate, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition rate NaN", setRate, getRate, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TranslateTransition toX -5.0", setToX, getToX, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition toX 0.0", setToX, getToX, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition toX 0.5", setToX, getToX, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition toX 2.0", setToX, getToX, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition toX 150.0", setToX, getToX, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition toX NaN", setToX, getToX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TranslateTransition toY -5.0", setToY, getToY, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition toY 0.0", setToY, getToY, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition toY 0.5", setToY, getToY, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition toY 2.0", setToY, getToY, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition toY 150.0", setToY, getToY, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition toY NaN", setToY, getToY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TranslateTransition toZ -5.0", setToZ, getToZ, -5.0, "-5.0");
        CNAUI_SETTER("TranslateTransition toZ 0.0", setToZ, getToZ, 0.0, "0.0");
        CNAUI_SETTER("TranslateTransition toZ 0.5", setToZ, getToZ, 0.5, "0.5");
        CNAUI_SETTER("TranslateTransition toZ 2.0", setToZ, getToZ, 2.0, "2.0");
        CNAUI_SETTER("TranslateTransition toZ 150.0", setToZ, getToZ, 150.0, "150.0");
        CNAUI_SETTER("TranslateTransition toZ NaN", setToZ, getToZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::canvas::Canvas;
        CNAUI_SETTER("Canvas height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("Canvas height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("Canvas height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("Canvas height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("Canvas height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("Canvas height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Canvas width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("Canvas width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("Canvas width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("Canvas width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("Canvas width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("Canvas width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::chart::CategoryAxis;
        CNAUI_SETTER("CategoryAxis endMargin -5.0", setEndMargin, getEndMargin, -5.0, "-5.0");
        CNAUI_SETTER("CategoryAxis endMargin 0.0", setEndMargin, getEndMargin, 0.0, "0.0");
        CNAUI_SETTER("CategoryAxis endMargin 0.5", setEndMargin, getEndMargin, 0.5, "0.5");
        CNAUI_SETTER("CategoryAxis endMargin 2.0", setEndMargin, getEndMargin, 2.0, "2.0");
        CNAUI_SETTER("CategoryAxis endMargin 150.0", setEndMargin, getEndMargin, 150.0, "150.0");
        CNAUI_SETTER("CategoryAxis endMargin NaN", setEndMargin, getEndMargin, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("CategoryAxis startMargin -5.0", setStartMargin, getStartMargin, -5.0, "-5.0");
        CNAUI_SETTER("CategoryAxis startMargin 0.0", setStartMargin, getStartMargin, 0.0, "0.0");
        CNAUI_SETTER("CategoryAxis startMargin 0.5", setStartMargin, getStartMargin, 0.5, "0.5");
        CNAUI_SETTER("CategoryAxis startMargin 2.0", setStartMargin, getStartMargin, 2.0, "2.0");
        CNAUI_SETTER("CategoryAxis startMargin 150.0", setStartMargin, getStartMargin, 150.0, "150.0");
        CNAUI_SETTER("CategoryAxis startMargin NaN", setStartMargin, getStartMargin, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("CategoryAxis tickLabelGap -5.0", setTickLabelGap, getTickLabelGap, -5.0, "-5.0");
        CNAUI_SETTER("CategoryAxis tickLabelGap 0.0", setTickLabelGap, getTickLabelGap, 0.0, "0.0");
        CNAUI_SETTER("CategoryAxis tickLabelGap 0.5", setTickLabelGap, getTickLabelGap, 0.5, "0.5");
        CNAUI_SETTER("CategoryAxis tickLabelGap 2.0", setTickLabelGap, getTickLabelGap, 2.0, "2.0");
        CNAUI_SETTER("CategoryAxis tickLabelGap 150.0", setTickLabelGap, getTickLabelGap, 150.0, "150.0");
        CNAUI_SETTER("CategoryAxis tickLabelGap NaN", setTickLabelGap, getTickLabelGap, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("CategoryAxis tickLabelRotation -5.0", setTickLabelRotation, getTickLabelRotation, -5.0, "-5.0");
        CNAUI_SETTER("CategoryAxis tickLabelRotation 0.0", setTickLabelRotation, getTickLabelRotation, 0.0, "0.0");
        CNAUI_SETTER("CategoryAxis tickLabelRotation 0.5", setTickLabelRotation, getTickLabelRotation, 0.5, "0.5");
        CNAUI_SETTER("CategoryAxis tickLabelRotation 2.0", setTickLabelRotation, getTickLabelRotation, 2.0, "2.0");
        CNAUI_SETTER("CategoryAxis tickLabelRotation 150.0", setTickLabelRotation, getTickLabelRotation, 150.0, "150.0");
        CNAUI_SETTER("CategoryAxis tickLabelRotation NaN", setTickLabelRotation, getTickLabelRotation, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("CategoryAxis tickLength -5.0", setTickLength, getTickLength, -5.0, "0.0");
        CNAUI_SETTER("CategoryAxis tickLength 0.0", setTickLength, getTickLength, 0.0, "0.0");
        CNAUI_SETTER("CategoryAxis tickLength 0.5", setTickLength, getTickLength, 0.5, "0.5");
        CNAUI_SETTER("CategoryAxis tickLength 2.0", setTickLength, getTickLength, 2.0, "2.0");
        CNAUI_SETTER("CategoryAxis tickLength 150.0", setTickLength, getTickLength, 150.0, "150.0");
        CNAUI_SETTER("CategoryAxis tickLength NaN", setTickLength, getTickLength, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::chart::NumberAxis;
        CNAUI_SETTER("NumberAxis lowerBound -5.0", setLowerBound, getLowerBound, -5.0, "-5.0");
        CNAUI_SETTER("NumberAxis lowerBound 0.0", setLowerBound, getLowerBound, 0.0, "0.0");
        CNAUI_SETTER("NumberAxis lowerBound 0.5", setLowerBound, getLowerBound, 0.5, "0.5");
        CNAUI_SETTER("NumberAxis lowerBound 2.0", setLowerBound, getLowerBound, 2.0, "2.0");
        CNAUI_SETTER("NumberAxis lowerBound 150.0", setLowerBound, getLowerBound, 150.0, "150.0");
        CNAUI_SETTER("NumberAxis lowerBound NaN", setLowerBound, getLowerBound, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("NumberAxis minorTickCount -5", setMinorTickCount, getMinorTickCount, -5, "-5");
        CNAUI_SETTER("NumberAxis minorTickCount 0", setMinorTickCount, getMinorTickCount, 0, "0");
        CNAUI_SETTER("NumberAxis minorTickCount 3", setMinorTickCount, getMinorTickCount, 3, "3");
        CNAUI_SETTER("NumberAxis minorTickCount 150", setMinorTickCount, getMinorTickCount, 150, "150");
        CNAUI_SETTER("NumberAxis minorTickLength -5.0", setMinorTickLength, getMinorTickLength, -5.0, "-5.0");
        CNAUI_SETTER("NumberAxis minorTickLength 0.0", setMinorTickLength, getMinorTickLength, 0.0, "0.0");
        CNAUI_SETTER("NumberAxis minorTickLength 0.5", setMinorTickLength, getMinorTickLength, 0.5, "0.5");
        CNAUI_SETTER("NumberAxis minorTickLength 2.0", setMinorTickLength, getMinorTickLength, 2.0, "2.0");
        CNAUI_SETTER("NumberAxis minorTickLength 150.0", setMinorTickLength, getMinorTickLength, 150.0, "150.0");
        CNAUI_SETTER("NumberAxis minorTickLength NaN", setMinorTickLength, getMinorTickLength, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("NumberAxis tickLabelGap -5.0", setTickLabelGap, getTickLabelGap, -5.0, "-5.0");
        CNAUI_SETTER("NumberAxis tickLabelGap 0.0", setTickLabelGap, getTickLabelGap, 0.0, "0.0");
        CNAUI_SETTER("NumberAxis tickLabelGap 0.5", setTickLabelGap, getTickLabelGap, 0.5, "0.5");
        CNAUI_SETTER("NumberAxis tickLabelGap 2.0", setTickLabelGap, getTickLabelGap, 2.0, "2.0");
        CNAUI_SETTER("NumberAxis tickLabelGap 150.0", setTickLabelGap, getTickLabelGap, 150.0, "150.0");
        CNAUI_SETTER("NumberAxis tickLabelGap NaN", setTickLabelGap, getTickLabelGap, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("NumberAxis tickLabelRotation -5.0", setTickLabelRotation, getTickLabelRotation, -5.0, "-5.0");
        CNAUI_SETTER("NumberAxis tickLabelRotation 0.0", setTickLabelRotation, getTickLabelRotation, 0.0, "0.0");
        CNAUI_SETTER("NumberAxis tickLabelRotation 0.5", setTickLabelRotation, getTickLabelRotation, 0.5, "0.5");
        CNAUI_SETTER("NumberAxis tickLabelRotation 2.0", setTickLabelRotation, getTickLabelRotation, 2.0, "2.0");
        CNAUI_SETTER("NumberAxis tickLabelRotation 150.0", setTickLabelRotation, getTickLabelRotation, 150.0, "150.0");
        CNAUI_SETTER("NumberAxis tickLabelRotation NaN", setTickLabelRotation, getTickLabelRotation, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("NumberAxis tickLength -5.0", setTickLength, getTickLength, -5.0, "0.0");
        CNAUI_SETTER("NumberAxis tickLength 0.0", setTickLength, getTickLength, 0.0, "0.0");
        CNAUI_SETTER("NumberAxis tickLength 0.5", setTickLength, getTickLength, 0.5, "0.5");
        CNAUI_SETTER("NumberAxis tickLength 2.0", setTickLength, getTickLength, 2.0, "2.0");
        CNAUI_SETTER("NumberAxis tickLength 150.0", setTickLength, getTickLength, 150.0, "150.0");
        CNAUI_SETTER("NumberAxis tickLength NaN", setTickLength, getTickLength, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("NumberAxis tickUnit -5.0", setTickUnit, getTickUnit, -5.0, "-5.0");
        CNAUI_SETTER("NumberAxis tickUnit 0.0", setTickUnit, getTickUnit, 0.0, "0.0");
        CNAUI_SETTER("NumberAxis tickUnit 0.5", setTickUnit, getTickUnit, 0.5, "0.5");
        CNAUI_SETTER("NumberAxis tickUnit 2.0", setTickUnit, getTickUnit, 2.0, "2.0");
        CNAUI_SETTER("NumberAxis tickUnit 150.0", setTickUnit, getTickUnit, 150.0, "150.0");
        CNAUI_SETTER("NumberAxis tickUnit NaN", setTickUnit, getTickUnit, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("NumberAxis upperBound -5.0", setUpperBound, getUpperBound, -5.0, "-5.0");
        CNAUI_SETTER("NumberAxis upperBound 0.0", setUpperBound, getUpperBound, 0.0, "0.0");
        CNAUI_SETTER("NumberAxis upperBound 0.5", setUpperBound, getUpperBound, 0.5, "0.5");
        CNAUI_SETTER("NumberAxis upperBound 2.0", setUpperBound, getUpperBound, 2.0, "2.0");
        CNAUI_SETTER("NumberAxis upperBound 150.0", setUpperBound, getUpperBound, 150.0, "150.0");
        CNAUI_SETTER("NumberAxis upperBound NaN", setUpperBound, getUpperBound, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::chart::PieChart;
        CNAUI_SETTER("PieChart labelLineLength -5.0", setLabelLineLength, getLabelLineLength, -5.0, "-5.0");
        CNAUI_SETTER("PieChart labelLineLength 0.0", setLabelLineLength, getLabelLineLength, 0.0, "0.0");
        CNAUI_SETTER("PieChart labelLineLength 0.5", setLabelLineLength, getLabelLineLength, 0.5, "0.5");
        CNAUI_SETTER("PieChart labelLineLength 2.0", setLabelLineLength, getLabelLineLength, 2.0, "2.0");
        CNAUI_SETTER("PieChart labelLineLength 150.0", setLabelLineLength, getLabelLineLength, 150.0, "150.0");
        CNAUI_SETTER("PieChart labelLineLength NaN", setLabelLineLength, getLabelLineLength, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PieChart startAngle -5.0", setStartAngle, getStartAngle, -5.0, "-5.0");
        CNAUI_SETTER("PieChart startAngle 0.0", setStartAngle, getStartAngle, 0.0, "0.0");
        CNAUI_SETTER("PieChart startAngle 0.5", setStartAngle, getStartAngle, 0.5, "0.5");
        CNAUI_SETTER("PieChart startAngle 2.0", setStartAngle, getStartAngle, 2.0, "2.0");
        CNAUI_SETTER("PieChart startAngle 150.0", setStartAngle, getStartAngle, 150.0, "150.0");
        CNAUI_SETTER("PieChart startAngle NaN", setStartAngle, getStartAngle, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::Bloom;
        CNAUI_SETTER("Bloom threshold -5.0", setThreshold, getThreshold, -5.0, "-5.0");
        CNAUI_SETTER("Bloom threshold 0.0", setThreshold, getThreshold, 0.0, "0.0");
        CNAUI_SETTER("Bloom threshold 0.5", setThreshold, getThreshold, 0.5, "0.5");
        CNAUI_SETTER("Bloom threshold 2.0", setThreshold, getThreshold, 2.0, "2.0");
        CNAUI_SETTER("Bloom threshold 150.0", setThreshold, getThreshold, 150.0, "150.0");
        CNAUI_SETTER("Bloom threshold NaN", setThreshold, getThreshold, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::BoxBlur;
        CNAUI_SETTER("BoxBlur height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("BoxBlur height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("BoxBlur height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("BoxBlur height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("BoxBlur height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("BoxBlur height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("BoxBlur iterations -5", setIterations, getIterations, -5, "-5");
        CNAUI_SETTER("BoxBlur iterations 0", setIterations, getIterations, 0, "0");
        CNAUI_SETTER("BoxBlur iterations 3", setIterations, getIterations, 3, "3");
        CNAUI_SETTER("BoxBlur iterations 150", setIterations, getIterations, 150, "150");
        CNAUI_SETTER("BoxBlur width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("BoxBlur width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("BoxBlur width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("BoxBlur width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("BoxBlur width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("BoxBlur width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::ColorAdjust;
        CNAUI_SETTER("ColorAdjust brightness -5.0", setBrightness, getBrightness, -5.0, "-5.0");
        CNAUI_SETTER("ColorAdjust brightness 0.0", setBrightness, getBrightness, 0.0, "0.0");
        CNAUI_SETTER("ColorAdjust brightness 0.5", setBrightness, getBrightness, 0.5, "0.5");
        CNAUI_SETTER("ColorAdjust brightness 2.0", setBrightness, getBrightness, 2.0, "2.0");
        CNAUI_SETTER("ColorAdjust brightness 150.0", setBrightness, getBrightness, 150.0, "150.0");
        CNAUI_SETTER("ColorAdjust brightness NaN", setBrightness, getBrightness, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ColorAdjust contrast -5.0", setContrast, getContrast, -5.0, "-5.0");
        CNAUI_SETTER("ColorAdjust contrast 0.0", setContrast, getContrast, 0.0, "0.0");
        CNAUI_SETTER("ColorAdjust contrast 0.5", setContrast, getContrast, 0.5, "0.5");
        CNAUI_SETTER("ColorAdjust contrast 2.0", setContrast, getContrast, 2.0, "2.0");
        CNAUI_SETTER("ColorAdjust contrast 150.0", setContrast, getContrast, 150.0, "150.0");
        CNAUI_SETTER("ColorAdjust contrast NaN", setContrast, getContrast, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ColorAdjust hue -5.0", setHue, getHue, -5.0, "-5.0");
        CNAUI_SETTER("ColorAdjust hue 0.0", setHue, getHue, 0.0, "0.0");
        CNAUI_SETTER("ColorAdjust hue 0.5", setHue, getHue, 0.5, "0.5");
        CNAUI_SETTER("ColorAdjust hue 2.0", setHue, getHue, 2.0, "2.0");
        CNAUI_SETTER("ColorAdjust hue 150.0", setHue, getHue, 150.0, "150.0");
        CNAUI_SETTER("ColorAdjust hue NaN", setHue, getHue, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ColorAdjust saturation -5.0", setSaturation, getSaturation, -5.0, "-5.0");
        CNAUI_SETTER("ColorAdjust saturation 0.0", setSaturation, getSaturation, 0.0, "0.0");
        CNAUI_SETTER("ColorAdjust saturation 0.5", setSaturation, getSaturation, 0.5, "0.5");
        CNAUI_SETTER("ColorAdjust saturation 2.0", setSaturation, getSaturation, 2.0, "2.0");
        CNAUI_SETTER("ColorAdjust saturation 150.0", setSaturation, getSaturation, 150.0, "150.0");
        CNAUI_SETTER("ColorAdjust saturation NaN", setSaturation, getSaturation, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::ColorInput;
        CNAUI_SETTER("ColorInput height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("ColorInput height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("ColorInput height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("ColorInput height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("ColorInput height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("ColorInput height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ColorInput width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("ColorInput width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("ColorInput width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("ColorInput width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("ColorInput width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("ColorInput width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::DisplacementMap;
        CNAUI_SETTER("DisplacementMap offsetX -5.0", setOffsetX, getOffsetX, -5.0, "-5.0");
        CNAUI_SETTER("DisplacementMap offsetX 0.0", setOffsetX, getOffsetX, 0.0, "0.0");
        CNAUI_SETTER("DisplacementMap offsetX 0.5", setOffsetX, getOffsetX, 0.5, "0.5");
        CNAUI_SETTER("DisplacementMap offsetX 2.0", setOffsetX, getOffsetX, 2.0, "2.0");
        CNAUI_SETTER("DisplacementMap offsetX 150.0", setOffsetX, getOffsetX, 150.0, "150.0");
        CNAUI_SETTER("DisplacementMap offsetX NaN", setOffsetX, getOffsetX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("DisplacementMap offsetY -5.0", setOffsetY, getOffsetY, -5.0, "-5.0");
        CNAUI_SETTER("DisplacementMap offsetY 0.0", setOffsetY, getOffsetY, 0.0, "0.0");
        CNAUI_SETTER("DisplacementMap offsetY 0.5", setOffsetY, getOffsetY, 0.5, "0.5");
        CNAUI_SETTER("DisplacementMap offsetY 2.0", setOffsetY, getOffsetY, 2.0, "2.0");
        CNAUI_SETTER("DisplacementMap offsetY 150.0", setOffsetY, getOffsetY, 150.0, "150.0");
        CNAUI_SETTER("DisplacementMap offsetY NaN", setOffsetY, getOffsetY, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::DropShadow;
        CNAUI_SETTER("DropShadow height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("DropShadow height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("DropShadow height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("DropShadow height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("DropShadow height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("DropShadow height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("DropShadow offsetX -5.0", setOffsetX, getOffsetX, -5.0, "-5.0");
        CNAUI_SETTER("DropShadow offsetX 0.0", setOffsetX, getOffsetX, 0.0, "0.0");
        CNAUI_SETTER("DropShadow offsetX 0.5", setOffsetX, getOffsetX, 0.5, "0.5");
        CNAUI_SETTER("DropShadow offsetX 2.0", setOffsetX, getOffsetX, 2.0, "2.0");
        CNAUI_SETTER("DropShadow offsetX 150.0", setOffsetX, getOffsetX, 150.0, "150.0");
        CNAUI_SETTER("DropShadow offsetX NaN", setOffsetX, getOffsetX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("DropShadow offsetY -5.0", setOffsetY, getOffsetY, -5.0, "-5.0");
        CNAUI_SETTER("DropShadow offsetY 0.0", setOffsetY, getOffsetY, 0.0, "0.0");
        CNAUI_SETTER("DropShadow offsetY 0.5", setOffsetY, getOffsetY, 0.5, "0.5");
        CNAUI_SETTER("DropShadow offsetY 2.0", setOffsetY, getOffsetY, 2.0, "2.0");
        CNAUI_SETTER("DropShadow offsetY 150.0", setOffsetY, getOffsetY, 150.0, "150.0");
        CNAUI_SETTER("DropShadow offsetY NaN", setOffsetY, getOffsetY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("DropShadow radius -5.0", setRadius, getRadius, -5.0, "-5.0");
        CNAUI_SETTER("DropShadow radius 0.0", setRadius, getRadius, 0.0, "0.0");
        CNAUI_SETTER("DropShadow radius 0.5", setRadius, getRadius, 0.5, "0.5");
        CNAUI_SETTER("DropShadow radius 2.0", setRadius, getRadius, 2.0, "2.0");
        CNAUI_SETTER("DropShadow radius 150.0", setRadius, getRadius, 150.0, "150.0");
        CNAUI_SETTER("DropShadow radius NaN", setRadius, getRadius, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("DropShadow spread -5.0", setSpread, getSpread, -5.0, "-5.0");
        CNAUI_SETTER("DropShadow spread 0.0", setSpread, getSpread, 0.0, "0.0");
        CNAUI_SETTER("DropShadow spread 0.5", setSpread, getSpread, 0.5, "0.5");
        CNAUI_SETTER("DropShadow spread 2.0", setSpread, getSpread, 2.0, "2.0");
        CNAUI_SETTER("DropShadow spread 150.0", setSpread, getSpread, 150.0, "150.0");
        CNAUI_SETTER("DropShadow spread NaN", setSpread, getSpread, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("DropShadow width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("DropShadow width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("DropShadow width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("DropShadow width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("DropShadow width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("DropShadow width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::FloatMap;
        CNAUI_SETTER("FloatMap height -5", setHeight, getHeight, -5, "-5");
        CNAUI_SETTER("FloatMap height 0", setHeight, getHeight, 0, "0");
        CNAUI_SETTER("FloatMap height 3", setHeight, getHeight, 3, "3");
        CNAUI_SETTER("FloatMap height 150", setHeight, getHeight, 150, "150");
        CNAUI_SETTER("FloatMap width -5", setWidth, getWidth, -5, "-5");
        CNAUI_SETTER("FloatMap width 0", setWidth, getWidth, 0, "0");
        CNAUI_SETTER("FloatMap width 3", setWidth, getWidth, 3, "3");
        CNAUI_SETTER("FloatMap width 150", setWidth, getWidth, 150, "150");
    }
    {
        using T = cnaui::scene::effect::GaussianBlur;
        CNAUI_SETTER("GaussianBlur radius -5.0", setRadius, getRadius, -5.0, "-5.0");
        CNAUI_SETTER("GaussianBlur radius 0.0", setRadius, getRadius, 0.0, "0.0");
        CNAUI_SETTER("GaussianBlur radius 0.5", setRadius, getRadius, 0.5, "0.5");
        CNAUI_SETTER("GaussianBlur radius 2.0", setRadius, getRadius, 2.0, "2.0");
        CNAUI_SETTER("GaussianBlur radius 150.0", setRadius, getRadius, 150.0, "150.0");
        CNAUI_SETTER("GaussianBlur radius NaN", setRadius, getRadius, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::Glow;
        CNAUI_SETTER("Glow level -5.0", setLevel, getLevel, -5.0, "-5.0");
        CNAUI_SETTER("Glow level 0.0", setLevel, getLevel, 0.0, "0.0");
        CNAUI_SETTER("Glow level 0.5", setLevel, getLevel, 0.5, "0.5");
        CNAUI_SETTER("Glow level 2.0", setLevel, getLevel, 2.0, "2.0");
        CNAUI_SETTER("Glow level 150.0", setLevel, getLevel, 150.0, "150.0");
        CNAUI_SETTER("Glow level NaN", setLevel, getLevel, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::InnerShadow;
        CNAUI_SETTER("InnerShadow choke -5.0", setChoke, getChoke, -5.0, "-5.0");
        CNAUI_SETTER("InnerShadow choke 0.0", setChoke, getChoke, 0.0, "0.0");
        CNAUI_SETTER("InnerShadow choke 0.5", setChoke, getChoke, 0.5, "0.5");
        CNAUI_SETTER("InnerShadow choke 2.0", setChoke, getChoke, 2.0, "2.0");
        CNAUI_SETTER("InnerShadow choke 150.0", setChoke, getChoke, 150.0, "150.0");
        CNAUI_SETTER("InnerShadow choke NaN", setChoke, getChoke, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("InnerShadow height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("InnerShadow height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("InnerShadow height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("InnerShadow height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("InnerShadow height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("InnerShadow height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("InnerShadow offsetX -5.0", setOffsetX, getOffsetX, -5.0, "-5.0");
        CNAUI_SETTER("InnerShadow offsetX 0.0", setOffsetX, getOffsetX, 0.0, "0.0");
        CNAUI_SETTER("InnerShadow offsetX 0.5", setOffsetX, getOffsetX, 0.5, "0.5");
        CNAUI_SETTER("InnerShadow offsetX 2.0", setOffsetX, getOffsetX, 2.0, "2.0");
        CNAUI_SETTER("InnerShadow offsetX 150.0", setOffsetX, getOffsetX, 150.0, "150.0");
        CNAUI_SETTER("InnerShadow offsetX NaN", setOffsetX, getOffsetX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("InnerShadow offsetY -5.0", setOffsetY, getOffsetY, -5.0, "-5.0");
        CNAUI_SETTER("InnerShadow offsetY 0.0", setOffsetY, getOffsetY, 0.0, "0.0");
        CNAUI_SETTER("InnerShadow offsetY 0.5", setOffsetY, getOffsetY, 0.5, "0.5");
        CNAUI_SETTER("InnerShadow offsetY 2.0", setOffsetY, getOffsetY, 2.0, "2.0");
        CNAUI_SETTER("InnerShadow offsetY 150.0", setOffsetY, getOffsetY, 150.0, "150.0");
        CNAUI_SETTER("InnerShadow offsetY NaN", setOffsetY, getOffsetY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("InnerShadow radius -5.0", setRadius, getRadius, -5.0, "-5.0");
        CNAUI_SETTER("InnerShadow radius 0.0", setRadius, getRadius, 0.0, "0.0");
        CNAUI_SETTER("InnerShadow radius 0.5", setRadius, getRadius, 0.5, "0.5");
        CNAUI_SETTER("InnerShadow radius 2.0", setRadius, getRadius, 2.0, "2.0");
        CNAUI_SETTER("InnerShadow radius 150.0", setRadius, getRadius, 150.0, "150.0");
        CNAUI_SETTER("InnerShadow radius NaN", setRadius, getRadius, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("InnerShadow width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("InnerShadow width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("InnerShadow width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("InnerShadow width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("InnerShadow width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("InnerShadow width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::Lighting;
        CNAUI_SETTER("Lighting diffuseConstant -5.0", setDiffuseConstant, getDiffuseConstant, -5.0, "-5.0");
        CNAUI_SETTER("Lighting diffuseConstant 0.0", setDiffuseConstant, getDiffuseConstant, 0.0, "0.0");
        CNAUI_SETTER("Lighting diffuseConstant 0.5", setDiffuseConstant, getDiffuseConstant, 0.5, "0.5");
        CNAUI_SETTER("Lighting diffuseConstant 2.0", setDiffuseConstant, getDiffuseConstant, 2.0, "2.0");
        CNAUI_SETTER("Lighting diffuseConstant 150.0", setDiffuseConstant, getDiffuseConstant, 150.0, "150.0");
        CNAUI_SETTER("Lighting diffuseConstant NaN", setDiffuseConstant, getDiffuseConstant, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Lighting specularConstant -5.0", setSpecularConstant, getSpecularConstant, -5.0, "-5.0");
        CNAUI_SETTER("Lighting specularConstant 0.0", setSpecularConstant, getSpecularConstant, 0.0, "0.0");
        CNAUI_SETTER("Lighting specularConstant 0.5", setSpecularConstant, getSpecularConstant, 0.5, "0.5");
        CNAUI_SETTER("Lighting specularConstant 2.0", setSpecularConstant, getSpecularConstant, 2.0, "2.0");
        CNAUI_SETTER("Lighting specularConstant 150.0", setSpecularConstant, getSpecularConstant, 150.0, "150.0");
        CNAUI_SETTER("Lighting specularConstant NaN", setSpecularConstant, getSpecularConstant, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Lighting specularExponent -5.0", setSpecularExponent, getSpecularExponent, -5.0, "-5.0");
        CNAUI_SETTER("Lighting specularExponent 0.0", setSpecularExponent, getSpecularExponent, 0.0, "0.0");
        CNAUI_SETTER("Lighting specularExponent 0.5", setSpecularExponent, getSpecularExponent, 0.5, "0.5");
        CNAUI_SETTER("Lighting specularExponent 2.0", setSpecularExponent, getSpecularExponent, 2.0, "2.0");
        CNAUI_SETTER("Lighting specularExponent 150.0", setSpecularExponent, getSpecularExponent, 150.0, "150.0");
        CNAUI_SETTER("Lighting specularExponent NaN", setSpecularExponent, getSpecularExponent, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Lighting surfaceScale -5.0", setSurfaceScale, getSurfaceScale, -5.0, "-5.0");
        CNAUI_SETTER("Lighting surfaceScale 0.0", setSurfaceScale, getSurfaceScale, 0.0, "0.0");
        CNAUI_SETTER("Lighting surfaceScale 0.5", setSurfaceScale, getSurfaceScale, 0.5, "0.5");
        CNAUI_SETTER("Lighting surfaceScale 2.0", setSurfaceScale, getSurfaceScale, 2.0, "2.0");
        CNAUI_SETTER("Lighting surfaceScale 150.0", setSurfaceScale, getSurfaceScale, 150.0, "150.0");
        CNAUI_SETTER("Lighting surfaceScale NaN", setSurfaceScale, getSurfaceScale, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::MotionBlur;
        CNAUI_SETTER("MotionBlur angle -5.0", setAngle, getAngle, -5.0, "-5.0");
        CNAUI_SETTER("MotionBlur angle 0.0", setAngle, getAngle, 0.0, "0.0");
        CNAUI_SETTER("MotionBlur angle 0.5", setAngle, getAngle, 0.5, "0.5");
        CNAUI_SETTER("MotionBlur angle 2.0", setAngle, getAngle, 2.0, "2.0");
        CNAUI_SETTER("MotionBlur angle 150.0", setAngle, getAngle, 150.0, "150.0");
        CNAUI_SETTER("MotionBlur angle NaN", setAngle, getAngle, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("MotionBlur radius -5.0", setRadius, getRadius, -5.0, "-5.0");
        CNAUI_SETTER("MotionBlur radius 0.0", setRadius, getRadius, 0.0, "0.0");
        CNAUI_SETTER("MotionBlur radius 0.5", setRadius, getRadius, 0.5, "0.5");
        CNAUI_SETTER("MotionBlur radius 2.0", setRadius, getRadius, 2.0, "2.0");
        CNAUI_SETTER("MotionBlur radius 150.0", setRadius, getRadius, 150.0, "150.0");
        CNAUI_SETTER("MotionBlur radius NaN", setRadius, getRadius, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::PerspectiveTransform;
        CNAUI_SETTER("PerspectiveTransform llx -5.0", setLlx, getLlx, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform llx 0.0", setLlx, getLlx, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform llx 0.5", setLlx, getLlx, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform llx 2.0", setLlx, getLlx, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform llx 150.0", setLlx, getLlx, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform llx NaN", setLlx, getLlx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PerspectiveTransform lly -5.0", setLly, getLly, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform lly 0.0", setLly, getLly, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform lly 0.5", setLly, getLly, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform lly 2.0", setLly, getLly, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform lly 150.0", setLly, getLly, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform lly NaN", setLly, getLly, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PerspectiveTransform lrx -5.0", setLrx, getLrx, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform lrx 0.0", setLrx, getLrx, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform lrx 0.5", setLrx, getLrx, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform lrx 2.0", setLrx, getLrx, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform lrx 150.0", setLrx, getLrx, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform lrx NaN", setLrx, getLrx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PerspectiveTransform lry -5.0", setLry, getLry, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform lry 0.0", setLry, getLry, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform lry 0.5", setLry, getLry, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform lry 2.0", setLry, getLry, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform lry 150.0", setLry, getLry, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform lry NaN", setLry, getLry, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PerspectiveTransform ulx -5.0", setUlx, getUlx, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform ulx 0.0", setUlx, getUlx, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform ulx 0.5", setUlx, getUlx, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform ulx 2.0", setUlx, getUlx, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform ulx 150.0", setUlx, getUlx, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform ulx NaN", setUlx, getUlx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PerspectiveTransform uly -5.0", setUly, getUly, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform uly 0.0", setUly, getUly, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform uly 0.5", setUly, getUly, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform uly 2.0", setUly, getUly, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform uly 150.0", setUly, getUly, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform uly NaN", setUly, getUly, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PerspectiveTransform urx -5.0", setUrx, getUrx, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform urx 0.0", setUrx, getUrx, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform urx 0.5", setUrx, getUrx, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform urx 2.0", setUrx, getUrx, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform urx 150.0", setUrx, getUrx, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform urx NaN", setUrx, getUrx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PerspectiveTransform ury -5.0", setUry, getUry, -5.0, "-5.0");
        CNAUI_SETTER("PerspectiveTransform ury 0.0", setUry, getUry, 0.0, "0.0");
        CNAUI_SETTER("PerspectiveTransform ury 0.5", setUry, getUry, 0.5, "0.5");
        CNAUI_SETTER("PerspectiveTransform ury 2.0", setUry, getUry, 2.0, "2.0");
        CNAUI_SETTER("PerspectiveTransform ury 150.0", setUry, getUry, 150.0, "150.0");
        CNAUI_SETTER("PerspectiveTransform ury NaN", setUry, getUry, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::Reflection;
        CNAUI_SETTER("Reflection bottomOpacity -5.0", setBottomOpacity, getBottomOpacity, -5.0, "-5.0");
        CNAUI_SETTER("Reflection bottomOpacity 0.0", setBottomOpacity, getBottomOpacity, 0.0, "0.0");
        CNAUI_SETTER("Reflection bottomOpacity 0.5", setBottomOpacity, getBottomOpacity, 0.5, "0.5");
        CNAUI_SETTER("Reflection bottomOpacity 2.0", setBottomOpacity, getBottomOpacity, 2.0, "2.0");
        CNAUI_SETTER("Reflection bottomOpacity 150.0", setBottomOpacity, getBottomOpacity, 150.0, "150.0");
        CNAUI_SETTER("Reflection bottomOpacity NaN", setBottomOpacity, getBottomOpacity, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Reflection fraction -5.0", setFraction, getFraction, -5.0, "-5.0");
        CNAUI_SETTER("Reflection fraction 0.0", setFraction, getFraction, 0.0, "0.0");
        CNAUI_SETTER("Reflection fraction 0.5", setFraction, getFraction, 0.5, "0.5");
        CNAUI_SETTER("Reflection fraction 2.0", setFraction, getFraction, 2.0, "2.0");
        CNAUI_SETTER("Reflection fraction 150.0", setFraction, getFraction, 150.0, "150.0");
        CNAUI_SETTER("Reflection fraction NaN", setFraction, getFraction, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Reflection topOffset -5.0", setTopOffset, getTopOffset, -5.0, "-5.0");
        CNAUI_SETTER("Reflection topOffset 0.0", setTopOffset, getTopOffset, 0.0, "0.0");
        CNAUI_SETTER("Reflection topOffset 0.5", setTopOffset, getTopOffset, 0.5, "0.5");
        CNAUI_SETTER("Reflection topOffset 2.0", setTopOffset, getTopOffset, 2.0, "2.0");
        CNAUI_SETTER("Reflection topOffset 150.0", setTopOffset, getTopOffset, 150.0, "150.0");
        CNAUI_SETTER("Reflection topOffset NaN", setTopOffset, getTopOffset, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Reflection topOpacity -5.0", setTopOpacity, getTopOpacity, -5.0, "-5.0");
        CNAUI_SETTER("Reflection topOpacity 0.0", setTopOpacity, getTopOpacity, 0.0, "0.0");
        CNAUI_SETTER("Reflection topOpacity 0.5", setTopOpacity, getTopOpacity, 0.5, "0.5");
        CNAUI_SETTER("Reflection topOpacity 2.0", setTopOpacity, getTopOpacity, 2.0, "2.0");
        CNAUI_SETTER("Reflection topOpacity 150.0", setTopOpacity, getTopOpacity, 150.0, "150.0");
        CNAUI_SETTER("Reflection topOpacity NaN", setTopOpacity, getTopOpacity, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::SepiaTone;
        CNAUI_SETTER("SepiaTone level -5.0", setLevel, getLevel, -5.0, "-5.0");
        CNAUI_SETTER("SepiaTone level 0.0", setLevel, getLevel, 0.0, "0.0");
        CNAUI_SETTER("SepiaTone level 0.5", setLevel, getLevel, 0.5, "0.5");
        CNAUI_SETTER("SepiaTone level 2.0", setLevel, getLevel, 2.0, "2.0");
        CNAUI_SETTER("SepiaTone level 150.0", setLevel, getLevel, 150.0, "150.0");
        CNAUI_SETTER("SepiaTone level NaN", setLevel, getLevel, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::effect::Shadow;
        CNAUI_SETTER("Shadow height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("Shadow height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("Shadow height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("Shadow height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("Shadow height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("Shadow height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Shadow radius -5.0", setRadius, getRadius, -5.0, "-5.0");
        CNAUI_SETTER("Shadow radius 0.0", setRadius, getRadius, 0.0, "0.0");
        CNAUI_SETTER("Shadow radius 0.5", setRadius, getRadius, 0.5, "0.5");
        CNAUI_SETTER("Shadow radius 2.0", setRadius, getRadius, 2.0, "2.0");
        CNAUI_SETTER("Shadow radius 150.0", setRadius, getRadius, 150.0, "150.0");
        CNAUI_SETTER("Shadow radius NaN", setRadius, getRadius, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Shadow width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("Shadow width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("Shadow width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("Shadow width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("Shadow width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("Shadow width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::image::ImageView;
        CNAUI_SETTER("ImageView fitHeight -5.0", setFitHeight, getFitHeight, -5.0, "-5.0");
        CNAUI_SETTER("ImageView fitHeight 0.0", setFitHeight, getFitHeight, 0.0, "0.0");
        CNAUI_SETTER("ImageView fitHeight 0.5", setFitHeight, getFitHeight, 0.5, "0.5");
        CNAUI_SETTER("ImageView fitHeight 2.0", setFitHeight, getFitHeight, 2.0, "2.0");
        CNAUI_SETTER("ImageView fitHeight 150.0", setFitHeight, getFitHeight, 150.0, "150.0");
        CNAUI_SETTER("ImageView fitHeight NaN", setFitHeight, getFitHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ImageView fitWidth -5.0", setFitWidth, getFitWidth, -5.0, "-5.0");
        CNAUI_SETTER("ImageView fitWidth 0.0", setFitWidth, getFitWidth, 0.0, "0.0");
        CNAUI_SETTER("ImageView fitWidth 0.5", setFitWidth, getFitWidth, 0.5, "0.5");
        CNAUI_SETTER("ImageView fitWidth 2.0", setFitWidth, getFitWidth, 2.0, "2.0");
        CNAUI_SETTER("ImageView fitWidth 150.0", setFitWidth, getFitWidth, 150.0, "150.0");
        CNAUI_SETTER("ImageView fitWidth NaN", setFitWidth, getFitWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::ColumnConstraints;
        CNAUI_SETTER("ColumnConstraints percentWidth -5.0", setPercentWidth, getPercentWidth, -5.0, "-5.0");
        CNAUI_SETTER("ColumnConstraints percentWidth 0.0", setPercentWidth, getPercentWidth, 0.0, "0.0");
        CNAUI_SETTER("ColumnConstraints percentWidth 0.5", setPercentWidth, getPercentWidth, 0.5, "0.5");
        CNAUI_SETTER("ColumnConstraints percentWidth 2.0", setPercentWidth, getPercentWidth, 2.0, "2.0");
        CNAUI_SETTER("ColumnConstraints percentWidth 150.0", setPercentWidth, getPercentWidth, 150.0, "150.0");
        CNAUI_SETTER("ColumnConstraints percentWidth NaN", setPercentWidth, getPercentWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::FlowPane;
        CNAUI_SETTER("FlowPane hgap -5.0", setHgap, getHgap, -5.0, "-5.0");
        CNAUI_SETTER("FlowPane hgap 0.0", setHgap, getHgap, 0.0, "0.0");
        CNAUI_SETTER("FlowPane hgap 0.5", setHgap, getHgap, 0.5, "0.5");
        CNAUI_SETTER("FlowPane hgap 2.0", setHgap, getHgap, 2.0, "2.0");
        CNAUI_SETTER("FlowPane hgap 150.0", setHgap, getHgap, 150.0, "150.0");
        CNAUI_SETTER("FlowPane hgap NaN", setHgap, getHgap, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("FlowPane prefWrapLength -5.0", setPrefWrapLength, getPrefWrapLength, -5.0, "-5.0");
        CNAUI_SETTER("FlowPane prefWrapLength 0.0", setPrefWrapLength, getPrefWrapLength, 0.0, "0.0");
        CNAUI_SETTER("FlowPane prefWrapLength 0.5", setPrefWrapLength, getPrefWrapLength, 0.5, "0.5");
        CNAUI_SETTER("FlowPane prefWrapLength 2.0", setPrefWrapLength, getPrefWrapLength, 2.0, "2.0");
        CNAUI_SETTER("FlowPane prefWrapLength 150.0", setPrefWrapLength, getPrefWrapLength, 150.0, "150.0");
        CNAUI_SETTER("FlowPane prefWrapLength NaN", setPrefWrapLength, getPrefWrapLength, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("FlowPane vgap -5.0", setVgap, getVgap, -5.0, "-5.0");
        CNAUI_SETTER("FlowPane vgap 0.0", setVgap, getVgap, 0.0, "0.0");
        CNAUI_SETTER("FlowPane vgap 0.5", setVgap, getVgap, 0.5, "0.5");
        CNAUI_SETTER("FlowPane vgap 2.0", setVgap, getVgap, 2.0, "2.0");
        CNAUI_SETTER("FlowPane vgap 150.0", setVgap, getVgap, 150.0, "150.0");
        CNAUI_SETTER("FlowPane vgap NaN", setVgap, getVgap, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::GridPane;
        CNAUI_SETTER("GridPane hgap -5.0", setHgap, getHgap, -5.0, "-5.0");
        CNAUI_SETTER("GridPane hgap 0.0", setHgap, getHgap, 0.0, "0.0");
        CNAUI_SETTER("GridPane hgap 0.5", setHgap, getHgap, 0.5, "0.5");
        CNAUI_SETTER("GridPane hgap 2.0", setHgap, getHgap, 2.0, "2.0");
        CNAUI_SETTER("GridPane hgap 150.0", setHgap, getHgap, 150.0, "150.0");
        CNAUI_SETTER("GridPane hgap NaN", setHgap, getHgap, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("GridPane vgap -5.0", setVgap, getVgap, -5.0, "-5.0");
        CNAUI_SETTER("GridPane vgap 0.0", setVgap, getVgap, 0.0, "0.0");
        CNAUI_SETTER("GridPane vgap 0.5", setVgap, getVgap, 0.5, "0.5");
        CNAUI_SETTER("GridPane vgap 2.0", setVgap, getVgap, 2.0, "2.0");
        CNAUI_SETTER("GridPane vgap 150.0", setVgap, getVgap, 150.0, "150.0");
        CNAUI_SETTER("GridPane vgap NaN", setVgap, getVgap, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::HBox;
        CNAUI_SETTER("HBox spacing -5.0", setSpacing, getSpacing, -5.0, "-5.0");
        CNAUI_SETTER("HBox spacing 0.0", setSpacing, getSpacing, 0.0, "0.0");
        CNAUI_SETTER("HBox spacing 0.5", setSpacing, getSpacing, 0.5, "0.5");
        CNAUI_SETTER("HBox spacing 2.0", setSpacing, getSpacing, 2.0, "2.0");
        CNAUI_SETTER("HBox spacing 150.0", setSpacing, getSpacing, 150.0, "150.0");
        CNAUI_SETTER("HBox spacing NaN", setSpacing, getSpacing, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::Pane;
        CNAUI_SETTER("Pane layoutX -5.0", setLayoutX, getLayoutX, -5.0, "-5.0");
        CNAUI_SETTER("Pane layoutX 0.0", setLayoutX, getLayoutX, 0.0, "0.0");
        CNAUI_SETTER("Pane layoutX 0.5", setLayoutX, getLayoutX, 0.5, "0.5");
        CNAUI_SETTER("Pane layoutX 2.0", setLayoutX, getLayoutX, 2.0, "2.0");
        CNAUI_SETTER("Pane layoutX 150.0", setLayoutX, getLayoutX, 150.0, "150.0");
        CNAUI_SETTER("Pane layoutX NaN", setLayoutX, getLayoutX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane layoutY -5.0", setLayoutY, getLayoutY, -5.0, "-5.0");
        CNAUI_SETTER("Pane layoutY 0.0", setLayoutY, getLayoutY, 0.0, "0.0");
        CNAUI_SETTER("Pane layoutY 0.5", setLayoutY, getLayoutY, 0.5, "0.5");
        CNAUI_SETTER("Pane layoutY 2.0", setLayoutY, getLayoutY, 2.0, "2.0");
        CNAUI_SETTER("Pane layoutY 150.0", setLayoutY, getLayoutY, 150.0, "150.0");
        CNAUI_SETTER("Pane layoutY NaN", setLayoutY, getLayoutY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane maxHeight -5.0", setMaxHeight, getMaxHeight, -5.0, "-5.0");
        CNAUI_SETTER("Pane maxHeight 0.0", setMaxHeight, getMaxHeight, 0.0, "0.0");
        CNAUI_SETTER("Pane maxHeight 0.5", setMaxHeight, getMaxHeight, 0.5, "0.5");
        CNAUI_SETTER("Pane maxHeight 2.0", setMaxHeight, getMaxHeight, 2.0, "2.0");
        CNAUI_SETTER("Pane maxHeight 150.0", setMaxHeight, getMaxHeight, 150.0, "150.0");
        CNAUI_SETTER("Pane maxHeight NaN", setMaxHeight, getMaxHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane maxWidth -5.0", setMaxWidth, getMaxWidth, -5.0, "-5.0");
        CNAUI_SETTER("Pane maxWidth 0.0", setMaxWidth, getMaxWidth, 0.0, "0.0");
        CNAUI_SETTER("Pane maxWidth 0.5", setMaxWidth, getMaxWidth, 0.5, "0.5");
        CNAUI_SETTER("Pane maxWidth 2.0", setMaxWidth, getMaxWidth, 2.0, "2.0");
        CNAUI_SETTER("Pane maxWidth 150.0", setMaxWidth, getMaxWidth, 150.0, "150.0");
        CNAUI_SETTER("Pane maxWidth NaN", setMaxWidth, getMaxWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane minHeight -5.0", setMinHeight, getMinHeight, -5.0, "-5.0");
        CNAUI_SETTER("Pane minHeight 0.0", setMinHeight, getMinHeight, 0.0, "0.0");
        CNAUI_SETTER("Pane minHeight 0.5", setMinHeight, getMinHeight, 0.5, "0.5");
        CNAUI_SETTER("Pane minHeight 2.0", setMinHeight, getMinHeight, 2.0, "2.0");
        CNAUI_SETTER("Pane minHeight 150.0", setMinHeight, getMinHeight, 150.0, "150.0");
        CNAUI_SETTER("Pane minHeight NaN", setMinHeight, getMinHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane minWidth -5.0", setMinWidth, getMinWidth, -5.0, "-5.0");
        CNAUI_SETTER("Pane minWidth 0.0", setMinWidth, getMinWidth, 0.0, "0.0");
        CNAUI_SETTER("Pane minWidth 0.5", setMinWidth, getMinWidth, 0.5, "0.5");
        CNAUI_SETTER("Pane minWidth 2.0", setMinWidth, getMinWidth, 2.0, "2.0");
        CNAUI_SETTER("Pane minWidth 150.0", setMinWidth, getMinWidth, 150.0, "150.0");
        CNAUI_SETTER("Pane minWidth NaN", setMinWidth, getMinWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane opacity -5.0", setOpacity, getOpacity, -5.0, "-5.0");
        CNAUI_SETTER("Pane opacity 0.0", setOpacity, getOpacity, 0.0, "0.0");
        CNAUI_SETTER("Pane opacity 0.5", setOpacity, getOpacity, 0.5, "0.5");
        CNAUI_SETTER("Pane opacity 2.0", setOpacity, getOpacity, 2.0, "2.0");
        CNAUI_SETTER("Pane opacity 150.0", setOpacity, getOpacity, 150.0, "150.0");
        CNAUI_SETTER("Pane opacity NaN", setOpacity, getOpacity, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane prefHeight -5.0", setPrefHeight, getPrefHeight, -5.0, "-5.0");
        CNAUI_SETTER("Pane prefHeight 0.0", setPrefHeight, getPrefHeight, 0.0, "0.0");
        CNAUI_SETTER("Pane prefHeight 0.5", setPrefHeight, getPrefHeight, 0.5, "0.5");
        CNAUI_SETTER("Pane prefHeight 2.0", setPrefHeight, getPrefHeight, 2.0, "2.0");
        CNAUI_SETTER("Pane prefHeight 150.0", setPrefHeight, getPrefHeight, 150.0, "150.0");
        CNAUI_SETTER("Pane prefHeight NaN", setPrefHeight, getPrefHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane prefWidth -5.0", setPrefWidth, getPrefWidth, -5.0, "-5.0");
        CNAUI_SETTER("Pane prefWidth 0.0", setPrefWidth, getPrefWidth, 0.0, "0.0");
        CNAUI_SETTER("Pane prefWidth 0.5", setPrefWidth, getPrefWidth, 0.5, "0.5");
        CNAUI_SETTER("Pane prefWidth 2.0", setPrefWidth, getPrefWidth, 2.0, "2.0");
        CNAUI_SETTER("Pane prefWidth 150.0", setPrefWidth, getPrefWidth, 150.0, "150.0");
        CNAUI_SETTER("Pane prefWidth NaN", setPrefWidth, getPrefWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane rotate -5.0", setRotate, getRotate, -5.0, "-5.0");
        CNAUI_SETTER("Pane rotate 0.0", setRotate, getRotate, 0.0, "0.0");
        CNAUI_SETTER("Pane rotate 0.5", setRotate, getRotate, 0.5, "0.5");
        CNAUI_SETTER("Pane rotate 2.0", setRotate, getRotate, 2.0, "2.0");
        CNAUI_SETTER("Pane rotate 150.0", setRotate, getRotate, 150.0, "150.0");
        CNAUI_SETTER("Pane rotate NaN", setRotate, getRotate, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane scaleX -5.0", setScaleX, getScaleX, -5.0, "-5.0");
        CNAUI_SETTER("Pane scaleX 0.0", setScaleX, getScaleX, 0.0, "0.0");
        CNAUI_SETTER("Pane scaleX 0.5", setScaleX, getScaleX, 0.5, "0.5");
        CNAUI_SETTER("Pane scaleX 2.0", setScaleX, getScaleX, 2.0, "2.0");
        CNAUI_SETTER("Pane scaleX 150.0", setScaleX, getScaleX, 150.0, "150.0");
        CNAUI_SETTER("Pane scaleX NaN", setScaleX, getScaleX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane scaleY -5.0", setScaleY, getScaleY, -5.0, "-5.0");
        CNAUI_SETTER("Pane scaleY 0.0", setScaleY, getScaleY, 0.0, "0.0");
        CNAUI_SETTER("Pane scaleY 0.5", setScaleY, getScaleY, 0.5, "0.5");
        CNAUI_SETTER("Pane scaleY 2.0", setScaleY, getScaleY, 2.0, "2.0");
        CNAUI_SETTER("Pane scaleY 150.0", setScaleY, getScaleY, 150.0, "150.0");
        CNAUI_SETTER("Pane scaleY NaN", setScaleY, getScaleY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane scaleZ -5.0", setScaleZ, getScaleZ, -5.0, "-5.0");
        CNAUI_SETTER("Pane scaleZ 0.0", setScaleZ, getScaleZ, 0.0, "0.0");
        CNAUI_SETTER("Pane scaleZ 0.5", setScaleZ, getScaleZ, 0.5, "0.5");
        CNAUI_SETTER("Pane scaleZ 2.0", setScaleZ, getScaleZ, 2.0, "2.0");
        CNAUI_SETTER("Pane scaleZ 150.0", setScaleZ, getScaleZ, 150.0, "150.0");
        CNAUI_SETTER("Pane scaleZ NaN", setScaleZ, getScaleZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane translateX -5.0", setTranslateX, getTranslateX, -5.0, "-5.0");
        CNAUI_SETTER("Pane translateX 0.0", setTranslateX, getTranslateX, 0.0, "0.0");
        CNAUI_SETTER("Pane translateX 0.5", setTranslateX, getTranslateX, 0.5, "0.5");
        CNAUI_SETTER("Pane translateX 2.0", setTranslateX, getTranslateX, 2.0, "2.0");
        CNAUI_SETTER("Pane translateX 150.0", setTranslateX, getTranslateX, 150.0, "150.0");
        CNAUI_SETTER("Pane translateX NaN", setTranslateX, getTranslateX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane translateY -5.0", setTranslateY, getTranslateY, -5.0, "-5.0");
        CNAUI_SETTER("Pane translateY 0.0", setTranslateY, getTranslateY, 0.0, "0.0");
        CNAUI_SETTER("Pane translateY 0.5", setTranslateY, getTranslateY, 0.5, "0.5");
        CNAUI_SETTER("Pane translateY 2.0", setTranslateY, getTranslateY, 2.0, "2.0");
        CNAUI_SETTER("Pane translateY 150.0", setTranslateY, getTranslateY, 150.0, "150.0");
        CNAUI_SETTER("Pane translateY NaN", setTranslateY, getTranslateY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane translateZ -5.0", setTranslateZ, getTranslateZ, -5.0, "-5.0");
        CNAUI_SETTER("Pane translateZ 0.0", setTranslateZ, getTranslateZ, 0.0, "0.0");
        CNAUI_SETTER("Pane translateZ 0.5", setTranslateZ, getTranslateZ, 0.5, "0.5");
        CNAUI_SETTER("Pane translateZ 2.0", setTranslateZ, getTranslateZ, 2.0, "2.0");
        CNAUI_SETTER("Pane translateZ 150.0", setTranslateZ, getTranslateZ, 150.0, "150.0");
        CNAUI_SETTER("Pane translateZ NaN", setTranslateZ, getTranslateZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Pane viewOrder -5.0", setViewOrder, getViewOrder, -5.0, "-5.0");
        CNAUI_SETTER("Pane viewOrder 0.0", setViewOrder, getViewOrder, 0.0, "0.0");
        CNAUI_SETTER("Pane viewOrder 0.5", setViewOrder, getViewOrder, 0.5, "0.5");
        CNAUI_SETTER("Pane viewOrder 2.0", setViewOrder, getViewOrder, 2.0, "2.0");
        CNAUI_SETTER("Pane viewOrder 150.0", setViewOrder, getViewOrder, 150.0, "150.0");
        CNAUI_SETTER("Pane viewOrder NaN", setViewOrder, getViewOrder, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::RowConstraints;
        CNAUI_SETTER("RowConstraints percentHeight -5.0", setPercentHeight, getPercentHeight, -5.0, "-5.0");
        CNAUI_SETTER("RowConstraints percentHeight 0.0", setPercentHeight, getPercentHeight, 0.0, "0.0");
        CNAUI_SETTER("RowConstraints percentHeight 0.5", setPercentHeight, getPercentHeight, 0.5, "0.5");
        CNAUI_SETTER("RowConstraints percentHeight 2.0", setPercentHeight, getPercentHeight, 2.0, "2.0");
        CNAUI_SETTER("RowConstraints percentHeight 150.0", setPercentHeight, getPercentHeight, 150.0, "150.0");
        CNAUI_SETTER("RowConstraints percentHeight NaN", setPercentHeight, getPercentHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::TilePane;
        CNAUI_SETTER("TilePane hgap -5.0", setHgap, getHgap, -5.0, "-5.0");
        CNAUI_SETTER("TilePane hgap 0.0", setHgap, getHgap, 0.0, "0.0");
        CNAUI_SETTER("TilePane hgap 0.5", setHgap, getHgap, 0.5, "0.5");
        CNAUI_SETTER("TilePane hgap 2.0", setHgap, getHgap, 2.0, "2.0");
        CNAUI_SETTER("TilePane hgap 150.0", setHgap, getHgap, 150.0, "150.0");
        CNAUI_SETTER("TilePane hgap NaN", setHgap, getHgap, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TilePane prefColumns -5", setPrefColumns, getPrefColumns, -5, "-5");
        CNAUI_SETTER("TilePane prefColumns 0", setPrefColumns, getPrefColumns, 0, "0");
        CNAUI_SETTER("TilePane prefColumns 3", setPrefColumns, getPrefColumns, 3, "3");
        CNAUI_SETTER("TilePane prefColumns 150", setPrefColumns, getPrefColumns, 150, "150");
        CNAUI_SETTER("TilePane prefRows -5", setPrefRows, getPrefRows, -5, "-5");
        CNAUI_SETTER("TilePane prefRows 0", setPrefRows, getPrefRows, 0, "0");
        CNAUI_SETTER("TilePane prefRows 3", setPrefRows, getPrefRows, 3, "3");
        CNAUI_SETTER("TilePane prefRows 150", setPrefRows, getPrefRows, 150, "150");
        CNAUI_SETTER("TilePane prefTileHeight -5.0", setPrefTileHeight, getPrefTileHeight, -5.0, "-5.0");
        CNAUI_SETTER("TilePane prefTileHeight 0.0", setPrefTileHeight, getPrefTileHeight, 0.0, "0.0");
        CNAUI_SETTER("TilePane prefTileHeight 0.5", setPrefTileHeight, getPrefTileHeight, 0.5, "0.5");
        CNAUI_SETTER("TilePane prefTileHeight 2.0", setPrefTileHeight, getPrefTileHeight, 2.0, "2.0");
        CNAUI_SETTER("TilePane prefTileHeight 150.0", setPrefTileHeight, getPrefTileHeight, 150.0, "150.0");
        CNAUI_SETTER("TilePane prefTileHeight NaN", setPrefTileHeight, getPrefTileHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TilePane prefTileWidth -5.0", setPrefTileWidth, getPrefTileWidth, -5.0, "-5.0");
        CNAUI_SETTER("TilePane prefTileWidth 0.0", setPrefTileWidth, getPrefTileWidth, 0.0, "0.0");
        CNAUI_SETTER("TilePane prefTileWidth 0.5", setPrefTileWidth, getPrefTileWidth, 0.5, "0.5");
        CNAUI_SETTER("TilePane prefTileWidth 2.0", setPrefTileWidth, getPrefTileWidth, 2.0, "2.0");
        CNAUI_SETTER("TilePane prefTileWidth 150.0", setPrefTileWidth, getPrefTileWidth, 150.0, "150.0");
        CNAUI_SETTER("TilePane prefTileWidth NaN", setPrefTileWidth, getPrefTileWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TilePane vgap -5.0", setVgap, getVgap, -5.0, "-5.0");
        CNAUI_SETTER("TilePane vgap 0.0", setVgap, getVgap, 0.0, "0.0");
        CNAUI_SETTER("TilePane vgap 0.5", setVgap, getVgap, 0.5, "0.5");
        CNAUI_SETTER("TilePane vgap 2.0", setVgap, getVgap, 2.0, "2.0");
        CNAUI_SETTER("TilePane vgap 150.0", setVgap, getVgap, 150.0, "150.0");
        CNAUI_SETTER("TilePane vgap NaN", setVgap, getVgap, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::layout::VBox;
        CNAUI_SETTER("VBox spacing -5.0", setSpacing, getSpacing, -5.0, "-5.0");
        CNAUI_SETTER("VBox spacing 0.0", setSpacing, getSpacing, 0.0, "0.0");
        CNAUI_SETTER("VBox spacing 0.5", setSpacing, getSpacing, 0.5, "0.5");
        CNAUI_SETTER("VBox spacing 2.0", setSpacing, getSpacing, 2.0, "2.0");
        CNAUI_SETTER("VBox spacing 150.0", setSpacing, getSpacing, 150.0, "150.0");
        CNAUI_SETTER("VBox spacing NaN", setSpacing, getSpacing, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::text::Text;
        CNAUI_SETTER("Text caretPosition -5", setCaretPosition, getCaretPosition, -5, "-5");
        CNAUI_SETTER("Text caretPosition 0", setCaretPosition, getCaretPosition, 0, "0");
        CNAUI_SETTER("Text caretPosition 3", setCaretPosition, getCaretPosition, 3, "3");
        CNAUI_SETTER("Text caretPosition 150", setCaretPosition, getCaretPosition, 150, "150");
        CNAUI_SETTER("Text layoutX -5.0", setLayoutX, getLayoutX, -5.0, "-5.0");
        CNAUI_SETTER("Text layoutX 0.0", setLayoutX, getLayoutX, 0.0, "0.0");
        CNAUI_SETTER("Text layoutX 0.5", setLayoutX, getLayoutX, 0.5, "0.5");
        CNAUI_SETTER("Text layoutX 2.0", setLayoutX, getLayoutX, 2.0, "2.0");
        CNAUI_SETTER("Text layoutX 150.0", setLayoutX, getLayoutX, 150.0, "150.0");
        CNAUI_SETTER("Text layoutX NaN", setLayoutX, getLayoutX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text layoutY -5.0", setLayoutY, getLayoutY, -5.0, "-5.0");
        CNAUI_SETTER("Text layoutY 0.0", setLayoutY, getLayoutY, 0.0, "0.0");
        CNAUI_SETTER("Text layoutY 0.5", setLayoutY, getLayoutY, 0.5, "0.5");
        CNAUI_SETTER("Text layoutY 2.0", setLayoutY, getLayoutY, 2.0, "2.0");
        CNAUI_SETTER("Text layoutY 150.0", setLayoutY, getLayoutY, 150.0, "150.0");
        CNAUI_SETTER("Text layoutY NaN", setLayoutY, getLayoutY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text lineSpacing -5.0", setLineSpacing, getLineSpacing, -5.0, "-5.0");
        CNAUI_SETTER("Text lineSpacing 0.0", setLineSpacing, getLineSpacing, 0.0, "0.0");
        CNAUI_SETTER("Text lineSpacing 0.5", setLineSpacing, getLineSpacing, 0.5, "0.5");
        CNAUI_SETTER("Text lineSpacing 2.0", setLineSpacing, getLineSpacing, 2.0, "2.0");
        CNAUI_SETTER("Text lineSpacing 150.0", setLineSpacing, getLineSpacing, 150.0, "150.0");
        CNAUI_SETTER("Text lineSpacing NaN", setLineSpacing, getLineSpacing, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text opacity -5.0", setOpacity, getOpacity, -5.0, "-5.0");
        CNAUI_SETTER("Text opacity 0.0", setOpacity, getOpacity, 0.0, "0.0");
        CNAUI_SETTER("Text opacity 0.5", setOpacity, getOpacity, 0.5, "0.5");
        CNAUI_SETTER("Text opacity 2.0", setOpacity, getOpacity, 2.0, "2.0");
        CNAUI_SETTER("Text opacity 150.0", setOpacity, getOpacity, 150.0, "150.0");
        CNAUI_SETTER("Text opacity NaN", setOpacity, getOpacity, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text rotate -5.0", setRotate, getRotate, -5.0, "-5.0");
        CNAUI_SETTER("Text rotate 0.0", setRotate, getRotate, 0.0, "0.0");
        CNAUI_SETTER("Text rotate 0.5", setRotate, getRotate, 0.5, "0.5");
        CNAUI_SETTER("Text rotate 2.0", setRotate, getRotate, 2.0, "2.0");
        CNAUI_SETTER("Text rotate 150.0", setRotate, getRotate, 150.0, "150.0");
        CNAUI_SETTER("Text rotate NaN", setRotate, getRotate, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text scaleX -5.0", setScaleX, getScaleX, -5.0, "-5.0");
        CNAUI_SETTER("Text scaleX 0.0", setScaleX, getScaleX, 0.0, "0.0");
        CNAUI_SETTER("Text scaleX 0.5", setScaleX, getScaleX, 0.5, "0.5");
        CNAUI_SETTER("Text scaleX 2.0", setScaleX, getScaleX, 2.0, "2.0");
        CNAUI_SETTER("Text scaleX 150.0", setScaleX, getScaleX, 150.0, "150.0");
        CNAUI_SETTER("Text scaleX NaN", setScaleX, getScaleX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text scaleY -5.0", setScaleY, getScaleY, -5.0, "-5.0");
        CNAUI_SETTER("Text scaleY 0.0", setScaleY, getScaleY, 0.0, "0.0");
        CNAUI_SETTER("Text scaleY 0.5", setScaleY, getScaleY, 0.5, "0.5");
        CNAUI_SETTER("Text scaleY 2.0", setScaleY, getScaleY, 2.0, "2.0");
        CNAUI_SETTER("Text scaleY 150.0", setScaleY, getScaleY, 150.0, "150.0");
        CNAUI_SETTER("Text scaleY NaN", setScaleY, getScaleY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text scaleZ -5.0", setScaleZ, getScaleZ, -5.0, "-5.0");
        CNAUI_SETTER("Text scaleZ 0.0", setScaleZ, getScaleZ, 0.0, "0.0");
        CNAUI_SETTER("Text scaleZ 0.5", setScaleZ, getScaleZ, 0.5, "0.5");
        CNAUI_SETTER("Text scaleZ 2.0", setScaleZ, getScaleZ, 2.0, "2.0");
        CNAUI_SETTER("Text scaleZ 150.0", setScaleZ, getScaleZ, 150.0, "150.0");
        CNAUI_SETTER("Text scaleZ NaN", setScaleZ, getScaleZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text selectionEnd -5", setSelectionEnd, getSelectionEnd, -5, "-5");
        CNAUI_SETTER("Text selectionEnd 0", setSelectionEnd, getSelectionEnd, 0, "0");
        CNAUI_SETTER("Text selectionEnd 3", setSelectionEnd, getSelectionEnd, 3, "3");
        CNAUI_SETTER("Text selectionEnd 150", setSelectionEnd, getSelectionEnd, 150, "150");
        CNAUI_SETTER("Text selectionStart -5", setSelectionStart, getSelectionStart, -5, "-5");
        CNAUI_SETTER("Text selectionStart 0", setSelectionStart, getSelectionStart, 0, "0");
        CNAUI_SETTER("Text selectionStart 3", setSelectionStart, getSelectionStart, 3, "3");
        CNAUI_SETTER("Text selectionStart 150", setSelectionStart, getSelectionStart, 150, "150");
        CNAUI_SETTER("Text strokeDashOffset -5.0", setStrokeDashOffset, getStrokeDashOffset, -5.0, "-5.0");
        CNAUI_SETTER("Text strokeDashOffset 0.0", setStrokeDashOffset, getStrokeDashOffset, 0.0, "0.0");
        CNAUI_SETTER("Text strokeDashOffset 0.5", setStrokeDashOffset, getStrokeDashOffset, 0.5, "0.5");
        CNAUI_SETTER("Text strokeDashOffset 2.0", setStrokeDashOffset, getStrokeDashOffset, 2.0, "2.0");
        CNAUI_SETTER("Text strokeDashOffset 150.0", setStrokeDashOffset, getStrokeDashOffset, 150.0, "150.0");
        CNAUI_SETTER("Text strokeDashOffset NaN", setStrokeDashOffset, getStrokeDashOffset, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text strokeMiterLimit -5.0", setStrokeMiterLimit, getStrokeMiterLimit, -5.0, "-5.0");
        CNAUI_SETTER("Text strokeMiterLimit 0.0", setStrokeMiterLimit, getStrokeMiterLimit, 0.0, "0.0");
        CNAUI_SETTER("Text strokeMiterLimit 0.5", setStrokeMiterLimit, getStrokeMiterLimit, 0.5, "0.5");
        CNAUI_SETTER("Text strokeMiterLimit 2.0", setStrokeMiterLimit, getStrokeMiterLimit, 2.0, "2.0");
        CNAUI_SETTER("Text strokeMiterLimit 150.0", setStrokeMiterLimit, getStrokeMiterLimit, 150.0, "150.0");
        CNAUI_SETTER("Text strokeMiterLimit NaN", setStrokeMiterLimit, getStrokeMiterLimit, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text strokeWidth -5.0", setStrokeWidth, getStrokeWidth, -5.0, "-5.0");
        CNAUI_SETTER("Text strokeWidth 0.0", setStrokeWidth, getStrokeWidth, 0.0, "0.0");
        CNAUI_SETTER("Text strokeWidth 0.5", setStrokeWidth, getStrokeWidth, 0.5, "0.5");
        CNAUI_SETTER("Text strokeWidth 2.0", setStrokeWidth, getStrokeWidth, 2.0, "2.0");
        CNAUI_SETTER("Text strokeWidth 150.0", setStrokeWidth, getStrokeWidth, 150.0, "150.0");
        CNAUI_SETTER("Text strokeWidth NaN", setStrokeWidth, getStrokeWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text tabSize -5", setTabSize, getTabSize, -5, "-5");
        CNAUI_SETTER("Text tabSize 0", setTabSize, getTabSize, 0, "0");
        CNAUI_SETTER("Text tabSize 3", setTabSize, getTabSize, 3, "3");
        CNAUI_SETTER("Text tabSize 150", setTabSize, getTabSize, 150, "150");
        CNAUI_SETTER("Text translateX -5.0", setTranslateX, getTranslateX, -5.0, "-5.0");
        CNAUI_SETTER("Text translateX 0.0", setTranslateX, getTranslateX, 0.0, "0.0");
        CNAUI_SETTER("Text translateX 0.5", setTranslateX, getTranslateX, 0.5, "0.5");
        CNAUI_SETTER("Text translateX 2.0", setTranslateX, getTranslateX, 2.0, "2.0");
        CNAUI_SETTER("Text translateX 150.0", setTranslateX, getTranslateX, 150.0, "150.0");
        CNAUI_SETTER("Text translateX NaN", setTranslateX, getTranslateX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text translateY -5.0", setTranslateY, getTranslateY, -5.0, "-5.0");
        CNAUI_SETTER("Text translateY 0.0", setTranslateY, getTranslateY, 0.0, "0.0");
        CNAUI_SETTER("Text translateY 0.5", setTranslateY, getTranslateY, 0.5, "0.5");
        CNAUI_SETTER("Text translateY 2.0", setTranslateY, getTranslateY, 2.0, "2.0");
        CNAUI_SETTER("Text translateY 150.0", setTranslateY, getTranslateY, 150.0, "150.0");
        CNAUI_SETTER("Text translateY NaN", setTranslateY, getTranslateY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text translateZ -5.0", setTranslateZ, getTranslateZ, -5.0, "-5.0");
        CNAUI_SETTER("Text translateZ 0.0", setTranslateZ, getTranslateZ, 0.0, "0.0");
        CNAUI_SETTER("Text translateZ 0.5", setTranslateZ, getTranslateZ, 0.5, "0.5");
        CNAUI_SETTER("Text translateZ 2.0", setTranslateZ, getTranslateZ, 2.0, "2.0");
        CNAUI_SETTER("Text translateZ 150.0", setTranslateZ, getTranslateZ, 150.0, "150.0");
        CNAUI_SETTER("Text translateZ NaN", setTranslateZ, getTranslateZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text viewOrder -5.0", setViewOrder, getViewOrder, -5.0, "-5.0");
        CNAUI_SETTER("Text viewOrder 0.0", setViewOrder, getViewOrder, 0.0, "0.0");
        CNAUI_SETTER("Text viewOrder 0.5", setViewOrder, getViewOrder, 0.5, "0.5");
        CNAUI_SETTER("Text viewOrder 2.0", setViewOrder, getViewOrder, 2.0, "2.0");
        CNAUI_SETTER("Text viewOrder 150.0", setViewOrder, getViewOrder, 150.0, "150.0");
        CNAUI_SETTER("Text viewOrder NaN", setViewOrder, getViewOrder, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text wrappingWidth -5.0", setWrappingWidth, getWrappingWidth, -5.0, "-5.0");
        CNAUI_SETTER("Text wrappingWidth 0.0", setWrappingWidth, getWrappingWidth, 0.0, "0.0");
        CNAUI_SETTER("Text wrappingWidth 0.5", setWrappingWidth, getWrappingWidth, 0.5, "0.5");
        CNAUI_SETTER("Text wrappingWidth 2.0", setWrappingWidth, getWrappingWidth, 2.0, "2.0");
        CNAUI_SETTER("Text wrappingWidth 150.0", setWrappingWidth, getWrappingWidth, 150.0, "150.0");
        CNAUI_SETTER("Text wrappingWidth NaN", setWrappingWidth, getWrappingWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text x -5.0", setX, getX, -5.0, "-5.0");
        CNAUI_SETTER("Text x 0.0", setX, getX, 0.0, "0.0");
        CNAUI_SETTER("Text x 0.5", setX, getX, 0.5, "0.5");
        CNAUI_SETTER("Text x 2.0", setX, getX, 2.0, "2.0");
        CNAUI_SETTER("Text x 150.0", setX, getX, 150.0, "150.0");
        CNAUI_SETTER("Text x NaN", setX, getX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Text y -5.0", setY, getY, -5.0, "-5.0");
        CNAUI_SETTER("Text y 0.0", setY, getY, 0.0, "0.0");
        CNAUI_SETTER("Text y 0.5", setY, getY, 0.5, "0.5");
        CNAUI_SETTER("Text y 2.0", setY, getY, 2.0, "2.0");
        CNAUI_SETTER("Text y 150.0", setY, getY, 150.0, "150.0");
        CNAUI_SETTER("Text y NaN", setY, getY, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::text::TextFlow;
        CNAUI_SETTER("TextFlow tabSize -5", setTabSize, getTabSize, -5, "-5");
        CNAUI_SETTER("TextFlow tabSize 0", setTabSize, getTabSize, 0, "0");
        CNAUI_SETTER("TextFlow tabSize 3", setTabSize, getTabSize, 3, "3");
        CNAUI_SETTER("TextFlow tabSize 150", setTabSize, getTabSize, 150, "150");
    }
    {
        using T = cnaui::scene::transform::Affine;
        CNAUI_SETTER("Affine mxx -5.0", setMxx, getMxx, -5.0, "-5.0");
        CNAUI_SETTER("Affine mxx 0.0", setMxx, getMxx, 0.0, "0.0");
        CNAUI_SETTER("Affine mxx 0.5", setMxx, getMxx, 0.5, "0.5");
        CNAUI_SETTER("Affine mxx 2.0", setMxx, getMxx, 2.0, "2.0");
        CNAUI_SETTER("Affine mxx 150.0", setMxx, getMxx, 150.0, "150.0");
        CNAUI_SETTER("Affine mxx NaN", setMxx, getMxx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine mxy -5.0", setMxy, getMxy, -5.0, "-5.0");
        CNAUI_SETTER("Affine mxy 0.0", setMxy, getMxy, 0.0, "0.0");
        CNAUI_SETTER("Affine mxy 0.5", setMxy, getMxy, 0.5, "0.5");
        CNAUI_SETTER("Affine mxy 2.0", setMxy, getMxy, 2.0, "2.0");
        CNAUI_SETTER("Affine mxy 150.0", setMxy, getMxy, 150.0, "150.0");
        CNAUI_SETTER("Affine mxy NaN", setMxy, getMxy, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine mxz -5.0", setMxz, getMxz, -5.0, "-5.0");
        CNAUI_SETTER("Affine mxz 0.0", setMxz, getMxz, 0.0, "0.0");
        CNAUI_SETTER("Affine mxz 0.5", setMxz, getMxz, 0.5, "0.5");
        CNAUI_SETTER("Affine mxz 2.0", setMxz, getMxz, 2.0, "2.0");
        CNAUI_SETTER("Affine mxz 150.0", setMxz, getMxz, 150.0, "150.0");
        CNAUI_SETTER("Affine mxz NaN", setMxz, getMxz, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine myx -5.0", setMyx, getMyx, -5.0, "-5.0");
        CNAUI_SETTER("Affine myx 0.0", setMyx, getMyx, 0.0, "0.0");
        CNAUI_SETTER("Affine myx 0.5", setMyx, getMyx, 0.5, "0.5");
        CNAUI_SETTER("Affine myx 2.0", setMyx, getMyx, 2.0, "2.0");
        CNAUI_SETTER("Affine myx 150.0", setMyx, getMyx, 150.0, "150.0");
        CNAUI_SETTER("Affine myx NaN", setMyx, getMyx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine myy -5.0", setMyy, getMyy, -5.0, "-5.0");
        CNAUI_SETTER("Affine myy 0.0", setMyy, getMyy, 0.0, "0.0");
        CNAUI_SETTER("Affine myy 0.5", setMyy, getMyy, 0.5, "0.5");
        CNAUI_SETTER("Affine myy 2.0", setMyy, getMyy, 2.0, "2.0");
        CNAUI_SETTER("Affine myy 150.0", setMyy, getMyy, 150.0, "150.0");
        CNAUI_SETTER("Affine myy NaN", setMyy, getMyy, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine myz -5.0", setMyz, getMyz, -5.0, "-5.0");
        CNAUI_SETTER("Affine myz 0.0", setMyz, getMyz, 0.0, "0.0");
        CNAUI_SETTER("Affine myz 0.5", setMyz, getMyz, 0.5, "0.5");
        CNAUI_SETTER("Affine myz 2.0", setMyz, getMyz, 2.0, "2.0");
        CNAUI_SETTER("Affine myz 150.0", setMyz, getMyz, 150.0, "150.0");
        CNAUI_SETTER("Affine myz NaN", setMyz, getMyz, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine mzx -5.0", setMzx, getMzx, -5.0, "-5.0");
        CNAUI_SETTER("Affine mzx 0.0", setMzx, getMzx, 0.0, "0.0");
        CNAUI_SETTER("Affine mzx 0.5", setMzx, getMzx, 0.5, "0.5");
        CNAUI_SETTER("Affine mzx 2.0", setMzx, getMzx, 2.0, "2.0");
        CNAUI_SETTER("Affine mzx 150.0", setMzx, getMzx, 150.0, "150.0");
        CNAUI_SETTER("Affine mzx NaN", setMzx, getMzx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine mzy -5.0", setMzy, getMzy, -5.0, "-5.0");
        CNAUI_SETTER("Affine mzy 0.0", setMzy, getMzy, 0.0, "0.0");
        CNAUI_SETTER("Affine mzy 0.5", setMzy, getMzy, 0.5, "0.5");
        CNAUI_SETTER("Affine mzy 2.0", setMzy, getMzy, 2.0, "2.0");
        CNAUI_SETTER("Affine mzy 150.0", setMzy, getMzy, 150.0, "150.0");
        CNAUI_SETTER("Affine mzy NaN", setMzy, getMzy, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine mzz -5.0", setMzz, getMzz, -5.0, "-5.0");
        CNAUI_SETTER("Affine mzz 0.0", setMzz, getMzz, 0.0, "0.0");
        CNAUI_SETTER("Affine mzz 0.5", setMzz, getMzz, 0.5, "0.5");
        CNAUI_SETTER("Affine mzz 2.0", setMzz, getMzz, 2.0, "2.0");
        CNAUI_SETTER("Affine mzz 150.0", setMzz, getMzz, 150.0, "150.0");
        CNAUI_SETTER("Affine mzz NaN", setMzz, getMzz, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine tx -5.0", setTx, getTx, -5.0, "-5.0");
        CNAUI_SETTER("Affine tx 0.0", setTx, getTx, 0.0, "0.0");
        CNAUI_SETTER("Affine tx 0.5", setTx, getTx, 0.5, "0.5");
        CNAUI_SETTER("Affine tx 2.0", setTx, getTx, 2.0, "2.0");
        CNAUI_SETTER("Affine tx 150.0", setTx, getTx, 150.0, "150.0");
        CNAUI_SETTER("Affine tx NaN", setTx, getTx, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine ty -5.0", setTy, getTy, -5.0, "-5.0");
        CNAUI_SETTER("Affine ty 0.0", setTy, getTy, 0.0, "0.0");
        CNAUI_SETTER("Affine ty 0.5", setTy, getTy, 0.5, "0.5");
        CNAUI_SETTER("Affine ty 2.0", setTy, getTy, 2.0, "2.0");
        CNAUI_SETTER("Affine ty 150.0", setTy, getTy, 150.0, "150.0");
        CNAUI_SETTER("Affine ty NaN", setTy, getTy, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Affine tz -5.0", setTz, getTz, -5.0, "-5.0");
        CNAUI_SETTER("Affine tz 0.0", setTz, getTz, 0.0, "0.0");
        CNAUI_SETTER("Affine tz 0.5", setTz, getTz, 0.5, "0.5");
        CNAUI_SETTER("Affine tz 2.0", setTz, getTz, 2.0, "2.0");
        CNAUI_SETTER("Affine tz 150.0", setTz, getTz, 150.0, "150.0");
        CNAUI_SETTER("Affine tz NaN", setTz, getTz, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::transform::Rotate;
        CNAUI_SETTER("Rotate angle -5.0", setAngle, getAngle, -5.0, "-5.0");
        CNAUI_SETTER("Rotate angle 0.0", setAngle, getAngle, 0.0, "0.0");
        CNAUI_SETTER("Rotate angle 0.5", setAngle, getAngle, 0.5, "0.5");
        CNAUI_SETTER("Rotate angle 2.0", setAngle, getAngle, 2.0, "2.0");
        CNAUI_SETTER("Rotate angle 150.0", setAngle, getAngle, 150.0, "150.0");
        CNAUI_SETTER("Rotate angle NaN", setAngle, getAngle, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Rotate pivotX -5.0", setPivotX, getPivotX, -5.0, "-5.0");
        CNAUI_SETTER("Rotate pivotX 0.0", setPivotX, getPivotX, 0.0, "0.0");
        CNAUI_SETTER("Rotate pivotX 0.5", setPivotX, getPivotX, 0.5, "0.5");
        CNAUI_SETTER("Rotate pivotX 2.0", setPivotX, getPivotX, 2.0, "2.0");
        CNAUI_SETTER("Rotate pivotX 150.0", setPivotX, getPivotX, 150.0, "150.0");
        CNAUI_SETTER("Rotate pivotX NaN", setPivotX, getPivotX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Rotate pivotY -5.0", setPivotY, getPivotY, -5.0, "-5.0");
        CNAUI_SETTER("Rotate pivotY 0.0", setPivotY, getPivotY, 0.0, "0.0");
        CNAUI_SETTER("Rotate pivotY 0.5", setPivotY, getPivotY, 0.5, "0.5");
        CNAUI_SETTER("Rotate pivotY 2.0", setPivotY, getPivotY, 2.0, "2.0");
        CNAUI_SETTER("Rotate pivotY 150.0", setPivotY, getPivotY, 150.0, "150.0");
        CNAUI_SETTER("Rotate pivotY NaN", setPivotY, getPivotY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Rotate pivotZ -5.0", setPivotZ, getPivotZ, -5.0, "-5.0");
        CNAUI_SETTER("Rotate pivotZ 0.0", setPivotZ, getPivotZ, 0.0, "0.0");
        CNAUI_SETTER("Rotate pivotZ 0.5", setPivotZ, getPivotZ, 0.5, "0.5");
        CNAUI_SETTER("Rotate pivotZ 2.0", setPivotZ, getPivotZ, 2.0, "2.0");
        CNAUI_SETTER("Rotate pivotZ 150.0", setPivotZ, getPivotZ, 150.0, "150.0");
        CNAUI_SETTER("Rotate pivotZ NaN", setPivotZ, getPivotZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::transform::Scale;
        CNAUI_SETTER("Scale pivotX -5.0", setPivotX, getPivotX, -5.0, "-5.0");
        CNAUI_SETTER("Scale pivotX 0.0", setPivotX, getPivotX, 0.0, "0.0");
        CNAUI_SETTER("Scale pivotX 0.5", setPivotX, getPivotX, 0.5, "0.5");
        CNAUI_SETTER("Scale pivotX 2.0", setPivotX, getPivotX, 2.0, "2.0");
        CNAUI_SETTER("Scale pivotX 150.0", setPivotX, getPivotX, 150.0, "150.0");
        CNAUI_SETTER("Scale pivotX NaN", setPivotX, getPivotX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Scale pivotY -5.0", setPivotY, getPivotY, -5.0, "-5.0");
        CNAUI_SETTER("Scale pivotY 0.0", setPivotY, getPivotY, 0.0, "0.0");
        CNAUI_SETTER("Scale pivotY 0.5", setPivotY, getPivotY, 0.5, "0.5");
        CNAUI_SETTER("Scale pivotY 2.0", setPivotY, getPivotY, 2.0, "2.0");
        CNAUI_SETTER("Scale pivotY 150.0", setPivotY, getPivotY, 150.0, "150.0");
        CNAUI_SETTER("Scale pivotY NaN", setPivotY, getPivotY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Scale pivotZ -5.0", setPivotZ, getPivotZ, -5.0, "-5.0");
        CNAUI_SETTER("Scale pivotZ 0.0", setPivotZ, getPivotZ, 0.0, "0.0");
        CNAUI_SETTER("Scale pivotZ 0.5", setPivotZ, getPivotZ, 0.5, "0.5");
        CNAUI_SETTER("Scale pivotZ 2.0", setPivotZ, getPivotZ, 2.0, "2.0");
        CNAUI_SETTER("Scale pivotZ 150.0", setPivotZ, getPivotZ, 150.0, "150.0");
        CNAUI_SETTER("Scale pivotZ NaN", setPivotZ, getPivotZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Scale z -5.0", setZ, getZ, -5.0, "-5.0");
        CNAUI_SETTER("Scale z 0.0", setZ, getZ, 0.0, "0.0");
        CNAUI_SETTER("Scale z 0.5", setZ, getZ, 0.5, "0.5");
        CNAUI_SETTER("Scale z 2.0", setZ, getZ, 2.0, "2.0");
        CNAUI_SETTER("Scale z 150.0", setZ, getZ, 150.0, "150.0");
        CNAUI_SETTER("Scale z NaN", setZ, getZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::transform::Shear;
        CNAUI_SETTER("Shear pivotX -5.0", setPivotX, getPivotX, -5.0, "-5.0");
        CNAUI_SETTER("Shear pivotX 0.0", setPivotX, getPivotX, 0.0, "0.0");
        CNAUI_SETTER("Shear pivotX 0.5", setPivotX, getPivotX, 0.5, "0.5");
        CNAUI_SETTER("Shear pivotX 2.0", setPivotX, getPivotX, 2.0, "2.0");
        CNAUI_SETTER("Shear pivotX 150.0", setPivotX, getPivotX, 150.0, "150.0");
        CNAUI_SETTER("Shear pivotX NaN", setPivotX, getPivotX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Shear pivotY -5.0", setPivotY, getPivotY, -5.0, "-5.0");
        CNAUI_SETTER("Shear pivotY 0.0", setPivotY, getPivotY, 0.0, "0.0");
        CNAUI_SETTER("Shear pivotY 0.5", setPivotY, getPivotY, 0.5, "0.5");
        CNAUI_SETTER("Shear pivotY 2.0", setPivotY, getPivotY, 2.0, "2.0");
        CNAUI_SETTER("Shear pivotY 150.0", setPivotY, getPivotY, 150.0, "150.0");
        CNAUI_SETTER("Shear pivotY NaN", setPivotY, getPivotY, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::transform::Translate;
        CNAUI_SETTER("Translate z -5.0", setZ, getZ, -5.0, "-5.0");
        CNAUI_SETTER("Translate z 0.0", setZ, getZ, 0.0, "0.0");
        CNAUI_SETTER("Translate z 0.5", setZ, getZ, 0.5, "0.5");
        CNAUI_SETTER("Translate z 2.0", setZ, getZ, 2.0, "2.0");
        CNAUI_SETTER("Translate z 150.0", setZ, getZ, 150.0, "150.0");
        CNAUI_SETTER("Translate z NaN", setZ, getZ, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::stage::Popup;
        CNAUI_SETTER("Popup anchorX -5.0", setAnchorX, getAnchorX, -5.0, "-5.0");
        CNAUI_SETTER("Popup anchorX 0.0", setAnchorX, getAnchorX, 0.0, "0.0");
        CNAUI_SETTER("Popup anchorX 0.5", setAnchorX, getAnchorX, 0.5, "0.5");
        CNAUI_SETTER("Popup anchorX 2.0", setAnchorX, getAnchorX, 2.0, "2.0");
        CNAUI_SETTER("Popup anchorX 150.0", setAnchorX, getAnchorX, 150.0, "150.0");
        CNAUI_SETTER("Popup anchorX NaN", setAnchorX, getAnchorX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Popup anchorY -5.0", setAnchorY, getAnchorY, -5.0, "-5.0");
        CNAUI_SETTER("Popup anchorY 0.0", setAnchorY, getAnchorY, 0.0, "0.0");
        CNAUI_SETTER("Popup anchorY 0.5", setAnchorY, getAnchorY, 0.5, "0.5");
        CNAUI_SETTER("Popup anchorY 2.0", setAnchorY, getAnchorY, 2.0, "2.0");
        CNAUI_SETTER("Popup anchorY 150.0", setAnchorY, getAnchorY, 150.0, "150.0");
        CNAUI_SETTER("Popup anchorY NaN", setAnchorY, getAnchorY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Popup height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("Popup height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("Popup height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("Popup height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("Popup height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("Popup height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Popup renderScaleX -5.0", setRenderScaleX, getRenderScaleX, -5.0, "-5.0");
        CNAUI_SETTER("Popup renderScaleX 0.0", setRenderScaleX, getRenderScaleX, 0.0, "0.0");
        CNAUI_SETTER("Popup renderScaleX 0.5", setRenderScaleX, getRenderScaleX, 0.5, "0.5");
        CNAUI_SETTER("Popup renderScaleX 2.0", setRenderScaleX, getRenderScaleX, 2.0, "2.0");
        CNAUI_SETTER("Popup renderScaleX 150.0", setRenderScaleX, getRenderScaleX, 150.0, "150.0");
        CNAUI_SETTER("Popup renderScaleX NaN", setRenderScaleX, getRenderScaleX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Popup renderScaleY -5.0", setRenderScaleY, getRenderScaleY, -5.0, "-5.0");
        CNAUI_SETTER("Popup renderScaleY 0.0", setRenderScaleY, getRenderScaleY, 0.0, "0.0");
        CNAUI_SETTER("Popup renderScaleY 0.5", setRenderScaleY, getRenderScaleY, 0.5, "0.5");
        CNAUI_SETTER("Popup renderScaleY 2.0", setRenderScaleY, getRenderScaleY, 2.0, "2.0");
        CNAUI_SETTER("Popup renderScaleY 150.0", setRenderScaleY, getRenderScaleY, 150.0, "150.0");
        CNAUI_SETTER("Popup renderScaleY NaN", setRenderScaleY, getRenderScaleY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Popup width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("Popup width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("Popup width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("Popup width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("Popup width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("Popup width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::stage::Stage;
        CNAUI_SETTER("Stage height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("Stage height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("Stage height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("Stage height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("Stage height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("Stage height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage maxHeight -5.0", setMaxHeight, getMaxHeight, -5.0, "-5.0");
        CNAUI_SETTER("Stage maxHeight 0.0", setMaxHeight, getMaxHeight, 0.0, "0.0");
        CNAUI_SETTER("Stage maxHeight 0.5", setMaxHeight, getMaxHeight, 0.5, "0.5");
        CNAUI_SETTER("Stage maxHeight 2.0", setMaxHeight, getMaxHeight, 2.0, "2.0");
        CNAUI_SETTER("Stage maxHeight 150.0", setMaxHeight, getMaxHeight, 150.0, "150.0");
        CNAUI_SETTER("Stage maxHeight NaN", setMaxHeight, getMaxHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage maxWidth -5.0", setMaxWidth, getMaxWidth, -5.0, "-5.0");
        CNAUI_SETTER("Stage maxWidth 0.0", setMaxWidth, getMaxWidth, 0.0, "0.0");
        CNAUI_SETTER("Stage maxWidth 0.5", setMaxWidth, getMaxWidth, 0.5, "0.5");
        CNAUI_SETTER("Stage maxWidth 2.0", setMaxWidth, getMaxWidth, 2.0, "2.0");
        CNAUI_SETTER("Stage maxWidth 150.0", setMaxWidth, getMaxWidth, 150.0, "150.0");
        CNAUI_SETTER("Stage maxWidth NaN", setMaxWidth, getMaxWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage minHeight -5.0", setMinHeight, getMinHeight, -5.0, "-5.0");
        CNAUI_SETTER("Stage minHeight 0.0", setMinHeight, getMinHeight, 0.0, "0.0");
        CNAUI_SETTER("Stage minHeight 0.5", setMinHeight, getMinHeight, 0.5, "0.5");
        CNAUI_SETTER("Stage minHeight 2.0", setMinHeight, getMinHeight, 2.0, "2.0");
        CNAUI_SETTER("Stage minHeight 150.0", setMinHeight, getMinHeight, 150.0, "150.0");
        CNAUI_SETTER("Stage minHeight NaN", setMinHeight, getMinHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage minWidth -5.0", setMinWidth, getMinWidth, -5.0, "-5.0");
        CNAUI_SETTER("Stage minWidth 0.0", setMinWidth, getMinWidth, 0.0, "0.0");
        CNAUI_SETTER("Stage minWidth 0.5", setMinWidth, getMinWidth, 0.5, "0.5");
        CNAUI_SETTER("Stage minWidth 2.0", setMinWidth, getMinWidth, 2.0, "2.0");
        CNAUI_SETTER("Stage minWidth 150.0", setMinWidth, getMinWidth, 150.0, "150.0");
        CNAUI_SETTER("Stage minWidth NaN", setMinWidth, getMinWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage opacity -5.0", setOpacity, getOpacity, -5.0, "-5.0");
        CNAUI_SETTER("Stage opacity 0.0", setOpacity, getOpacity, 0.0, "0.0");
        CNAUI_SETTER("Stage opacity 0.5", setOpacity, getOpacity, 0.5, "0.5");
        CNAUI_SETTER("Stage opacity 2.0", setOpacity, getOpacity, 2.0, "2.0");
        CNAUI_SETTER("Stage opacity 150.0", setOpacity, getOpacity, 150.0, "150.0");
        CNAUI_SETTER("Stage opacity NaN", setOpacity, getOpacity, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage renderScaleX -5.0", setRenderScaleX, getRenderScaleX, -5.0, "-5.0");
        CNAUI_SETTER("Stage renderScaleX 0.0", setRenderScaleX, getRenderScaleX, 0.0, "0.0");
        CNAUI_SETTER("Stage renderScaleX 0.5", setRenderScaleX, getRenderScaleX, 0.5, "0.5");
        CNAUI_SETTER("Stage renderScaleX 2.0", setRenderScaleX, getRenderScaleX, 2.0, "2.0");
        CNAUI_SETTER("Stage renderScaleX 150.0", setRenderScaleX, getRenderScaleX, 150.0, "150.0");
        CNAUI_SETTER("Stage renderScaleX NaN", setRenderScaleX, getRenderScaleX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage renderScaleY -5.0", setRenderScaleY, getRenderScaleY, -5.0, "-5.0");
        CNAUI_SETTER("Stage renderScaleY 0.0", setRenderScaleY, getRenderScaleY, 0.0, "0.0");
        CNAUI_SETTER("Stage renderScaleY 0.5", setRenderScaleY, getRenderScaleY, 0.5, "0.5");
        CNAUI_SETTER("Stage renderScaleY 2.0", setRenderScaleY, getRenderScaleY, 2.0, "2.0");
        CNAUI_SETTER("Stage renderScaleY 150.0", setRenderScaleY, getRenderScaleY, 150.0, "150.0");
        CNAUI_SETTER("Stage renderScaleY NaN", setRenderScaleY, getRenderScaleY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("Stage width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("Stage width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("Stage width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("Stage width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("Stage width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage x -5.0", setX, getX, -5.0, "-5.0");
        CNAUI_SETTER("Stage x 0.0", setX, getX, 0.0, "0.0");
        CNAUI_SETTER("Stage x 0.5", setX, getX, 0.5, "0.5");
        CNAUI_SETTER("Stage x 2.0", setX, getX, 2.0, "2.0");
        CNAUI_SETTER("Stage x 150.0", setX, getX, 150.0, "150.0");
        CNAUI_SETTER("Stage x NaN", setX, getX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Stage y -5.0", setY, getY, -5.0, "-5.0");
        CNAUI_SETTER("Stage y 0.0", setY, getY, 0.0, "0.0");
        CNAUI_SETTER("Stage y 0.5", setY, getY, 0.5, "0.5");
        CNAUI_SETTER("Stage y 2.0", setY, getY, 2.0, "2.0");
        CNAUI_SETTER("Stage y 150.0", setY, getY, 150.0, "150.0");
        CNAUI_SETTER("Stage y NaN", setY, getY, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    finish();
}
