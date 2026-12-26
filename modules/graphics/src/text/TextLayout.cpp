// SPDX-License-Identifier: MIT
#include "CNAUI/detail/text/TextLayout.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/detail/text/FontDatabase.hpp"
#include "CNAUI/detail/text/Unicode.hpp"

namespace cnaui::detail
{
    using scene::text::Font;
    using scene::text::TextAlignment;

    /// A stretch of one font, script and direction.
    struct TextLayout::Item
    {
        int start, end;
        std::shared_ptr<FontFace> face;
        double size;
        int span;
        int level;
        std::vector<Glyph> glyphs; // in logical cluster order; x is not set yet
    };

    namespace
    {
        constexpr std::uint32_t latin = 0x4C61746E; // 'Latn'
        constexpr std::uint32_t boxGlyph = 0xFFFFFFFE; ///< the one glyph of a span with a box

        /// Embedding levels per character: a reduced form of the Unicode bidirectional algorithm
        /// that knows strong characters, numbers and neutrals, but no explicit embeddings.
        std::vector<int> bidiLevels(const std::vector<char32_t>& chars, bool& rightToLeft)
        {
            std::vector<BidiKind> kinds;
            bool anyRight = false;
            rightToLeft = false;
            bool decided = false;
            for (const char32_t c : chars)
            {
                kinds.push_back(bidiKind(c));
                anyRight = anyRight || kinds.back() == BidiKind::Right;
                if (!decided && (kinds.back() == BidiKind::Left || kinds.back() == BidiKind::Right))
                {
                    decided = true;
                    rightToLeft = kinds.back() == BidiKind::Right;
                }
            }
            const int base = rightToLeft ? 1 : 0;
            std::vector<int> levels(chars.size(), base);
            if (!anyRight)
                return levels;
            // Numbers follow the direction of the strong character before them.
            BidiKind strong = rightToLeft ? BidiKind::Right : BidiKind::Left;
            std::vector<BidiKind> outer(chars.size());
            for (std::size_t i = 0; i < chars.size(); ++i)
            {
                if (kinds[i] == BidiKind::Left || kinds[i] == BidiKind::Right)
                    strong = kinds[i];
                outer[i] = kinds[i] == BidiKind::Number ? strong : kinds[i];
            }
            for (std::size_t i = 0; i < chars.size();)
            {
                if (kinds[i] != BidiKind::Neutral)
                {
                    const bool right = outer[i] == BidiKind::Right;
                    levels[i] = kinds[i] == BidiKind::Number && right ? 2 : right ? 1 : rightToLeft ? 2 : 0;
                    ++i;
                    continue;
                }
                std::size_t end = i;
                while (end < chars.size() && kinds[end] == BidiKind::Neutral)
                    ++end;
                const BidiKind paragraph = rightToLeft ? BidiKind::Right : BidiKind::Left;
                const BidiKind before = i > 0 ? outer[i - 1] : paragraph, after = end < chars.size() ? outer[end] : paragraph;
                const BidiKind direction = before == after ? before : paragraph;
                for (; i < end; ++i)
                    levels[i] = direction == BidiKind::Right ? 1 : rightToLeft ? 2 : 0;
            }
            return levels;
        }
    }

    TextLayout::TextLayout(const std::vector<Span>& given, const Options& options)
    {
        const std::vector<Span> spans = given.empty() ? std::vector<Span>{Span{"", Font()}} : given;
        std::vector<int> spanStarts;
        for (const auto& span : spans)
        {
            spanStarts.push_back(static_cast<int>(text_.size()));
            // A box takes one position, as a node does in a TextFlow of JavaFX.
            text_ += span.box ? std::string_view("\x1A") : std::string_view(span.text);
        }
        for (int start = 0;;)
        {
            const auto found = text_.find_first_of("\r\n", static_cast<std::size_t>(start));
            const int end = found == std::string::npos ? static_cast<int>(text_.size()) : static_cast<int>(found);
            const int next = found == std::string::npos ? end : nextGrapheme(text_, end);
            layoutParagraph(start, end, next, spans, spanStarts, options);
            if (found == std::string::npos)
                break;
            lines_.back().hardBreak = true;
            start = next;
        }
        for (std::size_t i = 0; i < lines_.size(); ++i)
        {
            lines_[i].y = height_ + (i > 0 ? options.lineSpacing : 0);
            height_ = lines_[i].y + lines_[i].height;
            width_ = std::max(width_, lines_[i].width);
        }
        align(options);
    }

    void TextLayout::layoutParagraph(int start, int end, int next, const std::vector<Span>& spans, const std::vector<int>& spanStarts, const Options& options)
    {
        const auto spanAt = [&](int position) {
            const auto it = std::upper_bound(spanStarts.begin(), spanStarts.end(), position);
            return static_cast<int>(it - spanStarts.begin()) - 1;
        };
        std::vector<char32_t> chars;
        std::vector<int> offsets;
        for (int at = start; at < end;)
        {
            const auto [c, n] = decodeAt(text_, at);
            chars.push_back(spans[static_cast<std::size_t>(spanAt(at))].box ? U'\uFFFC' : c);
            offsets.push_back(at);
            at += n;
        }
        offsets.push_back(end);
        bool rightToLeft = false;
        const std::vector<int> levels = bidiLevels(chars, rightToLeft);

        // Split into items.
        std::vector<Item> items;
        std::vector<std::uint32_t> scripts;
        for (std::size_t i = 0; i < chars.size(); ++i)
        {
            const int span = spanAt(offsets[i]);
            const Font& font = spans[static_cast<std::size_t>(span)].font;
            if (spans[static_cast<std::size_t>(span)].box)
            {
                items.push_back({offsets[i], offsets[i + 1], nullptr, font.getSize(), span, levels[i], {}});
                scripts.push_back(0);
                continue;
            }
            const std::uint32_t script = scriptOf(chars[i]);
            const bool attached = !items.empty() && chars[i] >= 0x300 && nextGrapheme(text_, offsets[i - 1]) > offsets[i];
            const bool tab = chars[i] == '\t', afterTab = i > 0 && chars[i - 1] == '\t';
            auto face = attached ? items.back().face : FontDatabase::instance().faceFor(font.face(), chars[i]);
            // A blank stays in the font of its neighbour rather than starting a new item.
            if (!items.empty() && isSpace(chars[i]) && items.back().span == span)
                face = items.back().face;
            const bool same = !items.empty() && items.back().face && items.back().span == span && items.back().level == levels[i] && items.back().face == face && !tab && !afterTab &&
                              (script == 0 || scripts.back() == 0 || script == scripts.back());
            if (same)
            {
                items.back().end = offsets[i + 1];
                if (scripts.back() == 0)
                    scripts.back() = script;
                continue;
            }
            items.push_back({offsets[i], offsets[i + 1], face, font.getSize(), span, levels[i], {}});
            scripts.push_back(script);
        }
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            Item& item = items[i];
            if (!item.face)
            {
                item.glyphs.push_back({boxGlyph, item.start, item.end, 0, 0, spans[static_cast<std::size_t>(item.span)].box->width, 0});
                continue;
            }
            if (text_[static_cast<std::size_t>(item.start)] == '\t')
            {
                item.glyphs.push_back({0xFFFFFFFF, item.start, item.end, 0, 0, 0, 0});
                continue;
            }
            auto shaped = item.face->shape(text_, item.start, item.end, scripts[i] != 0 ? scripts[i] : latin, item.level % 2 != 0, item.size);
            if (item.level % 2 != 0)
                std::ranges::reverse(shaped); // back to logical order
            for (std::size_t g = 0; g < shaped.size(); ++g)
            {
                std::size_t following = g + 1;
                while (following < shaped.size() && shaped[following].cluster == shaped[g].cluster)
                    ++following;
                const int clusterEnd = following < shaped.size() ? shaped[following].cluster : item.end;
                item.glyphs.push_back({shaped[g].glyph, shaped[g].cluster, clusterEnd, shaped[g].offsetX, shaped[g].offsetY, shaped[g].advance, 0});
            }
        }

        // Fill lines.
        const double limit = options.wrappingWidth > 0 ? options.wrappingWidth + 0.01 : INFINITY;
        double tabWidth = 0;
        if (std::ranges::find(chars, U'\t') != chars.end())
        {
            const Font& font = spans[static_cast<std::size_t>(spanAt(start))].font;
            for (const auto& glyph : font.face()->shape(" ", 0, 1, latin, false, font.getSize()))
                tabWidth += options.tabSize * glyph.advance;
        }
        struct Place
        {
            std::size_t item = 0, glyph = 0;
        };
        const auto finishLine = [&](Place from, Place to, int lineStart, int lineEnd, int lineNext, double tabOrigin) {
            Line line{lineStart, lineEnd, lineNext, 0, 0, 0, 0, 0, false, rightToLeft, {}};
            double descent = 0, gap = 0;
            const auto extend = [&](const FontFace& face, double size) {
                line.ascent = std::max(line.ascent, face.metrics().ascent * size);
                descent = std::max(descent, face.metrics().descent * size);
                gap = std::max(gap, face.metrics().lineGap * size);
            };
            // A line of boxes alone is as high as they are.
            if (const Span& first = spans[static_cast<std::size_t>(spanAt(lineStart))]; !first.box)
                extend(*first.font.face(), first.font.getSize());
            std::vector<int> runLevels;
            for (std::size_t i = from.item; i <= to.item && i < items.size(); ++i)
            {
                const auto& item = items[i];
                const std::size_t a = i == from.item ? from.glyph : 0, b = i == to.item ? to.glyph : item.glyphs.size();
                if (a >= b)
                    continue;
                if (item.face)
                    extend(*item.face, item.size);
                else
                {
                    const auto& box = *spans[static_cast<std::size_t>(item.span)].box;
                    line.ascent = std::max(line.ascent, box.ascent);
                    descent = std::max(descent, box.descent);
                }
                line.runs.push_back({item.face, item.size, item.span, item.level % 2 != 0, 0, 0, {item.glyphs.begin() + static_cast<std::ptrdiff_t>(a), item.glyphs.begin() + static_cast<std::ptrdiff_t>(b)}});
                runLevels.push_back(item.level);
            }
            // Rule L2: reverse every stretch of runs at or above each level, from the highest down.
            for (int level = runLevels.empty() ? 0 : std::ranges::max(runLevels); level > 0; --level)
                for (std::size_t i = 0; i < runLevels.size();)
                {
                    if (runLevels[i] < level)
                    {
                        ++i;
                        continue;
                    }
                    std::size_t j = i;
                    while (j < runLevels.size() && runLevels[j] >= level)
                        ++j;
                    std::reverse(line.runs.begin() + static_cast<std::ptrdiff_t>(i), line.runs.begin() + static_cast<std::ptrdiff_t>(j));
                    std::reverse(runLevels.begin() + static_cast<std::ptrdiff_t>(i), runLevels.begin() + static_cast<std::ptrdiff_t>(j));
                    i = j;
                }
            double pen = 0;
            for (auto& run : line.runs)
            {
                run.x = pen;
                if (run.rightToLeft)
                    std::ranges::reverse(run.glyphs);
                for (auto& glyph : run.glyphs)
                {
                    if (glyph.id == 0xFFFFFFFF)
                        glyph.advance = tabWidth > 0 ? (std::floor((pen - tabOrigin) / tabWidth + 1e-6) + 1) * tabWidth - (pen - tabOrigin) : 0;
                    glyph.origin = pen;
                    glyph.x += pen;
                    pen += glyph.advance;
                }
                run.width = pen - run.x;
            }
            line.width = pen;
            line.height = line.ascent + descent + gap;
            lines_.push_back(std::move(line));
        };

        Place lineStart, lastBreak;
        int lineStartOffset = start, lastBreakOffset = -1;
        double width = 0, widthAtBreak = 0;
        std::size_t character = 0;
        for (std::size_t i = 0; i < items.size(); ++i)
            for (std::size_t g = 0; g < items[i].glyphs.size(); ++g)
            {
                Glyph& glyph = items[i].glyphs[g];
                while (offsets[character] < glyph.cluster)
                    ++character;
                const bool clusterStart = g == 0 || items[i].glyphs[g - 1].cluster != glyph.cluster;
                if (clusterStart && character > 0 && glyph.cluster > lineStartOffset && canBreakBetween(chars[character - 1], chars[character]))
                {
                    lastBreak = {i, g};
                    lastBreakOffset = glyph.cluster;
                    widthAtBreak = width;
                }
                double advance = glyph.advance;
                if (glyph.id == 0xFFFFFFFF && tabWidth > 0)
                    advance = (std::floor(width / tabWidth + 1e-6) + 1) * tabWidth - width;
                // Blanks may hang over the end of the line.
                if (width + advance > limit && clusterStart && glyph.cluster > lineStartOffset && !isSpace(chars[character]))
                {
                    if (lastBreakOffset < 0) // a word longer than the line: break inside it
                    {
                        lastBreak = {i, g};
                        lastBreakOffset = glyph.cluster;
                        widthAtBreak = width;
                    }
                    finishLine(lineStart, lastBreak, lineStartOffset, lastBreakOffset, lastBreakOffset, 0);
                    lineStart = lastBreak;
                    lineStartOffset = lastBreakOffset;
                    width -= widthAtBreak;
                    lastBreakOffset = -1;
                }
                width += advance;
            }
        finishLine(lineStart, {items.size(), 0}, lineStartOffset, end, next, 0);
    }

    void TextLayout::align(const Options& options)
    {
        const double available = options.wrappingWidth > 0 ? options.wrappingWidth : width_;
        for (auto& line : lines_)
        {
            // Blanks at a soft break do not count for the position of the line.
            double visible = line.width;
            if (!line.hardBreak && options.wrappingWidth > 0)
                for (auto run = line.runs.rbegin(); run != line.runs.rend() && !line.rightToLeft; ++run)
                {
                    bool more = true;
                    for (auto glyph = run->glyphs.rbegin(); glyph != run->glyphs.rend() && (more = isSpace(decodeAt(text_, glyph->cluster).value)); ++glyph)
                        visible -= glyph->advance;
                    if (!more)
                        break;
                }
            auto alignment = options.alignment;
            const bool last = &line == &lines_.back() || line.hardBreak;
            if (alignment == TextAlignment::JUSTIFY && !last && !line.rightToLeft && visible < available)
            {
                int gaps = 0;
                const auto isGap = [&](const Glyph& glyph) { return glyph.origin < visible - 1e-6 && isSpace(decodeAt(text_, glyph.cluster).value); };
                for (const auto& run : line.runs)
                    gaps += static_cast<int>(std::ranges::count_if(run.glyphs, isGap));
                const double extra = gaps > 0 ? (available - visible) / gaps : 0;
                double shift = 0;
                for (auto& run : line.runs)
                {
                    run.x += shift;
                    const double before = shift;
                    for (auto& glyph : run.glyphs)
                    {
                        const bool gap = isGap(glyph);
                        glyph.origin += shift;
                        glyph.x += shift;
                        if (gap)
                        {
                            glyph.advance += extra;
                            shift += extra;
                            visible += extra;
                        }
                    }
                    run.width += shift - before;
                }
                line.width += shift;
                continue;
            }
            if (alignment == TextAlignment::JUSTIFY)
                alignment = TextAlignment::LEFT;
            if (line.rightToLeft && alignment == TextAlignment::LEFT && options.wrappingWidth > 0)
                alignment = TextAlignment::RIGHT;
            line.x = alignment == TextAlignment::CENTER ? (available - visible) / 2 : alignment == TextAlignment::RIGHT ? available - visible : 0;
        }
        if (options.wrappingWidth > 0)
        {
            width_ = 0;
            for (const auto& line : lines_)
                width_ = std::max(width_, line.x + std::min(line.width, options.wrappingWidth));
        }
    }

    int TextLayout::lineOf(int index) const
    {
        for (std::size_t i = 0; i + 1 < lines_.size(); ++i)
            if (index < lines_[i].next)
                return static_cast<int>(i);
        return static_cast<int>(lines_.size()) - 1;
    }

    TextLayout::Hit TextLayout::hitTest(double x, double y) const
    {
        std::size_t n = 0;
        while (n + 1 < lines_.size() && y >= lines_[n + 1].y)
            ++n;
        const Line& line = lines_[n];
        x -= line.x;
        const int softEnd = n + 1 < lines_.size() && !line.hardBreak && line.end > line.start ? previousGrapheme(text_, line.end) : line.end;
        if (line.runs.empty())
            return {line.start, line.start};
        const auto at = [&](int start, int end, bool secondHalf) { return Hit{start, std::min(secondHalf ? end : start, softEnd)}; };
        for (const auto& run : line.runs)
            for (std::size_t g = 0; g < run.glyphs.size(); ++g)
            {
                // Several glyphs can form a cluster, and a cluster can hold several characters.
                std::size_t last = g;
                while (last + 1 < run.glyphs.size() && run.glyphs[last + 1].cluster == run.glyphs[g].cluster)
                    ++last;
                const auto& first = run.glyphs[g];
                const double from = first.origin, to = run.glyphs[last].origin + run.glyphs[last].advance;
                g = last;
                if (x >= to && !(&run == &line.runs.back() && last + 1 == run.glyphs.size()))
                    continue;
                std::vector<int> stops{first.cluster};
                while (stops.back() < first.clusterEnd)
                    stops.push_back(nextGrapheme(text_, stops.back()));
                const auto count = static_cast<double>(stops.size() - 1);
                double t = to > from ? std::clamp((x - from) / (to - from), 0.0, 1.0) : 0.0;
                if (run.rightToLeft)
                    t = 1 - t;
                const double part = std::min(t * count, count - 1e-9);
                const auto k = static_cast<std::size_t>(part);
                return at(stops[k], stops[k + 1], part - static_cast<double>(k) >= 0.5);
            }
        return {line.start, line.start};
    }

    double TextLayout::caretX(const Line& line, int index) const
    {
        for (const auto& run : line.runs)
            for (std::size_t g = 0; g < run.glyphs.size(); ++g)
            {
                const auto& glyph = run.glyphs[g];
                if (index < glyph.cluster || index >= glyph.clusterEnd || (g > 0 && run.glyphs[g - 1].cluster == glyph.cluster))
                    continue;
                double width = 0;
                for (std::size_t k = g; k < run.glyphs.size() && run.glyphs[k].cluster == glyph.cluster; ++k)
                    width += run.glyphs[k].advance;
                int stops = 0, before = 0;
                for (int at = glyph.cluster; at < glyph.clusterEnd; at = nextGrapheme(text_, at), ++stops)
                    before += at < index ? 1 : 0;
                const double part = width * before / std::max(1, stops);
                return line.x + glyph.origin + (run.rightToLeft ? width - part : part);
            }
        // After the last character, in the direction of the paragraph.
        if (line.rightToLeft)
            return line.x;
        return line.x + line.width;
    }

    Bounds TextLayout::caret(int index) const
    {
        const Line& line = lines_[static_cast<std::size_t>(lineOf(index))];
        return {caretX(line, index), line.y, 0, line.height};
    }

    std::vector<Bounds> TextLayout::range(int start, int end) const
    {
        std::vector<Bounds> result;
        for (const auto& line : lines_)
        {
            if (end <= line.start || start >= line.next)
                continue;
            for (const auto& run : line.runs)
            {
                double from = INFINITY, to = -INFINITY;
                for (const auto& glyph : run.glyphs)
                {
                    if (glyph.clusterEnd <= start || glyph.cluster >= end)
                        continue;
                    double a = glyph.origin, b = a + glyph.advance;
                    // Selection boundaries inside a ligature.
                    if ((start > glyph.cluster || end < glyph.clusterEnd) && glyph.advance > 0)
                    {
                        const double p = start > glyph.cluster ? caretX(line, start) - line.x : run.rightToLeft ? b : a;
                        const double q = end < glyph.clusterEnd ? caretX(line, end) - line.x : run.rightToLeft ? a : b;
                        a = std::min(p, q);
                        b = std::max(p, q);
                    }
                    from = std::min(from, a);
                    to = std::max(to, b);
                }
                if (to <= from)
                    continue;
                const Bounds box(line.x + from, line.y, to - from, line.height);
                if (!result.empty() && result.back().getMinY() == box.getMinY() && std::abs(result.back().getMaxX() - box.getMinX()) < 0.01)
                    result.back() = result.back().united(box);
                else
                    result.push_back(box);
            }
        }
        return result;
    }

    std::vector<Bounds> TextLayout::underline(int start, int end) const
    {
        std::vector<Bounds> result;
        for (const auto& line : lines_)
            for (const auto& run : line.runs)
            {
                if (run.glyphs.empty() || !run.face)
                    continue;
                const auto [first, last] = std::ranges::minmax(run.glyphs, {}, &Glyph::cluster);
                const auto& m = run.face->metrics();
                for (const auto& box : range(std::max(start, first.cluster), std::min(end, last.clusterEnd)))
                    if (box.getMinY() == line.y)
                        result.emplace_back(box.getMinX(), line.y + line.ascent + m.underlinePosition * run.size, box.getWidth(), m.underlineThickness * run.size);
            }
        return result;
    }

    void TextLayout::paint(Painter& painter, double x, double y, const scene::paint::Paint& paint, bool underline, bool strikethrough) const
    {
        paintSpan(painter, -1, x, y, paint, underline, strikethrough);
    }

    void TextLayout::paintSpan(Painter& painter, int span, double x, double y, const scene::paint::Paint& paint, bool underline, bool strikethrough) const
    {
        const Bounds area(x, y, width_, height_);
        for (const auto& line : lines_)
        {
            if (painter.isHidden({x + line.x - 4, y + line.y - 4, line.width + 8, line.height + 8}))
                continue;
            const double baseline = y + line.y + line.ascent;
            for (const auto& run : line.runs)
            {
                if ((span >= 0 && run.span != span) || !run.face)
                    continue;
                for (const auto& glyph : run.glyphs)
                    if (glyph.id != 0xFFFFFFFF)
                        painter.drawGlyph(run.face, glyph.id, run.size, x + line.x + glyph.x, baseline + glyph.offsetY, paint, area);
                const auto& m = run.face->metrics();
                const double thickness = std::max(1.0 / std::max(painter.deviceScale(), 0.01), m.underlineThickness * run.size);
                if (underline)
                    painter.fillRect({x + line.x + run.x, std::round(baseline + m.underlinePosition * run.size), run.width, thickness}, paint, area);
                if (strikethrough)
                    painter.fillRect({x + line.x + run.x, std::round(baseline - m.xHeight * run.size / 2), run.width, thickness}, paint, area);
            }
        }
    }

    Path2D TextLayout::outline(int span, double x, double y, bool underline, bool strikethrough) const
    {
        Path2D result;
        for (const auto& line : lines_)
            for (const auto& run : line.runs)
            {
                if ((span >= 0 && run.span != span) || !run.face)
                    continue;
                const double baseline = y + line.y + line.ascent;
                for (const auto& glyph : run.glyphs)
                    if (glyph.id != 0xFFFFFFFF)
                        result.append(run.face->outline(glyph.id, run.size), Matrix::translation(x + line.x + glyph.x, baseline + glyph.offsetY));
                const auto& m = run.face->metrics();
                const double thickness = m.underlineThickness * run.size;
                if (underline)
                    result.addRect({x + line.x + run.x, baseline + m.underlinePosition * run.size, run.width, thickness});
                if (strikethrough)
                    result.addRect({x + line.x + run.x, baseline - m.xHeight * run.size / 2, run.width, thickness});
            }
        return result;
    }

    double TextLayout::measure(const std::string& text, const Font& font) { return TextLayout(text, font).width(); }

    double TextLayout::lineHeight(const Font& font) { return font.face()->metrics().lineHeight() * font.getSize(); }

    // As measured in JavaFX 21 for many sizes of several fonts (LineLab2.java and LineLab3.java among the probes): the
    // text of a control is centred on the height of its capital letters, with as much above them as there is below the
    // baseline, and every part counts in whole pixels, a quarter of a pixel being enough for the next one. So a line is
    // 16 high with its baseline at 13 in DejaVu Sans of 13 pixels, and 14 with 11 at 10 pixels.
    TextLayout::ControlLine TextLayout::controlLine(const Font& font)
    {
        const auto& metrics = font.face()->metrics();
        const double size = font.getSize();
        const auto whole = [](double value) { return std::floor(value + 0.75); };
        // A font that does not tell the height of its capital letters: DejaVu Sans has 0.729 of the size.
        const double capitals = whole((metrics.capHeight > 0 ? metrics.capHeight : 0.729) * size), below = whole(metrics.descent * size);
        return {capitals + 2 * below, capitals + below, whole(metrics.lineGap * size)};
    }

    std::string truncateText(const std::string& text, const Font& font, double width, const std::string& ellipsis, Truncate where, bool atWords, double cutMargin)
    {
        if (TextLayout::measure(text, font) <= width + 0.01)
            return text;
        // With a margin, as JavaFX measures it, the cut must fit exactly: 2 lies between 1.9993 and 2.0062 there. JavaFX 21 keeps
        // the margin only for a cut at the end (tools/javafx-probes/OverrunLab): in the middle and at the start the text may
        // fill the whole width.
        const double whole = width;
        if (where != Truncate::End)
            cutMargin = 0;
        const double slack = cutMargin > 0 ? 1e-9 : 0.01;
        width -= cutMargin;
        const double room = width - TextLayout::measure(ellipsis, font);
        if (room < 0)
            return TextLayout::measure(ellipsis, font) <= width + slack ? ellipsis : std::string();
        std::vector<int> stops{0};
        while (stops.back() < static_cast<int>(text.size()))
            stops.push_back(nextGrapheme(text, stops.back()));
        const std::size_t total = stops.size() - 1;
        const auto head = [&](std::size_t n) { return text.substr(0, static_cast<std::size_t>(stops[n])); };
        const auto tail = [&](std::size_t n) { return text.substr(static_cast<std::size_t>(stops[total - n])); };
        const auto build = [&](std::size_t kept) {
            switch (where)
            {
            case Truncate::Start:
                return ellipsis + tail(kept);
            case Truncate::Center:
                return head(kept - kept / 2) + ellipsis + tail(kept / 2);
            default:
                return head(kept) + ellipsis;
            }
        };
        std::size_t low = 0, high = total; // keep "low" fitting
        while (low + 1 < high)
        {
            const std::size_t middle = (low + high) / 2;
            (TextLayout::measure(build(middle), font) <= width + slack ? low : high) = middle;
        }
        if (atWords)
        {
            // As JavaFX 21 cuts at words (tools/javafx-probes/OverrunLab): a cut in the middle of a word at the end (or the
            // start) first takes the whole word, if the text then fits the whole width, without the margin; otherwise, and
            // always in the middle, the part before the ellipsis goes back to the end of its last whole word and the part after
            // it forward to the start of its first whole word; spaces beside the ellipsis go. Where a part keeps no word, the
            // cut stays in it.
            const int size = static_cast<int>(text.size());
            const auto inWord = [&](int cut) {
                return cut > 0 && cut < size && isWordCharacter(decodeAt(text, cut).value) && isWordCharacter(decodeAt(text, previousGrapheme(text, cut)).value);
            };
            if (where == Truncate::End && inWord(stops[low]))
            {
                int end = stops[low];
                while (end < size && isWordCharacter(decodeAt(text, end).value))
                    end = nextGrapheme(text, end);
                if (std::string longer = text.substr(0, static_cast<std::size_t>(end)) + ellipsis; TextLayout::measure(longer, font) <= whole + slack)
                    return longer;
            }
            if (where == Truncate::Start && inWord(stops[total - low]))
            {
                if (std::string longer = ellipsis + text.substr(static_cast<std::size_t>(previousWord(text, stops[total - low]))); TextLayout::measure(longer, font) <= whole + slack)
                    return longer;
            }
            const auto wordEnd = [&](int cut) {
                if (inWord(cut))
                    cut = previousWord(text, cut);
                while (cut > 0 && isSpace(decodeAt(text, previousGrapheme(text, cut)).value))
                    cut = previousGrapheme(text, cut);
                return cut;
            };
            const auto wordStart = [&](int cut) {
                if (inWord(cut))
                    while (cut < size && isWordCharacter(decodeAt(text, cut).value))
                        cut = nextGrapheme(text, cut);
                while (cut < size && isSpace(decodeAt(text, cut).value))
                    cut = nextGrapheme(text, cut);
                return cut;
            };
            const auto before = [&](std::size_t kept) {
                const int cut = wordEnd(stops[kept]);
                return cut > 0 ? text.substr(0, static_cast<std::size_t>(cut)) : head(kept);
            };
            const auto after = [&](std::size_t kept) {
                const int cut = wordStart(stops[total - kept]);
                return cut < size ? text.substr(static_cast<std::size_t>(cut)) : tail(kept);
            };
            switch (where)
            {
            case Truncate::Start:
                return ellipsis + after(low);
            case Truncate::Center:
                return before(low - low / 2) + ellipsis + after(low / 2);
            default:
                if (const int cut = wordEnd(stops[low]); cut > 0)
                    return text.substr(0, static_cast<std::size_t>(cut)) + ellipsis;
            }
        }
        return build(low);
    }
}
