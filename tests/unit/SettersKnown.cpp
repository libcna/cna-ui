// SPDX-License-Identifier: MIT
// What a getter tells after its setter was given a number, where that is something else than in JavaFX 21, on purpose.
#include "GettersSupport.hpp"

const std::map<std::string, std::string>& cnaui::test::SettersLikeJavaFX::knownSetters()
{
    static const std::map<std::string, std::string> all{
        // A FloatMap holds its samples, so it refuses a size that is not from 1 to 4096; JavaFX keeps the number and
        // limits it when the map is used.
        {"FloatMap width -5", "!Exception"},
        {"FloatMap width 0", "!Exception"},
        {"FloatMap height -5", "!Exception"},
        {"FloatMap height 0", "!Exception"},
    };
    return all;
}
