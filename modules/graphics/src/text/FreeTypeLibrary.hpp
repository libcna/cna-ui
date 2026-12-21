// SPDX-License-Identifier: MIT
#pragma once

#include <ft2build.h>
#include FT_FREETYPE_H

namespace cnaui::detail
{
    /// The process's FreeType library, used on the UI thread only.
    [[nodiscard]] FT_Library freeTypeLibrary();
}
