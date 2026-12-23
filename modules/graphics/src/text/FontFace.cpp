// SPDX-License-Identifier: MIT
#include "CNAUI/detail/text/FontFace.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <stdexcept>

#include "FreeTypeLibrary.hpp"
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H
#include <hb-ot.h>
#include <hb.h>

namespace cnaui::detail
{
    FT_Library freeTypeLibrary()
    {
        struct Library
        {
            Library()
            {
                if (FT_Init_FreeType(&handle) != 0)
                    throw std::runtime_error("CNAUI: FreeType could not be initialized");
            }
            FT_Library handle = nullptr; // intentionally lives until the process ends
        };
        static const Library library;
        return library.handle;
    }

    struct FontFace::Handles
    {
        FT_Face face = nullptr;
        hb_blob_t* blob = nullptr;
        hb_font_t* font = nullptr;
        ~Handles()
        {
            hb_font_destroy(font);
            hb_blob_destroy(blob);
            if (face != nullptr)
                FT_Done_Face(face);
        }
    };

    std::shared_ptr<FontFace> FontFace::fromFile(const std::string& path, int index)
    {
        auto handles = std::make_shared<Handles>();
        if (FT_New_Face(freeTypeLibrary(), path.c_str(), index, &handles->face) != 0)
            throw std::runtime_error("CNAUI: cannot load font '" + path + "'");
        handles->blob = hb_blob_create_from_file(path.c_str());
        return std::shared_ptr<FontFace>(new FontFace(std::move(handles)));
    }

    std::shared_ptr<FontFace> FontFace::fromMemory(const void* data, std::size_t size)
    {
        auto handles = std::make_shared<Handles>();
        if (FT_New_Memory_Face(freeTypeLibrary(), static_cast<const FT_Byte*>(data), static_cast<FT_Long>(size), 0, &handles->face) != 0)
            throw std::runtime_error("CNAUI: cannot load font from memory");
        handles->blob = hb_blob_create(static_cast<const char*>(data), static_cast<unsigned>(size), HB_MEMORY_MODE_READONLY, nullptr, nullptr);
        return std::shared_ptr<FontFace>(new FontFace(std::move(handles)));
    }

    FontFace::FontFace(std::shared_ptr<Handles> handles) : handles_(std::move(handles))
    {
        const FT_Face face = handles_->face;
        if (!FT_IS_SCALABLE(face))
            throw std::runtime_error("CNAUI: bitmap fonts are not supported");
        family_ = face->family_name != nullptr ? face->family_name : "";
        styleName_ = face->style_name != nullptr ? face->style_name : "";
        italic_ = (face->style_flags & FT_STYLE_FLAG_ITALIC) != 0;
        weight_ = (face->style_flags & FT_STYLE_FLAG_BOLD) != 0 ? 700 : 400;
        const double em = face->units_per_EM;
        metrics_.ascent = face->ascender / em;
        metrics_.descent = -face->descender / em;
        metrics_.lineGap = std::max(0.0, (face->height - (face->ascender - face->descender)) / em);
        metrics_.underlinePosition = -face->underline_position / em;
        metrics_.underlineThickness = std::max<double>(face->underline_thickness / em, 0.04);
        metrics_.xHeight = 0.5;
        if (const auto* os2 = static_cast<const TT_OS2*>(FT_Get_Sfnt_Table(face, FT_SFNT_OS2)); os2 != nullptr && os2->version != 0xFFFF)
        {
            if (os2->usWeightClass >= 100)
                weight_ = os2->usWeightClass;
            if (os2->usWidthClass >= 1 && os2->usWidthClass <= 9)
                widthClass_ = os2->usWidthClass;
            if (os2->version >= 2 && os2->sxHeight > 0)
                metrics_.xHeight = os2->sxHeight / em;
            if (os2->version >= 2 && os2->sCapHeight > 0)
                metrics_.capHeight = os2->sCapHeight / em;
        }
        hb_face_t* hbFace = hb_face_create(handles_->blob, static_cast<unsigned>(face->face_index & 0xFFFF));
        handles_->font = hb_font_create(hbFace);
        hb_face_destroy(hbFace);
        hb_font_set_scale(handles_->font, face->units_per_EM, face->units_per_EM);
        hb_ot_font_set_funcs(handles_->font);
    }

    int FontFace::faceCount() const { return static_cast<int>(handles_->face->num_faces); }

    std::shared_ptr<FontFace> FontFace::synthesized(bool bold, bool slanted) const
    {
        auto copy = std::shared_ptr<FontFace>(new FontFace(*this));
        copy->syntheticBold_ = bold;
        copy->syntheticSlant_ = slanted;
        if (bold)
            copy->weight_ = 700;
        copy->italic_ = copy->italic_ || slanted;
        return copy;
    }

    void FontFace::applySynthesis(double unitsPerEm) const
    {
        FT_Outline& outline = handles_->face->glyph->outline;
        if (syntheticBold_)
            FT_Outline_EmboldenXY(&outline, static_cast<FT_Pos>(unitsPerEm / 28), 0);
        if (syntheticSlant_)
        {
            const FT_Matrix shear{0x10000, 0x3600, 0, 0x10000};
            FT_Outline_Transform(&outline, &shear);
        }
    }

    bool FontFace::hasGlyph(char32_t codePoint) const { return FT_Get_Char_Index(handles_->face, codePoint) != 0; }

    std::vector<ShapedGlyph> FontFace::shape(std::string_view text, int from, int to, std::uint32_t script, bool rightToLeft, double size) const
    {
        static hb_buffer_t* const buffer = hb_buffer_create();
        hb_buffer_clear_contents(buffer);
        hb_buffer_set_cluster_level(buffer, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
        hb_buffer_add_utf8(buffer, text.data(), static_cast<int>(text.size()), static_cast<unsigned>(from), to - from);
        hb_buffer_set_direction(buffer, rightToLeft ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
        hb_buffer_set_script(buffer, static_cast<hb_script_t>(script));
        hb_buffer_set_language(buffer, hb_language_get_default());
        // As measured in JavaFX 21 (KernLab.java among the probes) a text is as wide as its letters one after another:
        // pairs of letters are not moved together and letters are not joined. So the texts of a program take the room
        // that they take in JavaFX.
        static const hb_feature_t plain[] = {{HB_TAG('k', 'e', 'r', 'n'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END},
                                             {HB_TAG('l', 'i', 'g', 'a'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END},
                                             {HB_TAG('c', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END}};
        hb_shape(handles_->font, buffer, plain, 3);

        unsigned count = 0;
        const auto* infos = hb_buffer_get_glyph_infos(buffer, &count);
        const auto* positions = hb_buffer_get_glyph_positions(buffer, &count);
        const double scale = size / handles_->face->units_per_EM;
        std::vector<ShapedGlyph> glyphs;
        glyphs.reserve(count);
        for (unsigned i = 0; i < count; ++i)
            glyphs.push_back({infos[i].codepoint, static_cast<int>(infos[i].cluster), positions[i].x_advance * scale, positions[i].x_offset * scale,
                              -positions[i].y_offset * scale});
        return glyphs;
    }

    GlyphBitmap FontFace::rasterize(std::uint32_t glyph, double pixelSize, int subpixel) const
    {
        const FT_Face face = handles_->face;
        FT_Set_Char_Size(face, 0, static_cast<FT_F26Dot6>(std::lround(pixelSize * 64)), 72, 72);
        GlyphBitmap result;
        if (FT_Load_Glyph(face, glyph, FT_LOAD_TARGET_LIGHT | FT_LOAD_NO_BITMAP) != 0 || face->glyph->format != FT_GLYPH_FORMAT_OUTLINE)
            return result;
        applySynthesis(pixelSize * 64);
        FT_Outline_Translate(&face->glyph->outline, subpixel * 16, 0);
        if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0)
            return result;
        const auto& bitmap = face->glyph->bitmap;
        result.left = face->glyph->bitmap_left;
        result.top = -face->glyph->bitmap_top;
        result.width = static_cast<int>(bitmap.width);
        result.height = static_cast<int>(bitmap.rows);
        for (int y = 0; y < result.height; ++y)
        {
            const auto* row = bitmap.buffer + static_cast<std::ptrdiff_t>(y) * bitmap.pitch;
            result.coverage.insert(result.coverage.end(), row, row + result.width);
        }
        return result;
    }

    Path2D FontFace::outline(std::uint32_t glyph, double size) const
    {
        const FT_Face face = handles_->face;
        struct Sink
        {
            Path2D path;
            double scale;
            bool open = false;
        } sink{{}, size / face->units_per_EM};
        if (FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_BITMAP) != 0 || face->glyph->format != FT_GLYPH_FORMAT_OUTLINE)
            return {};
        applySynthesis(face->units_per_EM);
        FT_Outline_Funcs callbacks{};
        callbacks.move_to = [](const FT_Vector* p, void* user) {
            auto& s = *static_cast<Sink*>(user);
            if (s.open)
                s.path.close();
            s.open = true;
            s.path.moveTo(p->x * s.scale, -p->y * s.scale);
            return 0;
        };
        callbacks.line_to = [](const FT_Vector* p, void* user) {
            auto& s = *static_cast<Sink*>(user);
            s.path.lineTo(p->x * s.scale, -p->y * s.scale);
            return 0;
        };
        callbacks.conic_to = [](const FT_Vector* c, const FT_Vector* p, void* user) {
            auto& s = *static_cast<Sink*>(user);
            s.path.quadTo(c->x * s.scale, -c->y * s.scale, p->x * s.scale, -p->y * s.scale);
            return 0;
        };
        callbacks.cubic_to = [](const FT_Vector* a, const FT_Vector* b, const FT_Vector* p, void* user) {
            auto& s = *static_cast<Sink*>(user);
            s.path.cubicTo(a->x * s.scale, -a->y * s.scale, b->x * s.scale, -b->y * s.scale, p->x * s.scale, -p->y * s.scale);
            return 0;
        };
        FT_Outline_Decompose(&face->glyph->outline, &callbacks, &sink);
        if (sink.open)
            sink.path.close();
        return std::move(sink.path);
    }
}
