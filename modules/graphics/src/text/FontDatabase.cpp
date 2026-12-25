// SPDX-License-Identifier: MIT
#include "CNAUI/detail/text/FontDatabase.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <set>

#include "BundledFonts.hpp"
#include "CNAUI/scene/text/Font.hpp"

#include "CNAUI/detail/JavaFormat.hpp"

namespace cnaui::detail
{
    namespace
    {
        constexpr const char* bundledFamily = "DejaVu Sans";

        std::string lower(std::string text)
        {
            std::ranges::transform(text, text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        std::vector<std::filesystem::path> fontDirectories()
        {
            std::vector<std::filesystem::path> result;
            const auto fromHome = [&](const char* variable, const char* tail) {
                if (const char* home = std::getenv(variable); home != nullptr && *home != '\0')
                    result.push_back(std::filesystem::path(home) / tail);
            };
#if defined(_WIN32)
            fromHome("WINDIR", "Fonts");
            fromHome("LOCALAPPDATA", "Microsoft/Windows/Fonts");
#elif defined(__APPLE__)
            result = {"/System/Library/Fonts", "/Library/Fonts"};
            fromHome("HOME", "Library/Fonts");
#else
            fromHome("HOME", ".local/share/fonts");
            fromHome("HOME", ".fonts");
            result.insert(result.end(), {"/usr/local/share/fonts", "/usr/share/fonts"});
#endif
            return result;
        }
    }

    std::string fullName(const FontFace& face)
    {
        const auto& style = face.styleName();
        return style.empty() || lower(style) == "regular" || lower(style) == "book" ? face.family() : face.family() + " " + style;
    }

    FontDatabase& FontDatabase::instance()
    {
        static FontDatabase database;
        return database;
    }

    FontDatabase::FontDatabase()
    {
        for (const auto data : {bundledRegular(), bundledBold()})
        {
            const auto face = FontFace::fromMemory(data.data(), data.size());
            entries_.push_back({"", 0, face->family(), face->weight(), face->italic(), face, fullName(*face), face->widthClass()});
        }
    }

    void FontDatabase::scan()
    {
        if (scanned_)
            return;
        scanned_ = true;
        std::vector<std::string> files;
        for (const auto& directory : fontDirectories())
        {
            std::error_code error;
            for (auto it = std::filesystem::recursive_directory_iterator(directory, std::filesystem::directory_options::skip_permission_denied, error);
                 !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error))
            {
                const std::string extension = lower(it->path().extension().string());
                if (extension == ".ttf" || extension == ".otf" || extension == ".ttc")
                    files.push_back(it->path().string());
            }
        }
        std::ranges::sort(files); // the same choice on every run
        for (const auto& file : files)
        {
            try
            {
                int count = 1;
                for (int i = 0; i < count; ++i)
                {
                    const auto face = FontFace::fromFile(file, i);
                    count = face->faceCount();
                    entries_.push_back({file, i, face->family(), face->weight(), face->italic(), nullptr, fullName(*face), face->widthClass()});
                }
            }
            catch (const std::exception&)
            {
                // A damaged font file must not keep the application from running.
            }
        }
    }

    std::shared_ptr<FontFace> FontDatabase::open(Entry& entry)
    {
        if (!entry.face)
            entry.face = FontFace::fromFile(entry.path, entry.index);
        return entry.face;
    }

    std::shared_ptr<FontFace> FontDatabase::load(const std::string& path, int index)
    {
        const auto face = FontFace::fromFile(path, index);
        entries_.insert(entries_.begin(), {path, index, face->family(), face->weight(), face->italic(), face, fullName(*face)});
        found_.clear();
        fallbacks_.clear();
        return face;
    }

    std::shared_ptr<FontFace> FontDatabase::match(const std::string& family, int weight, bool italic)
    {
        Entry* best = nullptr;
        int bestScore = 0;
        for (auto& entry : entries_)
        {
            if (lower(entry.family) != family)
                continue;
            // A face of normal width before a condensed or extended one of the same family, whatever its weight.
            const int score = std::abs(entry.weight - weight) + (entry.italic != italic ? 1000 : 0) + std::abs(entry.width - 5) * 10000;
            if (best == nullptr || score < bestScore)
            {
                best = &entry;
                bestScore = score;
            }
        }
        if (best == nullptr)
        {
            // Not a family: the full name of one font, such as "DejaVu Sans Bold", which says its style itself.
            for (auto& entry : entries_)
                if (lower(entry.name) == family)
                    return open(entry);
            return nullptr;
        }
        const auto face = open(*best);
        const bool bold = weight >= 600 && face->weight() < 600, slant = italic && !face->italic();
        return bold || slant ? face->synthesized(bold, slant) : face;
    }

    std::shared_ptr<FontFace> FontDatabase::find(const std::string& family, int weight, bool italic)
    {
        std::string name = lower(family);
        if (name.empty() || name == "system" || name == "system regular" || name == "sansserif" || name == "sans-serif" || name == "dialog")
            name = lower(bundledFamily);
        const std::string key = std::format("{}|{}|{}", name, weight, italic);
        if (const auto it = found_.find(key); it != found_.end())
            return it->second;
        auto face = match(name, weight, italic);
        if (!face)
        {
            scan();
            face = match(name, weight, italic);
        }
        if (!face && (name == "monospaced" || name == "monospace"))
            for (const char* candidate : {"dejavu sans mono", "liberation mono", "noto sans mono", "menlo", "consolas", "courier new"})
                if ((face = match(candidate, weight, italic)))
                    break;
        if (!face && name == "serif")
            for (const char* candidate : {"dejavu serif", "liberation serif", "noto serif", "times new roman", "times"})
                if ((face = match(candidate, weight, italic)))
                    break;
        if (!face)
            face = match(lower(bundledFamily), weight, italic);
        found_[key] = face;
        return face;
    }

    std::shared_ptr<FontFace> FontDatabase::faceFor(const std::shared_ptr<FontFace>& preferred, char32_t c)
    {
        if (c < 0x20 || preferred->hasGlyph(c))
            return preferred;
        if (const auto it = fallbacks_.find(c); it != fallbacks_.end())
            return it->second ? it->second : preferred;
        scan();
        std::shared_ptr<FontFace> result;
        // Regular faces first; a face that helped before probably covers the rest of its script.
        for (const bool strict : {true, false})
            for (auto& entry : entries_)
            {
                if (result || (strict && (entry.weight != 400 || entry.italic)))
                    continue;
                const bool wasOpen = entry.face != nullptr;
                try
                {
                    const auto face = open(entry);
                    if (face->hasGlyph(c))
                        result = face;
                    else if (!wasOpen)
                        entry.face = nullptr;
                }
                catch (const std::exception&)
                {
                    entry.face = nullptr;
                }
            }
        fallbacks_[c] = result;
        return result ? result : preferred;
    }

    std::vector<std::string> FontDatabase::names(const std::string& family)
    {
        scan();
        std::set<std::string> result;
        for (const auto& entry : entries_)
            if (family.empty() || lower(entry.family) == lower(family))
                result.insert(entry.name);
        return {result.begin(), result.end()};
    }

    std::vector<std::string> FontDatabase::families()
    {
        scan();
        std::set<std::string> names;
        for (const auto& entry : entries_)
            names.insert(entry.family);
        return {names.begin(), names.end()};
    }
}

namespace cnaui::scene::text
{
    namespace
    {
        bool same(std::string_view a, std::string_view b)
        {
            return std::ranges::equal(a, b, [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
        }
        /// The families that every system has, whatever font stands behind them.
        bool logical(std::string_view family)
        {
            for (const char* name : {"", "System", "Serif", "SansSerif", "sans-serif", "Monospaced", "monospace", "Dialog"})
                if (same(family, name))
                    return true;
            return false;
        }
    }

    Font::Font(const std::string& family, FontWeight weight, FontPosture posture, double size)
        : family_(family), weight_(weight), posture_(posture), size_(size < 0 ? DEFAULT_SIZE : size),
          face_(detail::FontDatabase::instance().find(family, weight.getWeight(), posture == FontPosture::ITALIC))
    {
        // As JavaFX tells it: the family of the face that was found, by its family or by its full name such as
        // "DejaVu Sans Bold"; a family that is not there is the System family.
        if (logical(family_))
            return;
        family_ = same(face_->family(), family_) || same(detail::fullName(*face_), family_) ? face_->family() : "System";
    }

    Font Font::loadFont(const std::string& path, double size)
    {
        const auto face = detail::FontDatabase::instance().load(path);
        return {face->family(), FontWeight::findByWeight(face->weight()), face->italic() ? FontPosture::ITALIC : FontPosture::REGULAR, size};
    }
    std::vector<Font> Font::loadFonts(const std::string& path, double size)
    {
        std::vector<Font> result;
        const int count = detail::FontFace::fromFile(path)->faceCount();
        for (int i = 0; i < count; ++i)
        {
            const auto face = detail::FontDatabase::instance().load(path, i);
            result.push_back({face->family(), FontWeight::findByWeight(face->weight()), face->italic() ? FontPosture::ITALIC : FontPosture::REGULAR, size});
        }
        return result;
    }

    std::vector<std::string> Font::getFamilies() { return detail::FontDatabase::instance().families(); }
    std::vector<std::string> Font::getFontNames() { return detail::FontDatabase::instance().names({}); }
    std::vector<std::string> Font::getFontNames(const std::string& family) { return detail::FontDatabase::instance().names(family); }
    /// A logical family has the name and the styles of JavaFX: "System Regular", "Serif Bold Italic".
    std::string Font::toString() const
    {
        return "Font[name=" + getName() + ", family=" + getFamily() + ", style=" + getStyle() + ", size=" + detail::javaText(getSize()) + "]";
    }

    std::string Font::getName() const { return logical(family_) ? family_ + " " + getStyle() : detail::fullName(*face_); }
    std::optional<FontWeight> FontWeight::findByName(std::string_view name)
    {
        static constexpr std::pair<std::string_view, Value> names[] = {
            {"Thin", Value::THIN},     {"Extra Light", Value::EXTRA_LIGHT}, {"Ultra Light", Value::EXTRA_LIGHT}, {"Light", Value::LIGHT},           {"Normal", Value::NORMAL},
            {"Regular", Value::NORMAL}, {"Medium", Value::MEDIUM},          {"Semi Bold", Value::SEMI_BOLD},     {"Demi Bold", Value::SEMI_BOLD},   {"Bold", Value::BOLD},
            {"Extra Bold", Value::EXTRA_BOLD}, {"Ultra Bold", Value::EXTRA_BOLD}, {"Black", Value::BLACK},       {"Heavy", Value::BLACK}};
        for (const auto& [text, value] : names)
            if (same(text, name))
                return value;
        return std::nullopt;
    }
    std::optional<FontPosture> FontPosture::findByName(std::string_view name)
    {
        if (name.empty() || same(name, "Regular"))
            return REGULAR;
        return same(name, "Italic") ? std::optional(ITALIC) : std::nullopt;
    }
    std::string Font::getStyle() const
    {
        if (!logical(family_))
            return face_->styleName();
        const bool bold = face_->weight() >= 600, italic = face_->italic();
        return bold && italic ? "Bold Italic" : bold ? "Bold" : italic ? "Italic" : "Regular";
    }
}
