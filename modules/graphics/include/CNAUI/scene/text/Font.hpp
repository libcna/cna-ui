// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "CNAUI/detail/EnumClass.hpp"

namespace cnaui::detail
{
    class FontFace;
}

namespace cnaui::scene::text
{
    class FontWeight
    {
    public:
        enum class Value { THIN, EXTRA_LIGHT, LIGHT, NORMAL, MEDIUM, SEMI_BOLD, BOLD, EXTRA_BOLD, BLACK };
        CNAUI_ENUM_CLASS(FontWeight)
        static const FontWeight THIN, EXTRA_LIGHT, LIGHT, NORMAL, MEDIUM, SEMI_BOLD, BOLD, EXTRA_BOLD, BLACK;
        /// 100 to 900
        [[nodiscard]] constexpr int getWeight() const { return (ordinal() + 1) * 100; }
        /// Names such as "Semi Bold" or "Demi Bold", in any case; empty for unknown names.
        [[nodiscard]] static std::optional<FontWeight> findByName(std::string_view name);
        /// The nearest weight.
        [[nodiscard]] static constexpr FontWeight findByWeight(int weight) 
        {
            // In the middle between two weights the lower one wins, except that NORMAL and BOLD are preferred.
            const int index = (weight + (weight == 350 || weight == 650 ? 50 : 49)) / 100 - 1;
            return static_cast<Value>(index < 0 ? 0 : index > 8 ? 8 : index);
        }
    };
    inline constexpr FontWeight FontWeight::THIN{Value::THIN}, FontWeight::EXTRA_LIGHT{Value::EXTRA_LIGHT}, FontWeight::LIGHT{Value::LIGHT}, FontWeight::NORMAL{Value::NORMAL}, FontWeight::MEDIUM{Value::MEDIUM}, FontWeight::SEMI_BOLD{Value::SEMI_BOLD}, FontWeight::BOLD{Value::BOLD}, FontWeight::EXTRA_BOLD{Value::EXTRA_BOLD}, FontWeight::BLACK{Value::BLACK};

    class FontPosture
    {
    public:
        enum class Value { REGULAR, ITALIC };
        CNAUI_ENUM_CLASS(FontPosture)
        static const FontPosture REGULAR, ITALIC;
        /// "Italic", "Regular" or an empty text; empty for unknown names.
        [[nodiscard]] static std::optional<FontPosture> findByName(std::string_view name);
    };
    inline constexpr FontPosture FontPosture::REGULAR{Value::REGULAR}, FontPosture::ITALIC{Value::ITALIC};

    enum class TextAlignment { LEFT, CENTER, RIGHT, JUSTIFY };
    enum class FontSmoothingType { GRAY, LCD };
    enum class TextBoundsType { LOGICAL, VISUAL, LOGICAL_VERTICAL_CENTER };

    /// A font of a certain size; an immutable value.
    ///
    /// Families are looked up among the fonts of the system and those loaded with loadFont(). The
    /// families "System", "SansSerif" and unknown ones give the font that comes with CNAUI
    /// (DejaVu Sans), so text looks the same on every machine by default.
    class Font
    {
    public:
        /// The default font at the default size.
        Font() : Font(DEFAULT_SIZE) {}
        explicit Font(double size) : Font("System", size) {}
        Font(const std::string& family, double size) : Font(family, FontWeight::NORMAL, FontPosture::REGULAR, size) {}

        [[nodiscard]] static Font font(const std::string& family, FontWeight weight, FontPosture posture, double size) { return {family, weight, posture, size}; }
        [[nodiscard]] static Font font(const std::string& family, FontWeight weight, double size) { return {family, weight, FontPosture::REGULAR, size}; }
        [[nodiscard]] static Font font(const std::string& family, FontPosture posture, double size) { return {family, FontWeight::NORMAL, posture, size}; }
        [[nodiscard]] static Font font(const std::string& family, double size) { return {family, size}; }
        [[nodiscard]] static Font font(double size) { return Font(size); }
        [[nodiscard]] static Font getDefault() { return {}; }
        /// Registers a TrueType or OpenType file. Throws std::runtime_error when it cannot be read.
        static Font loadFont(const std::string& path, double size);
        /// One font for each face in the file, such as those of a .ttc collection.
        static std::vector<Font> loadFonts(const std::string& path, double size);
        [[nodiscard]] static std::vector<std::string> getFamilies();
        /// Full names such as "DejaVu Sans Bold", of all families or of one.
        /// @{
        [[nodiscard]] static std::vector<std::string> getFontNames();
        [[nodiscard]] static std::vector<std::string> getFontNames(const std::string& family);
        /// @}

        /// The requested family.
        [[nodiscard]] const std::string& getFamily() const { return family_; }
        /// Full name of the font actually used.
        [[nodiscard]] std::string getName() const;
        [[nodiscard]] std::string getStyle() const;
        [[nodiscard]] double getSize() const { return size_; }
        /// As JavaFX 21 writes it (tools/javafx-probes/FontTextLab): Font[name=System Regular, family=System, style=Regular,
        /// size=13.0].
        [[nodiscard]] std::string toString() const;
        [[nodiscard]] FontWeight getWeight() const { return weight_; }
        [[nodiscard]] FontPosture getPosture() const { return posture_; }
        friend bool operator==(const Font& a, const Font& b) = default;

        /// @internal
        [[nodiscard]] const std::shared_ptr<detail::FontFace>& face() const { return face_; }

        static constexpr double DEFAULT_SIZE = 13.0;

    private:
        Font(const std::string& family, FontWeight weight, FontPosture posture, double size);
        std::string family_;
        FontWeight weight_;
        FontPosture posture_;
        double size_;
        std::shared_ptr<detail::FontFace> face_;
    };
}
