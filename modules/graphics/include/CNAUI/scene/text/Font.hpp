// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>
#include <vector>

namespace cnaui::detail
{
    class FontFace;
}

namespace cnaui::scene::text
{
    enum class FontWeight
    {
        THIN = 100, EXTRA_LIGHT = 200, LIGHT = 300, NORMAL = 400, MEDIUM = 500, SEMI_BOLD = 600, BOLD = 700, EXTRA_BOLD = 800, BLACK = 900
    };
    enum class FontPosture { REGULAR, ITALIC };
    enum class TextAlignment { LEFT, CENTER, RIGHT, JUSTIFY };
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
        [[nodiscard]] static std::vector<std::string> getFamilies();

        /// The requested family.
        [[nodiscard]] const std::string& getFamily() const { return family_; }
        /// Full name of the font actually used.
        [[nodiscard]] std::string getName() const;
        [[nodiscard]] std::string getStyle() const;
        [[nodiscard]] double getSize() const { return size_; }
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
