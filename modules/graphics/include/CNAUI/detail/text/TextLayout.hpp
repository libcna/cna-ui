// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/detail/text/FontFace.hpp"
#include "CNAUI/scene/text/Font.hpp"

namespace cnaui::detail
{
    /// Text broken into lines of positioned glyphs. All indices are byte offsets into text().
    class TextLayout
    {
    public:
        struct Span
        {
            std::string text;
            scene::text::Font font;
            /// A node in a TextFlow: as wide as `width`, standing on the baseline with `ascent` above it and `descent`
            /// below.
            struct Box
            {
                double width = 0, ascent = 0, descent = 0;
            };
            /// If set, the span is a node rather than text: one position long whatever `text` is, breaking lines as a
            /// letter does (as the object replacement character U+FFFC), drawn by nobody here.
            std::optional<Box> box = std::nullopt;
        };
        struct Options
        {
            double wrappingWidth = 0; ///< 0: only line breaks in the text end a line
            scene::text::TextAlignment alignment = scene::text::TextAlignment::LEFT;
            double lineSpacing = 0;
            int tabSize = 8;
            friend bool operator==(const Options&, const Options&) = default;
        };
        struct Glyph
        {
            std::uint32_t id;
            int cluster, clusterEnd;
            double x, offsetY, advance; ///< x is relative to the line's origin and includes the offset
            double origin;              ///< x without the glyph's own offset
        };
        struct Run
        {
            std::shared_ptr<FontFace> face; ///< null for a span with a box
            double size;
            int span;
            bool rightToLeft;
            double x, width;
            std::vector<Glyph> glyphs;
        };
        struct Line
        {
            int start, end;      ///< without the line break character
            int next;            ///< start of the following line
            double x, y, width;  ///< y is the top
            double ascent, height;
            bool hardBreak;      ///< ended by a line break in the text
            bool rightToLeft;
            std::vector<Run> runs; ///< in visual order
        };
        struct Hit
        {
            int index;     ///< start of the character at the point
            int insertion; ///< the caret position nearest to the point
        };

        TextLayout() : TextLayout(std::vector<Span>{}, Options()) {}
        TextLayout(const std::string& text, const scene::text::Font& font) : TextLayout(text, font, Options()) {}
        TextLayout(const std::string& text, const scene::text::Font& font, const Options& options) : TextLayout({Span{text, font}}, options) {}
        TextLayout(const std::vector<Span>& spans, const Options& options);

        [[nodiscard]] const std::string& text() const { return text_; }
        [[nodiscard]] const std::vector<Line>& lines() const { return lines_; }
        [[nodiscard]] double width() const { return width_; }
        [[nodiscard]] double height() const { return height_; }
        [[nodiscard]] double baseline() const { return lines_.front().ascent; }

        [[nodiscard]] Hit hitTest(double x, double y) const;
        [[nodiscard]] int lineOf(int index) const;
        /// Zero-width box of the caret before @p index.
        [[nodiscard]] Bounds caret(int index) const;
        [[nodiscard]] std::vector<Bounds> range(int start, int end) const;
        /// Where the lines below a range are.
        [[nodiscard]] std::vector<Bounds> underline(int start, int end) const;

        void paint(Painter& painter, double x, double y, const scene::paint::Paint& paint, bool underline = false, bool strikethrough = false) const;
        /// Paints the spans whose index satisfies the caller's choice; used by TextFlow.
        void paintSpan(Painter& painter, int span, double x, double y, const scene::paint::Paint& paint, bool underline, bool strikethrough) const;

        /// The letters and lines of a span as a figure; -1: of all spans.
        [[nodiscard]] Path2D outline(int span, double x, double y, bool underline = false, bool strikethrough = false) const;

        /// Width of a single line of text.
        [[nodiscard]] static double measure(const std::string& text, const scene::text::Font& font);
        [[nodiscard]] static double lineHeight(const scene::text::Font& font);
        /// The line of the text of a control, in whole pixels: its height, where its baseline is, and the room between
        /// two lines.
        struct ControlLine
        {
            double height = 0, baseline = 0, gap = 0;
        };
        [[nodiscard]] static ControlLine controlLine(const scene::text::Font& font);

    private:
        struct Item;
        void layoutParagraph(int start, int end, int next, const std::vector<Span>& spans, const std::vector<int>& spanStarts, const Options& options);
        void align(const Options& options);
        [[nodiscard]] double caretX(const Line& line, int index) const;

        std::string text_;
        std::vector<Line> lines_;
        double width_ = 0, height_ = 0;
    };

    /// Shortens @p text to @p width with an ellipsis at the end, the start or in the middle.
    enum class Truncate { End, Start, Center, None };
    /// @param cutMargin what a cut text needs beside its width: a labelled control of JavaFX 21 wants 2
    ///        (tools/javafx-probes/EllipsisWidth2Lab); a text that is not cut needs none.
    [[nodiscard]] std::string truncateText(const std::string& text, const scene::text::Font& font, double width, const std::string& ellipsis, Truncate where, bool atWords,
                                           double cutMargin = 0);
}
