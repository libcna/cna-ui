// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "CNAUI/detail/render/Path2D.hpp"

namespace cnaui::detail
{
    /// Vertical metrics in units of the font size (multiply by it).
    struct FontMetrics
    {
        double ascent = 0;  ///< positive, above the baseline
        double descent = 0; ///< positive, below the baseline
        double lineGap = 0;
        double xHeight = 0;
        double capHeight = 0;         ///< the height of capital letters
        double underlinePosition = 0; ///< positive, below the baseline
        double underlineThickness = 0;
        [[nodiscard]] double lineHeight() const { return ascent + descent + lineGap; }
    };

    /// 8-bit coverage of a rasterized glyph; (left, top) is its offset from the pen, y down.
    struct GlyphBitmap
    {
        int left = 0, top = 0, width = 0, height = 0;
        std::vector<std::uint8_t> coverage;
    };

    struct ShapedGlyph
    {
        std::uint32_t glyph;
        int cluster; ///< byte offset in the text
        double advance, offsetX, offsetY;
    };

    /// One font file face. Measures without hinting, so that layout does not depend on the output
    /// scale; rasterizes with light (vertical only) hinting.
    class FontFace
    {
    public:
        /// Throws std::runtime_error when the data is not a scalable font.
        static std::shared_ptr<FontFace> fromFile(const std::string& path, int index = 0);
        static std::shared_ptr<FontFace> fromMemory(const void* staticData, std::size_t size);
        /// The same font slanted and thickened artificially, for families without such a face.
        [[nodiscard]] std::shared_ptr<FontFace> synthesized(bool bold, bool slanted) const;

        [[nodiscard]] const std::string& family() const { return family_; }
        [[nodiscard]] const std::string& styleName() const { return styleName_; }
        /// How many faces the file has.
        [[nodiscard]] int faceCount() const;
        [[nodiscard]] int weight() const { return weight_; }
        /// How wide the letters are among the faces of the family: 1 (ultra-condensed) to 9, 5 is normal.
        [[nodiscard]] int widthClass() const { return widthClass_; }
        [[nodiscard]] bool italic() const { return italic_; }
        [[nodiscard]] const FontMetrics& metrics() const { return metrics_; }
        [[nodiscard]] bool hasGlyph(char32_t codePoint) const;

        /// Shapes text[from, to) of one script and direction. Advances are for @p size.
        [[nodiscard]] std::vector<ShapedGlyph> shape(std::string_view text, int from, int to, std::uint32_t script, bool rightToLeft, double size) const;
        /// @param subpixel quarter of a pixel, 0 to 3, by which the glyph is shifted right.
        [[nodiscard]] GlyphBitmap rasterize(std::uint32_t glyph, double pixelSize, int subpixel) const;
        /// Outline with the pen at the origin, y down.
        [[nodiscard]] Path2D outline(std::uint32_t glyph, double size) const;

    private:
        struct Handles;
        explicit FontFace(std::shared_ptr<Handles> handles);
        void applySynthesis(double unitsPerEm) const;
        std::shared_ptr<Handles> handles_;
        bool syntheticBold_ = false, syntheticSlant_ = false;
        std::string family_, styleName_;
        int weight_ = 400;
        int widthClass_ = 5;
        bool italic_ = false;
        FontMetrics metrics_;
    };
}
