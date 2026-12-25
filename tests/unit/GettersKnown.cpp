// SPDX-License-Identifier: MIT
// The getters of new objects that tell something else than those of JavaFX 21, on purpose. "*" stands for every class.
#include "GettersSupport.hpp"

const std::map<std::string, std::string>& cnaui::test::GettersLikeJavaFX::known()
{
    static const std::map<std::string, std::string> all{
        // An animation runs as often as frames come; JavaFX tells of 60 a second.
        {"* targetFramerate", "0.0"},
        // A control has its skin from the start, so it knows its baseline; in JavaFX it is 0 until the skin is there.
        {"Button baselineOffset", "13.0"},
        {"ListView baselineOffset", "-Infinity"},
        // The font of the tests is another one than that of JavaFX.
        {"Text baselineOffset", "12.06689453125"},
        // A line without a length is as high as the diagonal of the square of its stroke, as in JavaFX, which computes
        // it in floats (1.4142135381698608).
        {"Line baselineOffset", "1.4142135623730951"},
        // The text field inside has the focus, not the control around it.
        {"DatePicker focusTraversable", "false"},
        {"Spinner focusTraversable", "false"},
        // An axis is at the bottom until its chart places it, and has the scale 1 until it is laid out.
        {"CategoryAxis side", "BOTTOM"},
        {"NumberAxis side", "BOTTOM"},
        {"NumberAxis scale", "1.0"},
        // A snapshot is white behind the node unless something else is asked for; JavaFX tells that with null.
        {"SnapshotParameters fill", "0xffffffff"},
    };
    return all;
}
